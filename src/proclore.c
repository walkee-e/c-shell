#include"proclore.h"

void proclore(int* p_idaddress, char* HomeDir)
{
    if(access("/proc/self/stat", R_OK) != 0) {
        fprintf(stderr, "proclore requires Linux with /proc mounted\n");
        return;
    }
    char* address = NULL;
    if(!p_idaddress)
    {
        address = calloc(16,sizeof(char));
        strcpy(address,"/proc/self/");
    }
    else
    {
        int p_id=*p_idaddress;
        address = calloc(12+NumDigits(p_id),sizeof(char));
        sprintf(address,"/proc/%d/",p_id);
    }
    char* exeaddress = calloc(strlen(address)+5,sizeof(char));
    strcpy(exeaddress,address);
    strcat(address,"stat");
    strcat(exeaddress,"exe");


    FILE* f = fopen(address,"r");
    if(!f)
    {
        printf(RED "Error: Invalid p_id\n" RESET);
        free(address);
        free(exeaddress);
        return;
    }
    int pid, ppid, pgrp, session, tty_nr, tpgid;
    char state;
    char* comm=calloc(1024,sizeof(char));
    unsigned int flags;
    unsigned long minflt, cminflt, majflt, cmajflt, utime, stime, vsize;
    long cutime, cstime, priority, nice, num_threads, itrealvalue;
    unsigned long long starttime;

    fscanf(f,"%d %s %c %d %d %d %d %d %u %lu %lu %lu %lu %lu %lu %ld %ld %ld %ld %ld %ld %llu %lu",&pid,comm,&state,&ppid,&pgrp,&session,&tty_nr,&tpgid,&flags,&minflt,&cminflt,&majflt,&cmajflt,&utime,&stime,&cutime,&cstime,&priority,&nice,&num_threads,&itrealvalue,&starttime,&vsize);
    fclose(f);
    printf("pid : %d\nprocess status : %c%c\nProcess Group : %d\nVirtual memory : %lu\n",pid,state,pgrp==tpgid?'+':' ',pgrp,vsize);
    free(comm);

    int bufsize = 5000;
    char* buffer = calloc(bufsize,sizeof(char));
    readlink(exeaddress,buffer,bufsize);
    char* true_path = reverseHomeDirReplace(HomeDir,buffer);
    printf("executable path: %s\n",true_path);
    free(true_path);
    free(buffer);
    free(exeaddress);
    free(address);
}
