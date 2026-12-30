/* SN Systems debugger library stubs. */
#include "libsn.h"

int __snIsDebuggerRunning = 0;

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
