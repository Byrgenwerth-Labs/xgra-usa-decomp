/* SN Systems debugger library stubs. File name is ours. */
#include "libsn.h"

extern int __snIsDebuggerRunning;

/* Initializes SN Systems debugger support and returns 1. */
int snDebugInit(void)
{
    return 1;
}

/* Returns non-zero if the SN Systems debugger is currently running. */
int snIsDebuggerRunning(void)
{
    return __snIsDebuggerRunning;
}
