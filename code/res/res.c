#include "res.h"
#include "command_types.h"
#include "escape.h"
#include "syntax_types.h"

#include "main.h"
#include "string/buffer.h"

const char *const token_escape[] = {
    [TOKEN_NEUTRAL] = ESC_RESET_TEXT_ATTRIBUTES,
    [TOKEN_NUMBER] = ESC_TEXT_COLOR_BLUE,
    [TOKEN_PREPROCESSOR] = ESC_TEXT_COLOR_MAGENTA,
    [TOKEN_STRING] = ESC_TEXT_COLOR_YELLOW_BRIGHT,
    [TOKEN_COMMENT] = ESC_TEXT_COLOR_GREEN_BRIGHT,
    [TOKEN_KEYWORD_1] = ESC_TEXT_COLOR_GREEN,
    [TOKEN_KEYWORD_2] = ESC_TEXT_COLOR_CYAN,
    [TOKEN_PARENTHESES] = ESC_TEXT_COLOR_MAGENTA_BRIGHT,
    [TOKEN_TRAILING_WHITE] = ESC_BACKGROUND_COLOR_GREEN_BRIGHT,
    [TOKEN_SCREAM] = ESC_TEXT_COLOR_RED_BRIGHT,
    [TOKEN_SEARCH_HIGHLIGHT] = ESC_BACKGROUND_COLOR_WHITE_BRIGHT
};
const u32 token_escape_len = ARRAY_COUNT(token_escape);

const int keyword_token[] = {
    [KTYPE_PREPROCESOR] = TOKEN_PREPROCESSOR,
    [KTYPE_BASIC_SYNTAX] = TOKEN_KEYWORD_1,
    [KTYPE_STORAGE] = TOKEN_KEYWORD_2
};
const u32 keyword_token_count = ARRAY_COUNT(keyword_token);

static const keyword keyword_syntax_c[] = {
    // PREPROCESSOR
    {U"#define", KTYPE_PREPROCESOR},
    {U"#include", KTYPE_PREPROCESOR},
    {U"#undef", KTYPE_PREPROCESOR},
    {U"#if", KTYPE_PREPROCESOR},
    {U"#ifdef", KTYPE_PREPROCESOR},
    {U"#ifndef", KTYPE_PREPROCESOR},
    {U"#else", KTYPE_PREPROCESOR},
    {U"#elif", KTYPE_PREPROCESOR},
    {U"#region", KTYPE_PREPROCESOR},
    {U"#endregion", KTYPE_PREPROCESOR},
    {U"#pragma", KTYPE_PREPROCESOR},
    {U"#endif", KTYPE_PREPROCESOR},
    {U"#warning", KTYPE_PREPROCESOR},
    {U"#error", KTYPE_PREPROCESOR},
    // BASIC SYNTAX
    {U"while", KTYPE_BASIC_SYNTAX},
    {U"for", KTYPE_BASIC_SYNTAX},
    {U"if", KTYPE_BASIC_SYNTAX},
    {U"else", KTYPE_BASIC_SYNTAX},
    {U"switch", KTYPE_BASIC_SYNTAX},
    {U"case", KTYPE_BASIC_SYNTAX},
    {U"default", KTYPE_BASIC_SYNTAX},
    {U"return", KTYPE_BASIC_SYNTAX},
    {U"break", KTYPE_BASIC_SYNTAX},
    {U"continue", KTYPE_BASIC_SYNTAX},
    {U"struct", KTYPE_BASIC_SYNTAX},
    {U"class", KTYPE_BASIC_SYNTAX},
    // STORAGE
    {U"int", KTYPE_STORAGE},
    {U"short", KTYPE_STORAGE},
    {U"char", KTYPE_STORAGE},
    {U"long", KTYPE_STORAGE},
    {U"unsigned", KTYPE_STORAGE},
    {U"signed", KTYPE_STORAGE},
    {U"static", KTYPE_STORAGE},
    {U"void", KTYPE_STORAGE},
    {U"float", KTYPE_STORAGE},
    {U"double", KTYPE_STORAGE},
    {U"inline", KTYPE_STORAGE},
    {U"auto", KTYPE_STORAGE},
    {U"const", KTYPE_STORAGE},
    {U"int8", KTYPE_STORAGE},
    {U"int16", KTYPE_STORAGE},
    {U"int32", KTYPE_STORAGE},
    {U"int64", KTYPE_STORAGE},
    {U"uint8", KTYPE_STORAGE},
    {U"uint16", KTYPE_STORAGE},
    {U"uint32", KTYPE_STORAGE},
    {U"uint64", KTYPE_STORAGE},
    {U"int8_t", KTYPE_STORAGE},
    {U"int16_t", KTYPE_STORAGE},
    {U"int32_t", KTYPE_STORAGE},
    {U"int64_t", KTYPE_STORAGE},
    {U"uint8_t", KTYPE_STORAGE},
    {U"uint16_t", KTYPE_STORAGE},
    {U"uint32_t", KTYPE_STORAGE},
    {U"uint64_t", KTYPE_STORAGE},
    {U"size_t", KTYPE_STORAGE},
    {U"ssize_t", KTYPE_STORAGE},
    {U"i8", KTYPE_STORAGE},
    {U"i16", KTYPE_STORAGE},
    {U"i32", KTYPE_STORAGE},
    {U"i64", KTYPE_STORAGE},
    {U"u8", KTYPE_STORAGE},
    {U"u16", KTYPE_STORAGE},
    {U"u32", KTYPE_STORAGE},
    {U"u64", KTYPE_STORAGE}
};

