#ifndef CHAR_H
#define CHAR_H
/**
 * TODO: Implement UTF32 endianess swap. Implement UTF16 conversion and endianess swap
*/
#include "types.h"

static inline i32 charGetByteCount(u8 c){
    if(c == 0) return 0;
    if((c & 0x80) == 0) return 1;
    if((c & 0xE0) == 0xC0) return 2;
    if((c & 0xF0) == 0xE0) return 3;
    if((c & 0xF8) == 0xF0) return 4;

    return 0;
}

/*** UTF8 conversion ***/
// utf8 to utf32
static inline wchar32 multibyteToWchar32(const char utf8[4], u8 len){
    wchar32 cp = utf8[0];

    if(len == 2)      cp = ((u32)(utf8[0] & 0x1F) << 6)  | (utf8[1] & 0x3F);
    else if(len == 3) cp = ((u32)(utf8[0] & 0x0F) << 12) | ((u32)(utf8[1] & 0x3F) << 6) | (utf8[2] & 0x3F);
    else if(len == 4) cp = ((u32)(utf8[0] & 0x07) << 18) | ((u32)(utf8[1] & 0x3F) << 12) |
                            ((u32)(utf8[2] & 0x3F) << 6) | (utf8[3] & 0x3F);

    return cp;
}

// utf32 to utf8, returns char count
static inline u32 wchar32ToMultibyte(wchar32 cp, char out[4]){
    u32 c = (u32)cp;                      /* unsigned shifts, no sign extension */

    if(c < 0x80){                         /* 0xxxxxxx */
        out[0] = (char)c;
        return 1;
    }
    if(c < 0x800){                        /* 110xxxxx 10xxxxxx */
        out[0] = (char)(0xC0 | (c >> 6));
        out[1] = (char)(0x80 | (c & 0x3F));
        return 2;
    }
    if(c < 0x10000){                      /* 1110xxxx 10xxxxxx 10xxxxxx */
        if(c >= 0xD800 && c <= 0xDFFF) return 0;   /* lone surrogate */
        out[0] = (char)(0xE0 | (c >> 12));
        out[1] = (char)(0x80 | ((c >>  6) & 0x3F));
        out[2] = (char)(0x80 | ( c        & 0x3F));
        return 3;
    }
    if(c <= 0x10FFFF){                    /* 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx */
        out[0] = (char)(0xF0 | (c >> 18));
        out[1] = (char)(0x80 | ((c >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((c >>  6) & 0x3F));
        out[3] = (char)(0x80 | ( c        & 0x3F));
        return 4;
    }
    return 0;
}

#define multibyteToWchar32L(utf8) multibyteToWchar32(utf8, charGetByteCount(*utf8))

/*** utf16 ***/

#endif /* CHAR_H */