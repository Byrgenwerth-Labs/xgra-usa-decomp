/* Memory manager declarations from the game headers. */
typedef enum { false = 0, true = 1 } bool;
typedef unsigned int u32;
typedef void *memHandle;
bool MemBlockAllocLo(memHandle *pHandle, u32 size);
void MemBlockFree(memHandle *pHandle);
