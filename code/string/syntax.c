#include "string/buffer.h"
#include "res/syntax_types.h"
#include "system/io.h"

#include <stdlib.h>
#include <memory.h>

i32 ResetHighlightU32(string *strr, i32 unused1, u32 unused2, u32 unused3){
    memset(strr->tokenId, TOKEN_NEUTRAL, strr->len);
    return 0;
}

i32 SyntaxHighlightStringU32(string *strr, i32 flags, u32 offsetStart, u32 len){
    //resetHighlight(str, flags);
    string_u32 *str = (string_u32*)strr;

    if(len + offsetStart > str->len) {
        if(offsetStart >= str->len) return 0;
        len = str->len - offsetStart;
    }
    if(len == 0){
        return 0;
    }

    // TODO: Merge all the int8s into one variable.
    i8 inComment = flags & SYNTAX_MULTILINE_COMMENT;
    i8 singleLineComment = flags & SYNTAX_WAS_EXTENDED;
    i8 sep = 0;
    i8 prevSep = 1;
    i8 inString = 0, inHashtag = 0, inScream = 0, isNum = 0;
    i32 screamStartIndex = 0;

    i8 oldInComment = 0, oldInString = 0, oldSingleLineComment = 0, oldInScream = 0, oldInHashtag = 0;

    i8 commentFirstCond = 0;
    i8 commentBreakCond = 0;
    i8 octCond = 0, isHex = 0;

    

    for(i32 j = 0; j < (i32)len; j++){
        i32 i = j + offsetStart;
        wchar32 ci = GetCharAtPosU32(str, i);
        /* The first check to see if its a comment */
        isNum = 0;
        switch(ci){
            case U'"':
            case U'\'':
                inString ^= 1;
                break;
            case U'#':
                inHashtag = 1;
                break;
            case U'/':
                if(commentFirstCond){
                    inComment = 1;
                    singleLineComment = 1;
                }else if(commentBreakCond){
                    inComment = 0;
                }else{
                    commentFirstCond = 1;
                }
                break;
            case U'*':
                if(commentFirstCond){
                    inComment = 1;
                    singleLineComment = 0;
                }else{
                    commentBreakCond = 1;
                }
                break;
            case U'x':
                if(octCond){
                    isHex = 1;
                    isNum = 1;
                }
                break;
            case U'0':
                octCond = 1;
                ATR_FALLTROUGHT;
            case U'1':
            case U'2':
            case U'3':
            case U'4':
            case U'5':
            case U'6':
            case U'7':
            case U'8':
            case U'9':
                isNum = 1;
                break;
            case U'a':
            case U'b':
            case U'c':
            case U'd':
            case U'e':
            case U'f':
                if(isHex)
                    isNum = 1;
                else goto DEFAULT;
                break;
            case U' ':
            case U':':
            case U'.':
                sep = 1;
                inScream = 0;
                break;
            default:
            DEFAULT:
                //isNum = isDigit(ci.arr[0]);
                if(!inComment && !inString){
                    if(oldInScream && (upOrSpecial(ci) || isDigit(ci))){
                        inScream = 1;
                    }else if(!oldInScream){
                        if(prevSep && upOrSpecial(ci)){
                            inScream = 1;
                            screamStartIndex = i;
                        }
                    }else{
                        inScream = 0;
                        if(!isParanthesis(ci))
                            memset(str->tokenId + screamStartIndex, TOKEN_NEUTRAL, str->len - screamStartIndex);
                    }
                }
                commentFirstCond = 0;
                commentBreakCond = 0;
                break;
        }
        if(!isNum) {
            octCond = 0;
            isHex = 0;
        }
    

        if(str->tokenId[i] != TOKEN_SEARCH_HIGHLIGHT){
            if(inString || oldInString){
                str->tokenId[i] = TOKEN_STRING;
            }else if(inComment || oldInComment){
                str->tokenId[i] = TOKEN_COMMENT;
            }else if(isParanthesis(ci)){
                str->tokenId[i] = TOKEN_PARENTHESES;
            }else if(inScream){
                str->tokenId[i] = TOKEN_SCREAM;
            }else if(charGetByteCount(ci) == 1 && isNum){
                str->tokenId[i] = TOKEN_NUMBER;
            }else{
                str->tokenId[i] = TOKEN_NEUTRAL;
            }
    
            if(inComment && !oldInComment && i > 0) str->tokenId[i-1] = TOKEN_COMMENT;
        }
        
        oldInComment = inComment;
        oldInHashtag = inHashtag;
        oldInString = inString;
        prevSep = sep;
        oldInScream = inScream;
        inScream = 0;
        //wasNum = isNum;
    }

    // Checking for trailing whitespaces
    for(int i = str->len - 1; i >= 0; i--){
        wchar32 ci = GetCharAtPosU32(str, i);
        if(ci == U' ') str->tokenId[i] = TOKEN_TRAILING_WHITE;
        else break;
    }

    oldSingleLineComment = singleLineComment;
    if((str->len > 0) && str->data[str->len - 1] == U'\\') singleLineComment = 0;
    return (inComment && !singleLineComment) | ((oldSingleLineComment && inComment) << 1);
}

i32 SyntaxHighlightStringKeywordU32(string *strr, i32 flags, u32 offsetStart, u32 len){
    string_u32 *str = (string_u32*)strr;
    NullTerminateStringU32(str);

    if(len == 0) return 0;

    if(len + offsetStart > str->len) {
        if(offsetStart >= str->len) return 0;
        len = str->len - offsetStart;
    }

    /* Keyword highlighting */
    for(u32 j = 0; j < selectedSyntax->keywordCount; j++){
        const keyword *kw = selectedSyntax->keywords + j;
        i32 keyLen = StrlenU32(kw->str);

        char32_t *haystack = (char32_t*)str->data + offsetStart;
        char32_t *needle;
        do{
            needle = StrstrExU32(haystack, kw->str, len - (haystack - (str->data + offsetStart)));
            if(needle == NULL) break;

            if( ((needle == (char32_t*)str->data) || sepOrPar(needle[-1])) && sepOrPar(needle[keyLen]) ){
                u32 tokenStartOffset = needle - (char32_t*)str->data;
                memset(str->tokenId + tokenStartOffset, keywordToTokenType(kw->type), keyLen);
            }

            haystack = needle + keyLen;
        }while(true);
    }
    
    return flags;
}

i32 SyntaxForceU32(string *strr, i32 offset, token_type tokenId, i32 len){
    memset(strr->tokenId + offset, tokenId, len);
    return 0;
}