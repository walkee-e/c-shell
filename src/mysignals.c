#include "mysignals.h"

void ctrlc(int sig_num)
{
    (void)sig_num;
    CtrlCflag=1;
}

void ctrlz(int sig_num)
{
    (void)sig_num;
    CtrlZflag=1;
}