const syntax syntax_c = {
    .keywords = keyword_syntax_c,
    .keywordCount = ARRAY_COUNT(keyword_syntax_c)
};

const syntax *selectedSyntax = &syntax_c;

static const byte UTF8_BOM[3] =     {0xEF,0xBB,0xBF};
static const byte UTF32LE_BOM[4] =  {0xFE, 0xFF, 0x00, 0x00}; 
static const byte UTF32BE_BOM[4] =  {0x00, 0x00, 0xFE, 0xFF};
static const byte UTF16LE_BOM[2] =  {0xFF, 0xFE};
static const byte UTF16BE_BOM[2] =  {0xFE, 0xFF};

const byte * const file_boms[FILE_FORMAT_COUNT] = {UTF8_BOM, UTF32LE_BOM, UTF32BE_BOM , UTF16LE_BOM,
    UTF16BE_BOM};
const u32 file_bom_lens[FILE_FORMAT_COUNT] = {sizeof(UTF8_BOM), sizeof(UTF32LE_BOM), sizeof(UTF32BE_BOM) , sizeof(UTF16LE_BOM),
    sizeof(UTF16BE_BOM)};

const char *const file_format_string[FILE_FORMAT_COUNT] = {
    "UTF8",
    "UTF32LE",
    "UTF32BE",
    "UTF16LE",
    "UTF16BE",
};

// 0 - CRLF, 1 - LF
const char *const newlines[2][FILE_FORMAT_COUNT] = {
    {
        [FORMAT_UTF8] =     (char[]){ C('\r'), C('\n') },
        [FORMAT_UTF32LE] =  (char[]){ C('\r'), C(0x00), C(0x00), C(0x00), C('\n'), C(0x00), C(0x00), C(0x00) },
        [FORMAT_UTF32BE] =  (char[]){ C(0x00), C(0x00), C(0x00), C('\r'), C(0x00), C(0x00), C(0x00), C('\n') },
        [FORMAT_UTF16LE] =  (char[]){ C('\r'), C(0x00), C('\n'), C(0x00) },
        [FORMAT_UTF16BE] =  (char[]){ C(0x00), C('\r'), C(0x00), C('\n') }
    },
    {
        [FORMAT_UTF8] =     (char[]){ C('\n') },
        [FORMAT_UTF32LE] =  (char[]){ C('\n'), C(0x00), C(0x00), C(0x00) },
        [FORMAT_UTF32BE] =  (char[]){ C(0x00), C(0x00), C(0x00), C('\n') },
        [FORMAT_UTF16LE] =  (char[]){ C('\n'), C(0x00) },
        [FORMAT_UTF16BE] =  (char[]){ C(0x00), C('\n') }
    }
};
const u32 newline_lens[2][FILE_FORMAT_COUNT] = {
    {
        [FORMAT_UTF8] =     2,
        [FORMAT_UTF32LE] =  8,
        [FORMAT_UTF32BE] =  8,
        [FORMAT_UTF16LE] =  4,
        [FORMAT_UTF16BE] =  4
    },
    {
        [FORMAT_UTF8] =     1,
        [FORMAT_UTF32LE] =  4,
        [FORMAT_UTF32BE] =  4,
        [FORMAT_UTF16LE] =  2,
        [FORMAT_UTF16BE] =  2
    }
};

