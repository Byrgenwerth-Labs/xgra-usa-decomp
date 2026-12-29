/* EE libc declarations used here. */
#include <stddef.h>
void *malloc(size_t);
void *calloc(size_t, size_t);
void free(void *);
void abort(void) __attribute__((noreturn));
double strtod(const char *, char **);
int abs(int);
