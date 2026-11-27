#include "iman.h"
#include <sys/time.h>

/* The endpoint returns HTML; preserve text across receive-buffer boundaries. */
static void print_text(const char *text, int *in_tag)
{
    for (size_t i = 0; text[i]; i++) {
        if (text[i] == '<') *in_tag = 1;
        else if (text[i] == '>') *in_tag = 0;
        else if (!*in_tag) {
            if (!strncmp(text + i, "&lt;", 4)) { putchar('<'); i += 3; }
            else if (!strncmp(text + i, "&gt;", 4)) { putchar('>'); i += 3; }
            else if (!strncmp(text + i, "&amp;", 5)) { putchar('&'); i += 4; }
            else if (!strncmp(text + i, "&quot;", 6)) { putchar('"'); i += 5; }
            else putchar(text[i]);
        }
    }
}

void print_man(char *topic)
{
    if (strspn(topic, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.+-") != strlen(topic)) {
        fprintf(stderr, "iMan requires a simple manual topic such as ls or printf\n");
        return;
    }
    struct addrinfo hints = {0}, *addresses = NULL;
    hints.ai_socktype = SOCK_STREAM;
    int result = getaddrinfo("man.he.net", "80", &hints, &addresses);
    if (result) {
        fprintf(stderr, "iMan: %s\n", gai_strerror(result));
        return;
    }
    int fd = -1;
    struct timeval timeout = {10, 0};
    for (struct addrinfo *address = addresses; address; address = address->ai_next) {
        fd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (fd < 0) continue;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        /* Use nonblocking connect plus poll to bound connection attempts. */
        int flags = fcntl(fd, F_GETFL, 0);
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        result = connect(fd, address->ai_addr, address->ai_addrlen);
        if (result < 0 && errno == EINPROGRESS) {
            struct pollfd socket_poll = {fd, POLLOUT, 0};
            if (poll(&socket_poll, 1, 10000) > 0) {
                int error = 0;
                socklen_t size = sizeof(error);
                result = getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size);
                if (error) result = -1;
            } else result = -1;
        }
        fcntl(fd, F_SETFL, flags);
        if (result == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(addresses);
    if (fd < 0) {
        fprintf(stderr, "iMan: could not connect to man.he.net\n");
        return;
    }
    size_t capacity = strlen(topic) + 128;
    char *request = malloc(capacity);
    int length = snprintf(request, capacity,
        "GET /?topic=%s&section=all HTTP/1.0\r\nHost: man.he.net\r\nConnection: close\r\n\r\n", topic);
    void (*old_pipe)(int) = signal(SIGPIPE, SIG_IGN);
    size_t sent = 0;
    while (sent < (size_t)length) {
        ssize_t count = send(fd, request + sent, (size_t)length - sent, 0);
        if (count <= 0) break;
        sent += (size_t)count;
    }
    free(request);
    char buffer[4096];
    int in_tag = 0;
    ssize_t count;
    if (sent == (size_t)length) {
        while ((count = recv(fd, buffer, sizeof(buffer) - 1, 0)) > 0) {
            buffer[count] = '\0';
            print_text(buffer, &in_tag);
        }
        if (count < 0) perror("iMan: receive");
    } else
        perror("iMan: send");
    putchar('\n');
    close(fd);
    signal(SIGPIPE, old_pipe);
}