const char *const end_line_name[] = {
    "CRLF", // \r\n
    "LF"    // \n only
};

const char *const bom_existance_string[] = {
    "NB",    // NO BOM
    "B"      // HAS BOM
};

const char helpFull[] =
    "Ctrl key combinations: \r\r"

        "\te -> enter/leave help\r"
        "\tq -> quit\r"
        "\to -> open new file\r"
        "\ts -> save current file\r"
        "\tg -> goto line\r"
        "\tf -> find\r\r"

        "\tw -> delete whole word left (same as ctrl+h)\r"
        "\th -> delete whole word left (same as ctrl+w)\r"
        "\tdel -> delete whole word right\r\r"

        "\tt -> show header\r"
        "\tp -> toggle syntax highlighting\r"
        "\tn -> toggle numbers\r"
        "\tu -> switch between utf16 and utf8 mode\r"
        "\tb -> toggle byte order mark (BOM)\r"
        "\tl -> switch line ending (CRLF/LF)\r\r"

        "\tr -> reload current file\r"
        "\tup/down -> scroll one line\r"
        "\tleft/right -> skip one word\r\r"

    "Alt key combinations: \r\r"

        "\tup -> move current row up\r"
        "\tdown -> move current row down\r"
        "\tleft -> previous buffer\r"
        "\tright -> next buffer\r\r"
;
const u64 helpFullLength = sizeof(helpFull) - 1;

const char defaultConfig[] =
    "# Keybinds for glyph. Any key not defined here will be used for its default purpose\n"
    "# Format: <ctrl><shift><alt><key> : <command>  (+ enables a modifier, - disables it)\n"
    "# Example: +--Q : COMMAND_QUIT  (Ctrl+Q)\n"
    "+--Q : COMMAND_QUIT\n"
    "+--E : COMMAND_OPEN_HELP\n"
    "+--S : COMMAND_SAVE\n"
    "+--O : COMMAND_LOAD\n"
    "+--N : COMMAND_SHOWNUMBER_TOGGLE\n"
    "+--T : COMMAND_SHOWHEADER_TOGGLE\n"
    "+--P : COMMAND_SYNTAX\n"
    "+--G : COMMAND_GOTO_LINE\n"
    "+--F : COMMAND_FIND\n"
    "+--U : COMMAND_SWITCH_CHARSET\n"
    "+--B : COMMAND_TOGGLE_BOM\n"
    "+--R : COMMAND_RELOAD_FILE\n"
    "+--W : COMMAND_REMOVE_WORD_LEFT\n"
    "+--H : COMMAND_REMOVE_WORD_LEFT\n"
    "+--L : COMMAND_SWITCH_LINE_END\n"
    "---SKEY_BACKSPACE : COMMAND_BACKSPACE\n"
    "---SKEY_ENTER : COMMAND_NEWLINE\n"
    "---SKEY_TAB : COMMAND_TAB\n"
    "---SKEY_UP : COMMAND_UP\n"
    "---SKEY_LEFT : COMMAND_LEFT\n"
    "---SKEY_RIGHT : COMMAND_RIGHT\n"
    "---SKEY_DOWN : COMMAND_DOWN\n"
    "---SKEY_PAGE_UP : COMMAND_PAGEUP\n"
    "---SKEY_PAGE_DOWN : COMMAND_PAGEDOWN\n"
    "---SKEY_INSERT : COMMAND_INSERT\n"
    "---SKEY_HOME : COMMAND_HOME\n"
    "---SKEY_END : COMMAND_END\n"
    "---SKEY_DELETE : COMMAND_DELETE\n"
    "+--SKEY_DELETE : COMMAND_REMOVE_WORD_RIGHT\n"
    "+--SKEY_UP : COMMAND_OFFSET_UP\n"
    "+--SKEY_DOWN : COMMAND_OFFSET_DOWN\n"
    "+--SKEY_RIGHT : COMMAND_SKIP_WORD_RIGHT\n"
    "+--SKEY_LEFT : COMMAND_SKIP_WORD_LEFT\n"
    "--+SKEY_UP : COMMAND_MOVE_ROW_UP\n"
    "--+SKEY_DOWN : COMMAND_MOVE_ROW_DOWN\n"
    "--+SKEY_RIGHT : COMMAND_NEXT_BUFFER\n"
    "--+SKEY_LEFT : COMMAND_PREV_BUFFER\n"
;
const u64 defaultConfigLength = sizeof(defaultConfig) - 1;

