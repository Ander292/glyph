#ifndef RES_H
#define RES_H

#include "types.h"

extern const char *const token_escape[];
extern const u32 token_escape_len;

extern const char *const end_line_name[];
extern const char *const bom_existance_string[];

extern const char helpFull[];
extern const u64 helpFullLength;

extern const char defaultConfig[];
extern const u64 defaultConfigLength;

#define FILE_FORMAT_COUNT 5
#define LINE_END_CRLF 0
#define LINE_END_LF 1

extern const byte * const file_boms[FILE_FORMAT_COUNT];
extern const u32 file_bom_lens[FILE_FORMAT_COUNT];
extern const char *const file_format_string[FILE_FORMAT_COUNT];

extern const char *const newlines[2][FILE_FORMAT_COUNT];
extern const u32 newline_lens[2][FILE_FORMAT_COUNT];

#endif