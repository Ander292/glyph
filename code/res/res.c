#include "res.h"
#include "command_types.h"
#include "escape.h"
#include "syntax_types.h"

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


const char *const Formats[] = {
    "UTF8",
    "UTF16",
    "BIN",
    "UNUSED"
};

const char *const EndLine[] = {
    "CRLF", // \r\n
    "LF"    // \n only
};

const char helpFull[] =
    "Ctrl key combinations: \r\r"

        "\te -> enter/leave help\r"
        "\tq -> quit\r"
        "\to -> open new file\r"
        "\ts -> save current file\r"
        "\tg -> goto line\r\r"

        "\th -> same as ctrl+backspace, delete whole word\r\r"
        
        "\tt -> show header\r"
        "\tp -> toggle syntax highlighting\r"
        "\tn -> toggle numbers\r"
        "\tu -> switch between utf16 and utf8 mode\r"

        "\tr -> read-only mode\r\r"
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
    "+--R : COMMAND_TOGGLE_READONLY\n"
    "+--W : COMMAND_REMOVE_WORD_LEFT\n"
    "+--H : COMMAND_REMOVE_WORD_LEFT\n"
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

#if 0
const command_type default_keybind[KEYBIND_COUNT] = {
    [KEY_CTRL_Q] = COMMAND_QUIT,
    [KEY_CTRL_E] = COMMAND_OPEN_HELP,
    [KEY_CTRL_S] = COMMAND_SAVE,
    [KEY_CTRL_O] = COMMAND_LOAD,
    [KEY_CTRL_N] = COMMAND_SHOWNUMBER_TOGGLE,
    [KEY_CTRL_T] = COMMAND_SHOWHEADER_TOGGLE,
    [KEY_CTRL_P] = COMMAND_SYNTAX,
    [KEY_CTRL_G] = COMMAND_GOTO_LINE,
    [KEY_CTRL_F] = COMMAND_FIND,
    [KEY_CTRL_U] = COMMAND_SWITCH_CHARSET,
    [KEY_CTRL_R] = COMMAND_TOGGLE_READONLY,

    [KEY_CTRL_W] = COMMAND_REMOVE_WORD_LEFT,
    [KEY_CTRL_H] = COMMAND_REMOVE_WORD_LEFT,

    [KEY_BACKSPACE] = COMMAND_BACKSPACE,
    
    //[KEY_NEWLINE] = COMMAND_NEWLINE,
    [KEY_CARRIAGE] = COMMAND_NEWLINE,
    [KEY_TAB] = COMMAND_TAB,

    [KEY_UP_ARROW] = COMMAND_UP,
    [KEY_LEFT_ARROW] = COMMAND_LEFT,
    [KEY_RIGHT_ARROW] = COMMAND_RIGHT,
    [KEY_DOWN_ARROW] = COMMAND_DOWN,
    [KEY_PAGEUP] = COMMAND_PAGEUP,
    [KEY_PAGEDOWN] = COMMAND_PAGEDOWN,
    [KEY_INSERT] = COMMAND_INSERT,
    [KEY_HOME] = COMMAND_HOME,
    [KEY_END] = COMMAND_END,

    [KEY_DELETE] = COMMAND_DELETE,
    [KEY_CTRL_DELETE] = COMMAND_REMOVE_WORD_RIGHT,
    //[KEY_ALT_DELETE] = COMMAND_ALT_DELETE,
    
    [KEY_CTRL_UP_ARROW] = COMMAND_OFFSET_UP,
    [KEY_CTRL_DOWN_ARROW] = COMMAND_OFFSET_DOWN,
    [KEY_CTRL_RIGHT_ARROW] = COMMAND_SKIP_WORD_RIGHT,
    [KEY_CTRL_LEFT_ARROW] = COMMAND_SKIP_WORD_LEFT,
    [KEY_ALT_UP_ARROW] = COMMAND_MOVE_ROW_UP,
    [KEY_ALT_DOWN_ARROW] = COMMAND_MOVE_ROW_DOWN,
    [KEY_ALT_RIGHT_ARROW] = COMMAND_NEXT_BUFFER,
    [KEY_ALT_LEFT_ARROW] = COMMAND_PREV_BUFFER
};

command_type keybind[KEYBIND_COUNT];
command_type loaded_keybind[KEYBIND_COUNT];
#else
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
        [COMMAND_KEY('R')] = COMMAND_TOGGLE_READONLY,
        [COMMAND_KEY('W')] = COMMAND_REMOVE_WORD_LEFT,
        [COMMAND_KEY('H')] = COMMAND_REMOVE_WORD_LEFT,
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
#endif