const command_type default_keybind[TABLE_COUNT][TABLE_KEY_COUNT] = {
    [UNMOD_TABLE_INDEX] = {
        [SKEY_NONE] = COMMAND_UNBOUND, // Always unbound

        [SKEY_ESCAPE] = COMMAND_NEUTRAL,
        [SKEY_ENTER] = COMMAND_NEWLINE,
        [SKEY_TAB] = COMMAND_TAB,
        [SKEY_BACKSPACE] = COMMAND_BACKSPACE,
        [SKEY_UP] = COMMAND_UP,
        [SKEY_DOWN] = COMMAND_DOWN,
        [SKEY_LEFT] = COMMAND_LEFT,
        [SKEY_RIGHT] = COMMAND_RIGHT,
        [SKEY_HOME] = COMMAND_HOME,
        [SKEY_END] = COMMAND_END,
        [SKEY_INSERT] = COMMAND_INSERT,
        [SKEY_DELETE] = COMMAND_DELETE,
        [SKEY_PAGE_UP] = COMMAND_PAGEUP,
        [SKEY_PAGE_DOWN] = COMMAND_PAGEDOWN,

        // [SKEY_F1] = COMMAND_NEUTRAL,
        // [SKEY_F2] = COMMAND_NEUTRAL,
        // [SKEY_F3] = COMMAND_NEUTRAL,
        // [SKEY_F4] = COMMAND_NEUTRAL,
        // [SKEY_F5] = COMMAND_NEUTRAL,
        // [SKEY_F6] = COMMAND_NEUTRAL,
        // [SKEY_F7] = COMMAND_NEUTRAL,
        // [SKEY_F8] = COMMAND_NEUTRAL,
        // [SKEY_F9] = COMMAND_NEUTRAL,
        // [SKEY_F10] = COMMAND_NEUTRAL,
        // [SKEY_F11] = COMMAND_NEUTRAL,
        // [SKEY_F12] = COMMAND_NEUTRAL,
        // [COMMAND_KEY('A')] = COMMAND_NEUTRAL,
    },
    [CTRL_TABLE_INDEX] = {
        [SKEY_UP] = COMMAND_OFFSET_UP,
        [SKEY_DOWN] = COMMAND_OFFSET_DOWN,
        [SKEY_RIGHT] = COMMAND_SKIP_WORD_RIGHT,
        [SKEY_LEFT] = COMMAND_SKIP_WORD_LEFT,
        [SKEY_DELETE] = COMMAND_REMOVE_WORD_RIGHT,

        [COMMAND_KEY('Q')] = COMMAND_QUIT,
        [COMMAND_KEY('E')] = COMMAND_OPEN_HELP,
        [COMMAND_KEY('S')] = COMMAND_SAVE,
        [COMMAND_KEY('O')] = COMMAND_LOAD,
        [COMMAND_KEY('N')] = COMMAND_SHOWNUMBER_TOGGLE,
        [COMMAND_KEY('T')] = COMMAND_SHOWHEADER_TOGGLE,
        [COMMAND_KEY('P')] = COMMAND_SYNTAX,
        [COMMAND_KEY('G')] = COMMAND_GOTO_LINE,
        [COMMAND_KEY('F')] = COMMAND_FIND,
        [COMMAND_KEY('U')] = COMMAND_SWITCH_CHARSET,
        [COMMAND_KEY('R')] = COMMAND_RELOAD_FILE,
        [COMMAND_KEY('W')] = COMMAND_REMOVE_WORD_LEFT,
        [COMMAND_KEY('H')] = COMMAND_REMOVE_WORD_LEFT,
        [COMMAND_KEY('B')] = COMMAND_TOGGLE_BOM,
        [COMMAND_KEY('L')] = COMMAND_SWITCH_LINE_END,
    },
    [ALT_TABLE_INDEX] = {
        [SKEY_UP] = COMMAND_MOVE_ROW_UP,
        [SKEY_DOWN] = COMMAND_MOVE_ROW_DOWN,
        [SKEY_RIGHT] = COMMAND_NEXT_BUFFER,
        [SKEY_LEFT] = COMMAND_PREV_BUFFER
    },
    [SHIFT_TABLE_INDEX] = {},
    [CTRL_ALT_TABLE_INDEX] = {}
};
command_type keybind[TABLE_COUNT][TABLE_KEY_COUNT];
command_type loaded_keybind[TABLE_COUNT][TABLE_KEY_COUNT];