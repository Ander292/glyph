#ifndef SYNTAX_TYPES_H
#define SYNTAX_TYPES_H

#include "types.h"

typedef enum keyword_type{
    KTYPE_PREPROCESOR,
    KTYPE_BASIC_SYNTAX,
    KTYPE_STORAGE
} keyword_type;

typedef struct keyword{
    const wchar32 *str;
    keyword_type type;
} keyword;

typedef struct syntax{
    const keyword * const keywords;
    const u32 keywordCount;
} syntax;

extern const int keyword_token[];
extern const u32 keyword_token_count;
extern const syntax syntax_c;
extern const syntax *selectedSyntax;

static inline int keywordToTokenType(keyword_type type){
    return keyword_token[type];
}

#endif /* SYNTAX_TYPES_H */
