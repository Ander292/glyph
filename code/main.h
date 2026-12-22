#ifndef MAIN_H
#define MAIN_H

/**
 *  READ --bytes--> PARSER --utf32 characters--> INSERT_INTO_ROWS_LIST --utf8 for screen--> WRITE
 *                       | ------commands------> EXECUTE_COMMAND
 * 
 *  READ:
 *      ReadingInputEvents --sends escape sequences--> READ --bytes--> ...
 */

#include <time.h>
#include "string/buffer.h"
#include "string/list.h"

typedef struct editor_message{
    char Data[256];
    time_t PostTime;
    time_t Duration;
} editor_message;

#define FILE_PATH_LENGTH 512
#define ROW_OVERHIGHLIGHT_COUNT 40
#define TAB_SPACE_SIZE 4

#define DEFAULT_CURSOR_MAXIMUM_X INT_MAX
#define DEFAULT_CURSOR_MAXIMUM_Y INT_MAX

#define EDITOR_STATE_COUNT 33

typedef struct editor_state{
    u32 Flags;

    int_pair Cursor; /* The possition of the cursor inside the internal buffer */
    //int_pair oldCursor; /* The possitions in the main buffer, saved here during altbuffer switches */
    int_pair Offset;

    char File[FILE_PATH_LENGTH];
    string_list List;
} editor_state;

typedef struct global_editor_state{
    u32 Flags;

    editor_state states[EDITOR_STATE_COUNT];
    u32 stateCount;
    editor_message Message;

    int_pair maxCursor;
    i32 TextOffsetTop, TextOffsetLeft;
} global_editor_state;

extern global_editor_state E;
extern console_info GlobalConsoleInfo;

#define GLOBAL_STRUCT_NAME E

#define messageDurationDefault 5
#define messageDurationInfinite 0
#define postEditorMessage(duration, text, ...) messageCreate(&GLOBAL_STRUCT_NAME.Message, duration, text, ##__VA_ARGS__)
#define clearEditorMessage() messageCreate(&GLOBAL_STRUCT_NAME.Message, 0, "")

#define TEST_FLAG(flags, flag) (((flags) & (flag)) != 0)
#define SET_FLAG(flags, flag) ((flags) |= (flag))
#define CLEAR_FLAG(flags, flag) ((flags) &= (~(flag)))
#define TOGGLE_FLAG(flags, flag) ((flags) = (flags) ^ (flag))


/* Debug macros */
#ifdef DEBUG
#define debug_check(expr) if(expr)
#define Breakpoint __asm__ volatile("int 3\n\t");
#else
#define debug_check(expr) if(false)
#define Breakpoint
#endif /* DEBUG */

#define IS_PRINTABLE_CHAR(c) ((c) >= 32 && c != 127)


#define GLOBAL_FLAGS GLOBAL_STRUCT_NAME.Flags

#define CURRENT_LOCAL_STRUCT GLOBAL_STRUCT_NAME.states[GET_EDITOR_ID()]
#define CURRENT_LOCAL_FLAGS CURRENT_LOCAL_STRUCT.Flags

#define EC CURRENT_LOCAL_STRUCT

#define TEST_FLAG_GLOBAL(flag) TEST_FLAG(GLOBAL_FLAGS, flag)
#define SET_FLAG_GLOBAL(flag) SET_FLAG(GLOBAL_FLAGS, flag)
#define CLEAR_FLAG_GLOBAL(flag) CLEAR_FLAG(GLOBAL_FLAGS, flag)
#define TOGGLE_FLAG_GLOBAL(flag) TOGGLE_FLAG(GLOBAL_FLAGS, flag)

#define TEST_FLAG_LOCAL(flag) TEST_FLAG(CURRENT_LOCAL_FLAGS, flag)
#define SET_FLAG_LOCAL(flag) SET_FLAG(CURRENT_LOCAL_FLAGS, flag)
#define CLEAR_FLAG_LOCAL(flag) CLEAR_FLAG(CURRENT_LOCAL_FLAGS, flag)
#define TOGGLE_FLAG_LOCAL(flag) TOGGLE_FLAG(CURRENT_LOCAL_FLAGS, flag)


/**
 * GLOBAL FLAGS structure (bit by bit):
 *   altbuf   global 
 *  aaaaaaaa RxxxxIHN
 *  ┃┃┃┃┃┃┃┃ ┃   ┃┃┃┃
 *  ┗┻┻╋┻┻┻┛ ┃   ┃┃┃┗> SHOWNUMBERS flag
 *     ┃     ┃   ┃┃┗━> SHOWHEADER flag
 *     ┃     ┃   ┃┗━━> INSERT_MODE flag (if character inserts cause shifting of others after it)
 *     ┃     ┃   ┗━━━> SYNTAX flag
 *     ┃     ┗━━━━━━━> RUNNING flag
 *     ┃
 *     ┗━━━━━━━━━━━━━> Current editor id (use to get GET_EDITOR_ID())
 */

