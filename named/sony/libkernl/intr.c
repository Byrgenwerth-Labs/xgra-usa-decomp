/*
 * File name is ours: src/libkernl/intr.c
 * PlayStation 2 libkernl EE interrupt disable routine.
 */

#include "ee.h"

/* Disable EE interrupts via COP0 Status EIE bit and return the previous enabled state. */
int DIntr(void)
{
    u_int status;
    u_int mask;
    int ret;

    /* Reading COP0 Status ($12) and running the di/sync.p retry loop require assembly. */
    __asm__("mfc0 %0, $12" : "=r"(status) : : "memory");
    __asm__("lui %0, 1" : "=r"(mask) : : "memory");
    status &= mask;
    ret = (status != 0);
    if (status) {
        __asm__(
            ".set push\n\t"
            ".set noreorder\n\t"
            ".p2align 3\n"
            "1:\n\t"
            "di\n\t"
            "sync.p\n\t"
            "mfc0 $2, $12\n\t"
            "lui $3, 1\n\t"
            "and $2, $2, $3\n\t"
            "bnez $2, 1b\n\t"
            "nop\n\t"
            ".set pop"
            :
            :
            : "$2", "$3", "memory"
        );
    }
    return ret;
}
