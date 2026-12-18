#ifndef CHAR_H
#define CHAR_H
/**
 * TODO: Implement UTF32 endianess swap. Implement UTF16 conversion and endianess swap
*/
#include "types.h"
#include <uchar.h>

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

static inline wchar32 wchar32Flip(wchar32 cp){
    const u32 first = ((cp & 0xff) << 24),
        second = (((cp & 0xff00) << 6)), 
        third = ((cp & 0xff0000) >> 6),
        fourth = ((cp & 0xff000000) >> 24);
    const wchar32 result =  first | second | third | fourth;
    return result;
}

#define multibyteToWchar32L(utf8) multibyteToWchar32(utf8, charGetByteCount(*utf8))

/*** utf16 ***/

// WARNING: Uses static variables
static inline wchar32 wchar16ToWchar32(wchar16 cp){
    static mbstate_t mbstate = {0};
    char utf8[4] = {0};
    size_t bytes = c16rtomb(utf8, cp, &mbstate);
    
    if(bytes == (size_t) - 1){
        return (wchar32)(0xFFFFFFFF);
    }
    
    if(bytes == 0) return (wchar32)0;

    return multibyteToWchar32(utf8, bytes);
}

// TODO: transform wchar32 to wchar16
static inline wchar16 wchar32ToWchar16(wchar32 cp, wchar16 *high){
    wchar16 result;
    if(cp < 0x10000){
        *high = 0;
        result = (wchar16)cp;
    }else{
        u32 t = cp - 0x10000;
        *high = (((t<<12)>>22) + 0xD800);
        result = (((t<<22)>>22) + 0xDC00);
    }
    
    return result;
}

static inline wchar16 wchar16Flip(wchar16 cp){
    wchar16 result = ((cp & 0xff) << 8) | ((cp & 0xff00) >> 8);
    return result;
}

#endif /* CHAR_H */