#define GLOBAL_FLAG_SHOWNUMBERS    (1 << 0)
#define GLOBAL_FLAG_SHOWHEADER     (1 << 1)
#define GLOBAL_FLAG_INSERT         (1 << 2)
#define GLOBAL_FLAG_SYNTAX         (1 << 3)
#define GLOBAL_FLAG_RUNNING        (1 << 7)

#define ALTVIEW_SHIFT       (8)
#define ALTVIEW_MASK        (0xff)

#define GET_EDITOR_ID()      (((GLOBAL_FLAGS) >> ALTVIEW_SHIFT) & ALTVIEW_MASK)
#define SET_EDITOR_ID(f)     ((GLOBAL_FLAGS) = (((GLOBAL_FLAGS) & ~(ALTVIEW_MASK << ALTVIEW_SHIFT)) | (((f) & ALTVIEW_MASK) << ALTVIEW_SHIFT)))

#define DEFAULT_GLOBAL_FLAGS (GLOBAL_FLAG_RUNNING | GLOBAL_FLAG_SHOWHEADER | GLOBAL_FLAG_SHOWNUMBERS | GLOBAL_FLAG_INSERT | GLOBAL_FLAG_SYNTAX)

/**
 * FLAGS structure (bit by bit):
 *    file    editor 
 *  xxxeeebn IxFfxTOD
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┃┃  
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┃┃  
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┃┃ 
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┃┃
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┃┗━━━> DIRTY flag (set if the file has been edited since last save/load
 *     ┃┃┃┃┃ ┃ ┃┃ ┃┗━━━━> READONLY flag (if true then insertion into the rows is prohibited)
 *     ┃┃┃┃┃ ┃ ┃┃ ┗━━━━━> TO_RENDER flag (will not rerender the scren if its zero)
 *     ┃┃┃┃┃ ┃ ┃┃
 *     ┃┃┃┃┃ ┃ ┃┗━━━━━━━> TO_FORMAT flag (will format syntax before next render)
 *     ┃┃┃┃┃ ┃ ┗━━━━━━━━> FORCE flag (will not check file type on reload)
 *     ┃┃┃┃┃ ┗━━━━━━━━━━> INITIALIZED flag (set if the buffer is used)
 *     ┃┃┃┃┗━━━━━━━━━━━━━━━━━━> NEWLINE_ENTER flag (\n is interpreted as enter. Used when reading LF files)
 *     ┃┃┃┗━━━━━━━━━━━━━━━━━━━> HAS_BOM
 *     ┗┻┻━━━━━━━━━━━━━━━━━━━━> FILE_FORMAT
 *     
 */

/* File format flags */
#define FORMAT_SHIFT    (10)
#define FORMAT_MASK     (0x7)
// #define FORMAT_UTF8     (0)
// #define FORMAT_UTF16    (1)
// #define FORMAT_BIN      (2)
// #define FORMAT_UNUSED   (3)
typedef enum fileFormat{
    FORMAT_UTF8,
    FORMAT_UTF32LE,
    FORMAT_UTF32BE,
    FORMAT_UTF16LE,
    FORMAT_UTF16BE,
    FORMAT_COUNT, // Count of usable formats
    FORMAT_BIN,
    FORMAT_UNUSED,
} fileFormat;

#define GET_LOCAL_FORMAT_NUMBER()   (((CURRENT_LOCAL_FLAGS) >> FORMAT_SHIFT) & FORMAT_MASK)
#define SET_LOCAL_FORMAT_NUMBER(f)  ((CURRENT_LOCAL_FLAGS) = (((CURRENT_LOCAL_FLAGS) & ~(FORMAT_MASK << FORMAT_SHIFT)) | (((f) & FORMAT_MASK) << FORMAT_SHIFT)))
#define GET_FORMAT_STRING(f)        (file_format_string[f])

#define FLAG_DIRTY          (1 << 0)
#define FLAG_READONLY       (1 << 1)
#define FLAG_RDONLY         FLAG_READONLY
#define FLAG_RENDER         (1 << 2)

#define FLAG_FORMAT         (1 << 4)
#define FLAG_FORCE          (1 << 5)

#define FLAG_INITIALIZED    (1 << 7)
#define FLAG_NEWLINE_ENTER  (1 << 8)
#define FLAG_HAS_BOM        (1 << 9)

#ifdef UNIX
#define DEFAULT_LOCAL_FLAGS (FLAG_NEWLINE_ENTER | FLAG_INITIALIZED)
#else
#define DEFAULT_LOCAL_FLAGS (FLAG_INITIALIZED)
#endif


#endif /* MAIN_H */
