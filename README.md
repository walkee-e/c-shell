# C Shell

[![Build and test](https://github.com/walkee-e/c-shell/actions/workflows/ci.yml/badge.svg)](https://github.com/walkee-e/c-shell/actions/workflows/ci.yml)

A Unix-style command shell written in C, combining the parser, built-in commands, process execution, pipes, redirection, and job control from an Operating Systems and Networks mini-project into one standalone project.

The shell uses `fork`, `execvp`, `pipe`, `dup2`, `waitpid`, process groups, and terminal signals directly. It is an educational shell written in C; it does not implement the `csh` or `tcsh` scripting language.

## Features

- Interactive prompt with username, hostname, and current directory.
- External programs resolved through `PATH`, with their original argument order preserved.
- Sequential commands with `;` and background external commands with `&`.
- Concurrent, multi-stage pipelines with `|`.
- Input (`<`), output (`>`), and append (`>>`) redirection.
- Foreground/background process control, signal delivery, and completion notifications.
- Directory navigation, directory listings, and recursive file search.
- Persistent history of the last 15 commands, including replay and purge.
- Linux process inspection and periodic reporting of the latest created PID.
- An HTTP client for online manual pages through `iMan`.

## Requirements

- A C11 compiler: GCC or Clang.
- GNU Make or a compatible `make`.
- Linux for all features. WSL with a Linux distribution is also suitable.
- Python 3 to run the tests; it is not needed to build or launch the shell.

The core shell also builds on macOS. `proclore` and `neonate` depend on Linux `/proc` and report that requirement on macOS. On macOS, `activities` lists tracked jobs as running because Linux process-state inspection is unavailable. Windows users should build inside WSL.

## Build and start

On Ubuntu, Debian, or an Ubuntu WSL installation, install the build tools:

```sh
sudo apt update
sudo apt install build-essential python3
```

On macOS, install the Command Line Tools if needed:

```sh
xcode-select --install
```

Clone, build, and launch:

```sh
git clone https://github.com/walkee-e/c-shell.git
cd c-shell
make
./bin/c-shell
```

You can also use `make run`. To choose a compiler explicitly, run `make clean` followed by `make CC=clang` or `make CC=gcc`.

A prompt appears, for example:

```text
<user@hostname:~>
```

The directory where you **launch** the shell becomes its home directory: `~` in the prompt and in the navigation built-ins refers to that directory. Type `exit` or press **Ctrl+D** at an empty prompt to leave the shell.

## Try it

Enter these commands **inside C Shell**:

```text
pwd
reveal
reveal -al
mkdir demo
hop demo
echo hello > message.txt
echo again >> message.txt
cat < message.txt
cat message.txt | tr a-z A-Z
hop -
seek -f message .
sleep 5 &
activities
log
exit
```

`hop` prints the directory it enters. The search above finds `./demo/message.txt`. Background commands print a PID; use that number with the process-control commands below.

## Built-in commands

| Command | Usage | Behavior |
| --- | --- | --- |
| `hop` | `hop [path ...]` | Change directory; defaults to the launch directory. Supports `.`, `..`, `~`, and `-` for the previous directory. Multiple paths are visited in sequence. |
| `reveal` | `reveal [-a] [-l] [path]` | Alphabetically list a directory or display a file. `-a` includes hidden entries; `-l` shows permissions, ownership, size, and modification time. Flags can be combined as `-al`. |
| `seek` | `seek [-d|-f] [-e] name [directory]` | Recursively find entries whose name matches exactly, or matches after removing the final extension. `-d` selects directories and `-f` selects files; they cannot be combined. |
| `log` | `log` | Display history from oldest to newest. |
| `log execute` | `log execute N` | Replay the Nth most recent entry; `1` is the latest. |
| `log purge` | `log purge` | Clear persistent history. |
| `proclore` | `proclore [PID]` | Show PID, state, process group, virtual memory size in bytes, and executable path. Defaults to the shell itself. Requires Linux. |
| `activities` | `activities` | List tracked background/stopped jobs alphabetically by command name, with PID and state. |
| `ping` | `ping PID SIGNAL` | Send a numeric signal to a positive PID. The signal number is reduced modulo 32, following the original assignment behavior. |
| `fg` | `fg PID` | Resume a tracked job in the foreground and wait for it. |
| `bg` | `bg PID` | Resume a stopped process group in the background. |
| `neonate` | `neonate -n SECONDS` | Periodically print the latest created PID from `/proc/loadavg`. Press `x` to return to the prompt. Requires Linux and an interactive terminal. |
| `iMan` | `iMan topic` | Fetch a manual page from `man.he.net` over HTTP and print text from the response. Requires network access and availability of the remote service. |
| `exit` | `exit` | Exit the shell. |

For `seek -e`, a single matching directory becomes the working directory. A single executable file is launched; a single non-executable file has its contents printed. If several entries match, the shell only lists them.

### Pipes, redirection, and sequencing

```text
echo hello; echo world
seq 1 100000 | cat | wc -l
reveal -a | grep src
cat < input.txt | sort > sorted.txt
echo another-line >> sorted.txt
```

Pipeline stages run concurrently, so producers can emit more than the pipe buffer can hold. Built-ins used in pipelines run in child processes; a directory change inside a pipeline affects only that stage.

### Jobs and keyboard controls

```text
sleep 60 &
activities
```

Use the printed PID in place of `PID`:

```text
fg PID
bg PID
ping PID 15
```

- **Ctrl+C** interrupts the foreground external job and keeps the shell open.
- **Ctrl+Z** stops the foreground external job so it can be resumed with `bg` or `fg`.
- **Ctrl+D** at an empty prompt exits.

Background completion messages appear when the shell next processes input. Background jobs are not automatically terminated when the shell exits. Job tracking is intended primarily for individual external commands; stopped multi-process pipelines have limited job bookkeeping.

### History storage

History lives at `$HOME/.c-shell_history`, independent of the current directory. Consecutive duplicate entries are omitted, and input lines containing the `log` built-in are excluded. The file holds at most 15 entries.

To choose another history file, set the environment variable **before launching**, from your regular terminal:

```sh
C_SHELL_HISTORY=/tmp/c-shell-history ./bin/c-shell
```

If `HOME` is unset, the shell uses `.c-shell_history` in its launch directory. If the file cannot be opened, the shell reports the error and continues with history disabled.

## Tests

```sh
make test
make sanitize
```

`make test` runs isolated integration tests for external execution, argument ordering, redirects, large pipelines, built-ins, navigation, history, background completion, and EOF handling. A pseudo-terminal test exercises Ctrl+Z, `bg`, `fg`, and Ctrl+C. Linux also runs a `/proc` inspection test.

`make sanitize` builds and tests with AddressSanitizer and UndefinedBehaviorSanitizer in separate directories under `build/sanitize` and `bin/sanitize`. GitHub Actions runs the suite on Linux with GCC and Clang and on macOS with Clang. Live `iMan` requests are excluded from automated tests because they depend on an external service.

To remove all generated binaries and object files:

```sh
make clean
```

## Source layout

```text
.
├── Makefile
├── include/              # Module interfaces and shared data structures
├── src/
│   ├── main.c            # Input loop, built-in dispatch, redirection
│   ├── parser.c          # Tokenization and command separators
│   ├── pipeline.c        # Concurrent pipeline orchestration
│   ├── syscall.c         # External execution and foreground waiting
│   ├── LinkedList.c      # Command and process lists
│   ├── base.c            # Path utilities and completed-job handling
│   ├── display.c         # Interactive prompt
│   ├── hop.c             # Directory navigation
│   ├── reveal.c          # File and directory listing
│   ├── seek.c            # Recursive search
│   ├── log.c             # Persistent command history
│   ├── activities.c      # Tracked-job listing
│   ├── proclore.c        # Linux process inspection
│   ├── mysignals.c       # Shell signal handlers
│   ├── neonate.c         # Periodic latest-PID reporting
│   └── iman.c            # Online manual client
├── tests/                # Integration and terminal-control tests
└── .github/workflows/    # Linux/macOS CI
```

## Scope and limitations

This is an educational shell with a deliberately small command grammar:

- Tokens are split on whitespace. Quotes, backslash escaping, and paths containing spaces are not supported.
- There is no variable expansion, wildcard expansion, command substitution, `&&`, `||`, scripting language, alias support, or startup configuration file.
- Redirection supports one input file and one output file per command; `2>` and other descriptor-specific forms are unsupported.
- `&` backgrounds individual external commands. Background pipelines are rejected, and built-ins normally execute in the shell process.
- `log` is rejected inside pipelines. History is a shared file without coordination between simultaneous shell sessions.
- Arrow-key history navigation and tab completion are not implemented. Input lines should be at most 4095 bytes.
- The process-inspection and manual-page parsers are lightweight implementations, and `iMan` uses unencrypted HTTP.

## Origin and attribution

The shell modules were extracted from `OSN/mini-project-1-Egomax4/MiniProject-1`, originally part of the OSN Monsoon 2024 coursework. This repository adds standalone packaging, portability fixes, execution/history fixes, documentation, and automated checks. See [NOTICE.md](NOTICE.md) for the source reference and original author attribution.
