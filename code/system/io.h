#ifndef SYS_IO_H
#define SYS_IO_H

#include "types.h"
#include "res/escape.h"

#include <errno.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#define TIMEOUT_MS 100

typedef enum read_input_chunk_error_type{
    READ_INPUT_ERROR_FAILED = -3,
    READ_INPUT_ERROR_TIMEOUT,
    READ_INPUT_ERROR_EOF,
    READ_INPUT_ERROR_SUCESS = 0,
} read_input_chunk_error_type;

#if 0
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
#endif

typedef struct console_info{
    i32 Rows, Cols;
    time_t CurrentTime;
} console_info;

#define INPUT_CHUNK_SIZE 64
typedef struct input_chunk{
    char bytes[INPUT_CHUNK_SIZE];
    u32 size;
}input_chunk;


#if defined WINDOWS
typedef void* fHandle;
#define STDOUT hStdout
extern void* hStdout;
#elif defined UNIX
#include <unistd.h>
typedef int fHandle;
#define STDOUT STDOUT_FILENO
#else
#define STDOUT NULL
typedef int fHandle;
#endif

//read_result io_ReadConsoleInput();

void term_PrepareConsole();
console_info term_GetConsoleSystemInfo();

char *io_GetInputOutputErrorString();
void Die(const char *format, ...);

//u32 io_WriteOutput(const char *src, u32 size);
#define PrintA(str) io_WriteOutput(str, strlen(str))
#if 0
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
#endif
i32 io_ReadInputChunk(input_chunk *out, i32 timeoutMs);

i64 io_GetFileSize(const char *filePath);
i64 io_ReadWholeFile(const char *filePath, char *destBuffer, u32 maxBufferSize);
i64 io_WriteWholeFile(const char *destPath, char *string, u32 size);

fHandle io_FileOpenForWrite(const char *path);
fHandle io_FileOpenForRead(const char *path);

bool32 io_FileExists(const char *path);
bool32 io_FileCreate(const char *path);
bool32 io_GetHomeDir(char *outPath, size_t size);

i64 io_ReadFile(fHandle f, char *destBuffer, u32 maxBufferSize);
i64 io_WriteFile(fHandle f, char *string, u32 size);

u32 io_PrintOutputFormatedF(fHandle f, const char *format, ...);

i32 io_DirCreate(const char *path);
i32 io_DirCreateR(const char *path);

#define io_WriteOutput(src, size) io_WriteFile(STDOUT, src, size)
#define io_PrintOutputFormated(format, ...) io_PrintOutputFormatedF(STDOUT, format, ## __VA_ARGS__)

#endif /* SYS_IO_H */
