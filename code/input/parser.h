#ifndef INPUT_PARSER_H
#define INPUT_PARSER_H

#include "types.h"
// #include "res/command_types.h"
#include "system/io.h"
#include "string/char.h"

/* input.c */

typedef enum input_event_type{
    EV_NONE = 0,
    EV_CHAR,
    EV_KEY,
    EV_PASTE_START,
    EV_PASTE_END
} input_event_type;

enum{
    MOD_SHIFT = 1 << 0,
    MOD_ALT   = 1 << 1,
    MOD_CTRL  = 1 << 2,
};

typedef enum special_key_code{
    SKEY_NONE = 0,
    SKEY_ESCAPE,
    SKEY_ENTER,
    SKEY_TAB,
    SKEY_BACKSPACE,
    SKEY_UP,
    SKEY_DOWN,
    SKEY_LEFT,
    SKEY_RIGHT,
    SKEY_HOME,
    SKEY_END,
    SKEY_INSERT,
    SKEY_DELETE,
    SKEY_PAGE_UP,
    SKEY_PAGE_DOWN,
    SKEY_F1,
    SKEY_F2,
    SKEY_F3,
    SKEY_F4,
    SKEY_F5,
    SKEY_F6,
    SKEY_F7,
    SKEY_F8,
    SKEY_F9,
    SKEY_F10,
    SKEY_F11,
    SKEY_F12,
    SKEY_COUNT
} special_key_code;


typedef struct input_event{
    input_event_type type;
    union{
        special_key_code key;
        wchar32 codepoint;
    };
    u8 modifiers;
} input_event;

#define EVENT_FROM_SKEY(skey) (input_event){.type = EV_KEY, .key = (skey)}
#define EVENT_FROM_CHAR(c) (input_event){.type = EV_CHAR, .codepoint = (c)}
#define EVENT_FROM_CTRL_CHAR(c) (input_event){.type = EV_CHAR, \
    .codepoint = UNCTRL_KEY(c), .modifiers = MOD_CTRL}
    
input_event GetNextInputEvent();
bool32 IsCommand(input_event ev);


#define IsPrintable(ev) !IsCommand(ev)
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

extern const char* const special_key_code_str[];
extern const char* const command_type_str[];

#endif /* INPUT_PARSER_H */
