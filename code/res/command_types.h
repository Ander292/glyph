#ifndef COMMAND_TYPES_H
#define COMMAND_TYPES_H

#include <memory.h>
#include "input/parser.h"

#if 0
typedef enum command_key{
    KEY_UNMAPPED,
    KEY_CTRL_Q,
    KEY_CTRL_E,
    KEY_CTRL_S,
    KEY_CTRL_O,

    KEY_CTRL_N,
    KEY_CTRL_T,
    KEY_CTRL_P,
    
    KEY_CTRL_G,
    KEY_CTRL_F,
    KEY_CTRL_U,
    KEY_CTRL_R,

    KEY_CTRL_W,
    KEY_CTRL_H, // KEY_BACKSPACE, 127

    KEY_CTRL_L,

    KEY_CTRL_A,
    KEY_CTRL_B,
    KEY_CTRL_D,
    KEY_CTRL_K,
    KEY_CTRL_X,
    KEY_CTRL_Y,
    KEY_CTRL_Z,

    KEY_CTRL_BACKSLASH,
    KEY_CTRL_RIGHT_BRACKET,
    KEY_CTRL_CARET,
    KEY_CTRL_UNDERSCORE,

    KEY_ESCAPE,
    KEY_DELETE,
    KEY_NEWLINE,
    KEY_CARRIAGE,
    KEY_TAB,
    KEY_BACKSPACE, //127
    KEY_CTRL_BACKSPACE,
    KEY_ALT_BACKSPACE,

    KEY_UP_ARROW,
    KEY_LEFT_ARROW,
    KEY_RIGHT_ARROW,
    KEY_DOWN_ARROW,

    KEY_PAGEUP,
    KEY_PAGEDOWN,
    KEY_HOME,
    KEY_END,

    KEY_INSERT,
    KEY_CTRL_DELETE,
    KEY_ALT_DELETE,    

    KEY_CTRL_UP_ARROW,
    KEY_CTRL_DOWN_ARROW,
    KEY_CTRL_RIGHT_ARROW,
    KEY_CTRL_LEFT_ARROW,

    
    KEY_ALT_UP_ARROW,
    KEY_ALT_DOWN_ARROW,
    KEY_ALT_RIGHT_ARROW,
    KEY_ALT_LEFT_ARROW,

    KEYBIND_COUNT
} command_key;
#endif
typedef enum command_type{
    COMMAND_NEUTRAL,
    COMMAND_UNBOUND = 1, // Used to unbind a key completely instead of using the default
    COMMAND_QUIT,
    COMMAND_OPEN_HELP,
    COMMAND_SAVE,
    COMMAND_LOAD,

    COMMAND_SHOWNUMBER_TOGGLE,
    COMMAND_SHOWHEADER_TOGGLE,
    COMMAND_SYNTAX,
    COMMAND_INSERT,

    COMMAND_GOTO_LINE,
    COMMAND_FIND,

    COMMAND_SWITCH_CHARSET,
    COMMAND_TOGGLE_READONLY,

    COMMAND_BACKSPACE,
    COMMAND_REMOVE_WORD_LEFT,
    COMMAND_DELETE,
    COMMAND_REMOVE_WORD_RIGHT,

    //COMMAND_NEWLINE,
    COMMAND_NEWLINE,
    COMMAND_TAB,

    COMMAND_UP,
    COMMAND_LEFT,
    COMMAND_RIGHT,
    COMMAND_DOWN,
    COMMAND_PAGEUP,
    COMMAND_PAGEDOWN,
    COMMAND_HOME,
    COMMAND_END,

    COMMAND_OFFSET_UP,
    COMMAND_OFFSET_DOWN,
    COMMAND_SKIP_WORD_RIGHT,
    COMMAND_SKIP_WORD_LEFT,

    
    COMMAND_MOVE_ROW_UP,
    COMMAND_MOVE_ROW_DOWN,
    COMMAND_NEXT_BUFFER,
    COMMAND_PREV_BUFFER,
    
    COMMAND_COUNT
} command_type;

// ctrl, alt, shift table
#define TABLE_KEY_COUNT (SKEY_COUNT + ('Z'-'A' + 1))
#define TABLE_COUNT (5)

#define UNMOD_TABLE_INDEX 0
#define CTRL_TABLE_INDEX 1
#define ALT_TABLE_INDEX 2
#define SHIFT_TABLE_INDEX 3
#define CTRL_ALT_TABLE_INDEX 4
 
extern const command_type default_keybind[TABLE_COUNT][TABLE_KEY_COUNT];
extern const command_type keybind[TABLE_COUNT][TABLE_KEY_COUNT];
extern const command_type loaded_keybind[TABLE_COUNT][TABLE_KEY_COUNT];

static inline void resetKeybindsToDefault(){
    memcpy(keybind, default_keybind, TABLE_COUNT * TABLE_KEY_COUNT * sizeof(special_key_code));
}

static inline void resetKeybinds(){
    for(u32 tableIndex = 0; tableIndex < TABLE_COUNT; tableIndex++){
        for(u32 keyIndex = 0; keyIndex < TABLE_KEY_COUNT; keyIndex++){
            if(loaded_keybind[tableIndex][keyIndex]){
                keybind[tableIndex][keyIndex] = loaded_keybind[tableIndex][keyIndex];
            }else{
                keybind[tableIndex][keyIndex] = default_keybind[tableIndex][keyIndex];
            }
        }
    }
}

static inline int_pair getKeybindIndex(input_event ev){
    u32 tableIndex = UNMOD_TABLE_INDEX;
    u32 keyIndex = 0;
    switch(ev.modifiers){
        case MOD_SHIFT:             tableIndex = SHIFT_TABLE_INDEX;
        case MOD_CTRL:              tableIndex = CTRL_TABLE_INDEX;
        case MOD_ALT:               tableIndex = ALT_TABLE_INDEX;
        case MOD_CTRL | MOD_ALT:    tableIndex = CTRL_ALT_TABLE_INDEX;
        default:                    tableIndex = UNMOD_TABLE_INDEX;
    }

    switch(ev.type){
        case EV_CHAR:               keyIndex = (ev.codepoint & 0xdf) - 'A' + SKEY_COUNT; break;
        case EV_KEY:                keyIndex = ev.key; break;
        default:                    return (int_pair){-1, -1};
    }

    return (int_pair){keyIndex, tableIndex};
}

static inline void resetKeybind(input_event ev){
    int_pair index = getKeybindIndex(ev);
    keybind[index.Y][index.X] = default_keybind[index.Y][index.X];
}

static inline command_type translateKey(input_event ev){
    int_pair index = getKeybindIndex(ev);
    return keybind[index.Y][index.X];
}

static inline void assingKey(input_event ev, command_type command){
    int_pair index = getKeybindIndex(ev);
    keybind[index.Y][index.X] = command;
}

#define COMMAND_OPEN COMMAND_LOAD
#define COMMAND_SEARCH COMMAND_FIND

#endif /* COMMAND_TYPES_H */
