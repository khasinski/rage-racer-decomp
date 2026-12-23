#include "common.h"

/* What the SN Systems start-up code sets the stack and the heap from. */
u32 _stacksize = 0x8000;
u32 _ramsize = 0x800000;
/* Filled in by _start. */
u32 _heapbase = 0;
u32 _heapsize = 0;

/* Where the program's sections were linked; nothing reads it. */
struct {
    u32 textStart, textSize;
    u32 dataStart, dataSize;
    u32 bssStart, bssSize;
} g_DemoSectionInfo = { 0x8001B5E0, 0x66EFC, 0x800824DC, 0x1F7E4, 0x800A1CD4, 0x13EF5C };
