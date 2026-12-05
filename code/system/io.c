#include "io.h"
#include <stdio.h>
#include <stdlib.h>

static inline void universalCheck(char character, u32 *byteCountAdr){
    if(((character >= 'a' && character <= 'z') || 
        (character >= 'A' && character <= 'Z')) && *byteCountAdr < 2) *byteCountAdr = 2; 
    
    if(character == 'h' || character == 'f' || character == 'H' || character == 'F' ||
       character == 'o' || character == 'O') *byteCountAdr = 3;

    if(((character <= '9' && character >= '0')
        || character == 'O') && *byteCountAdr < 4) *byteCountAdr = 4;
    if(character == ';') *byteCountAdr = 6;
}

#ifdef WINDOWS
#include "win32.c"
#elif defined UNIX
#include "unix.c"
#else
#warning "Platform not defined"
#endif

read_result io_ReadConsoleInput(){
    read_result result = {0};

    result.bytes[0] = pollByte();
    if(result.bytes[0] == 0){
        result.type = TYPE_EMPTY;
        result.size = 0;
    }else if(result.bytes[0] == ESC_SEQ[0]){
        result.type = TYPE_ESCAPE;
        result.size = 3;

        for(u32 i = 1; i < result.size; i++){
                result.bytes[i] = pollByte();
                if(result.bytes[i] == 0){
                    result.size = i;
                    break;
                }
                universalCheck(result.bytes[i], &result.size);
            }
    }else{
        result.size = charGetByteCount(result.bytes[0]);
        if(result.size == 1) result.type = TYPE_ANSI;
        else result.type = TYPE_UTF32;

        for(u32 i = 1; i < result.size; i++){
            result.bytes[i] = readByte();
        }
    }

    return result;
}

static inline u32 getInputOutputErrorCode(){
#if defined WINDOWS
    return GetLastError();
#elif defined UNIX
    return errno;
#endif
}

static inline char *getInputOutputErrorString(){
#if defined WINDOWS
    return WIN32_formatError((DWORD)getInputOutputErrorCode());
#elif defined UNIX
    return strerror(errno);
#endif
}

char *io_GetInputOutputErrorString(){
    return getInputOutputErrorString();
}

void Die(const char *format, ...){
    char str[4096];

    va_list args;
    va_start(args, format);
    vsnprintf(str, sizeof(str), format, args);
    va_end(args);

#if 1
    u32 errCode = getInputOutputErrorCode();
    char *errStr = getInputOutputErrorString();
    printf(ESC_CLEAR_SCREEN "%s : (%u) %s\n", str, errCode, errStr);
#else
    printf(ESC_CLEAR_SCREEN "%s : (%u) %s\n", str, errno, strerror(errno));
#endif
    readByte();
    exit(1);
}

u32 io_PrintOutputFormatedF(fHandle f, const char *format, ...){
    char str[4096];
    
    va_list args;
    va_start(args, format);
    u32 size = vsnprintf(str, sizeof(str), format, args);
    va_end(args);

    return io_WriteFile(f, str, size);
}