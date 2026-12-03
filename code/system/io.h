#ifndef SYS_IO_H
#define SYS_IO_H

//#define WINDOWS
//#define UNIX

#include "types.h"
#include "res/escape.h"

#include <errno.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#define TIMEOUT_MS 100

typedef enum read_result_type{
    TYPE_EMPTY,
    TYPE_ANSI,
    TYPE_UTF32,
    TYPE_ESCAPE
} read_result_type;

typedef struct read_result{
    read_result_type type;
    u32 size;

    u8 bytes[8];
} read_result;

typedef struct console_info{
    int Rows, Cols;
    time_t CurrentTime;
} console_info;

//void io_SetCursorPossition(u32 x, u32 y);
read_result io_ReadConsoleInput();

// void term_DisableRawMode();
// void term_EnableRawMode();
void term_PrepareConsole();
console_info term_GetConsoleSystemInfo();

char *io_GetInputOutputErrorString();
void Die(const char *format, ...);

u32 io_WriteOutput(const char *src, u32 size);
#define PrintA(str) io_WriteOutput(str, strlen(str))

static inline i32 charGetByteCount(char c){
    if(c == 0) return 0;
    if((c & 0x80) == 0) return 1;
    if((c & 0xE0) == 0xC0) return 2;
    if((c & 0xF0) == 0xE0) return 3;
    if((c & 0xF8) == 0xF0) return 4;

    return 0;
}

static inline read_result createFromChar32(wchar32 c){
    u32 charC = charGetByteCount(c);

    read_result rr = {0};
    rr.size = charC;
    *(u32*)rr.bytes = c;
    if(rr.bytes[0] == ESC_SEQ[0]) rr.type = TYPE_ESCAPE;
    else if(rr.size == 1) rr.type = TYPE_ANSI;
    else rr.type = TYPE_UTF32;

    return rr;
}

i64 io_GetFileSize(const char *filePath);
i64 io_FileRead(const char *filePath, char *destBuffer, u32 maxBufferSize);
i64 io_FileWrite(const char *destPath, char *string, u32 size);

u32 io_PrintOutputFormated(const char *format, ...);

#endif /* SYS_IO_H */
