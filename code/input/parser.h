#ifndef INPUT_PARSER_H
#define INPUT_PARSER_H

#include "types.h"
#include "res/command_types.h"
#include "system/io.h"
#include "char.h"

/* input.c */

typedef enum input_event_type{
    EV_NONE = 0,
    EV_CHAR,
    EV_KEY,
    EV_PASTE_START,
    EV_PASTE_END
} input_event_type;

typedef enum special_key_code{
    KEY_NONE = 0,
    KEY_ESCAPE, KEY_ENTER, KEY_TAB, KEY_BACKSPACE,
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_HOME, KEY_END, KEY_INSERT, KEY_DELETE,
    KEY_PAGE_UP, KEY_PAGE_DOWN,
    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
    KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12
} special_key_code;


enum{
    MOD_SHIFT = 1 << 0,
    MOD_ALT   = 1 << 1,
    MOD_CTRL  = 1 << 2
};

typedef struct input_event{
    input_event_type type;
    union{
        special_key_code key;
        wchar32 codepoint;
    };
    u8 modifiers;
} input_event;

input_event GetNextInputEvent();

typedef enum parser_state{
    S_GROUND = 0,   /* Default state, uncertain */
    S_ESC,          /* Escape identified */
    S_CSI,          /* ESC [ */
    S_SS3,          /* ESC O */
    S_OSC,          /* ESC ] */
    S_OSC_ESC,
    S_STRING,       /* ESC P / ^ / _ */
    S_STRING_ESC
} parser_state;

#define MAX_CSI_PARAMS 8
typedef struct vt_parser{
    parser_state state;

    u32 params[MAX_CSI_PARAMS]; // csi params
    u8 param_count;
    u32 param;
    bool32 param_started;
    char csi_private;     /* '?', '>', '<', '=' */

    char utf8[4];
    u8 utf8_len;
    u8 utf8_need;
} vt_parser;

bool32 vt_Feed(vt_parser *p, u8 b, input_event *ev);
bool32 vt_Timeout(vt_parser *p, input_event *ev);

#define CTRL_KEY(k) ((k) & 0x1f)
#define UNCTRL_KEY(k) ((k) | 0x60)

#define INVALID_CHAR 0xFFFD

/* config.c */

void parseConfigFile(const char *config);

extern const char* const command_key_str[];
extern const char* const command_type_str[];

#endif /* INPUT_PARSER_H */
