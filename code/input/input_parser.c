#include "parser.h"
#include "main.h"

#include <string.h>


static inline bool32 emit_key(input_event *ev, special_key_code key, u8 mods){
    ev->type = EV_KEY;
    ev->key = key;
    ev->modifiers = mods;
    return true;
}

static bool32 ss3_dispatch(u8 final, input_event *ev){
    switch(final){
        case 'A': return emit_key(ev, SKEY_UP, 0);
        case 'B': return emit_key(ev, SKEY_DOWN, 0);
        case 'C': return emit_key(ev, SKEY_RIGHT, 0);
        case 'D': return emit_key(ev, SKEY_LEFT, 0);
        case 'H': return emit_key(ev, SKEY_HOME, 0);
        case 'F': return emit_key(ev, SKEY_END, 0);
        case 'P': return emit_key(ev, SKEY_F1, 0);
        case 'Q': return emit_key(ev, SKEY_F2, 0);
        case 'R': return emit_key(ev, SKEY_F3, 0);
        case 'S': return emit_key(ev, SKEY_F4, 0);
    }
    return false;
}

/*** CSI ***/

static inline void csi_reset(vt_parser *p){
    p->param_count = 0;
    p->param = 0;
    p->param_started = false;
    p->csi_private = 0;
}

static inline u8 csi_modifiers(const vt_parser *p){
    u32 m = (p->param_count >= 2) ? p->params[1] : 1;
    u8 mods = 0;

    if(m == 0) m = 1;
    m--;

    if(m & 1) mods |= MOD_SHIFT;
    if(m & 2) mods |= MOD_ALT;
    if(m & 4) mods |= MOD_CTRL;

    return mods;
}

static inline void csi_push_param(vt_parser *p){
    if(p->param_count < MAX_CSI_PARAMS){
        p->params[p->param_count++] = p->param_started ? p->param : 0;
    }
    p->param = 0;
    p->param_started = false;
}

static bool32 csi_dispatch(vt_parser *p, u8 final, input_event *ev){
    u32 p1 = p->param_count ? p->params[0] : 0;
    u8 mods = csi_modifiers(p);

    switch(final){
        case 'A': return emit_key(ev, SKEY_UP, mods);
        case 'B': return emit_key(ev, SKEY_DOWN, mods);
        case 'C': return emit_key(ev, SKEY_RIGHT, mods);
        case 'D': return emit_key(ev, SKEY_LEFT, mods);
        case 'H': return emit_key(ev, SKEY_HOME, mods);
        case 'F': return emit_key(ev, SKEY_END, mods);
        case 'Z': return emit_key(ev, SKEY_TAB, MOD_SHIFT);

        case '~':
            switch(p1){
                case 1: case 7: return emit_key(ev, SKEY_HOME, mods);
                case 2:          return emit_key(ev, SKEY_INSERT, mods);
                case 3:          return emit_key(ev, SKEY_DELETE, mods);
                case 4: case 8: return emit_key(ev, SKEY_END, mods);
                case 5:          return emit_key(ev, SKEY_PAGE_UP, mods);
                case 6:          return emit_key(ev, SKEY_PAGE_DOWN, mods);

                case 11: return emit_key(ev, SKEY_F1, mods);
                case 12: return emit_key(ev, SKEY_F2, mods);
                case 13: return emit_key(ev, SKEY_F3, mods);
                case 14: return emit_key(ev, SKEY_F4, mods);
                case 15: return emit_key(ev, SKEY_F5, mods);
                case 17: return emit_key(ev, SKEY_F6, mods);
                case 18: return emit_key(ev, SKEY_F7, mods);
                case 19: return emit_key(ev, SKEY_F8, mods);
                case 20: return emit_key(ev, SKEY_F9, mods);
                case 21: return emit_key(ev, SKEY_F10, mods);
                case 23: return emit_key(ev, SKEY_F11, mods);
                case 24: return emit_key(ev, SKEY_F12, mods);

                case 200: ev->type = EV_PASTE_START; return true;
                case 201: ev->type = EV_PASTE_END; return true;
            }
            return false;

        /*
         * These share the CSI stream but are not keyboard keys.
         * Consume them so they never become text.
         */
        case 'R': /* cursor position report: ESC[row;colR */
        case 'c': /* device attributes */
        case 'y': /* DECRPM report */
        case 'n': /* device status report */
        case 't': /* window operation reply */
        case 'q': /* XTVERSION / DECLL */
        case 'u': /* kitty keyboard report */
            return false;

        default:
            return false;
    }
}

/*** Ground ***/

static inline bool32 emit_char(input_event *ev, u32 cp, u8 mods){
    ev->type = EV_CHAR;
    ev->codepoint = cp;
    ev->modifiers = mods;
    return true;
}

static bool32 feed_ground(vt_parser *p, u8 b, input_event *ev){
    /* Switching to escape in case of \x1b byte */
    if(b == ESC_SEQ[0]){
        p->state = S_ESC;
        return false;
    }

    /* Handling singlebyte commands */
    if(b == '\r' || b == '\n')  return emit_key(ev, SKEY_ENTER, 0);
    if(b == '\t')               return emit_key(ev, SKEY_TAB, 0);
    if(b == 0x7F)               return emit_key(ev, SKEY_BACKSPACE, 0);
    //if(b == 0x08)               return emit_key(ev, SKEY_BACKSPACE, MOD_CTRL);
    /* Handling singlebyte characters */
    if(b < 0x20)                return emit_char(ev, (u32)UNCTRL_KEY(b), MOD_CTRL);
    if(b < 0x80)                return emit_char(ev, (u32)b, 0);

    /* UTF-8 byte. If its the first encountered check byte count */
    if(p->utf8_need == 0){
        p->utf8[0] = b;
        p->utf8_len = 1;

        i32 byteCount = charGetByteCount(b);
        if(byteCount == 0){
            p->utf8_len = 0;
            return emit_char(ev, INVALID_CHAR, 0); /* invalid lead byte */
        }else{
            p->utf8_need = byteCount - 1;
        }
        
        return false;
    }

    if((b & 0xC0) != 0x80){
        p->utf8_need = 0;
        p->utf8_len = 0;
        return emit_char(ev, INVALID_CHAR, 0); /* invalid continuation */
    }

    /* Appending to the utf8 sequence, emiting a char event if complete */
    p->utf8[p->utf8_len++] = b;
    p->utf8_need--;
    if(p->utf8_need != 0) return false;
    else{
        u32 cp = multibyteToWchar32(p->utf8, p->utf8_len);

        p->utf8_len = 0;
        return emit_char(ev, cp, 0);
    }
}

/*** Global ***/

bool32 vt_Feed(vt_parser *p, u8 b, input_event *ev){
    memset(ev, 0, sizeof(*ev));

    switch(p->state){
        case S_GROUND: // Character/utf8 codepoint or ESC
            return feed_ground(p, b, ev);
        case S_ESC: // Escape sequence, checking type and transfering state
            switch(b){
                case '[':
                    p->state = S_CSI;
                    csi_reset(p);
                    return false;
                case 'O':
                    p->state = S_SS3;
                    return false;
                case ']':
                    p->state = S_OSC;
                    return false;
                case 'P':
                case '^':
                case '_':
                    p->state = S_STRING;
                    return false;
                case 0x1B: // NOTE: Normal alt handling
                    p->state = S_GROUND;
                    return emit_key(ev, SKEY_ESCAPE, MOD_ALT);
                default: // ESC + printable = Alt + key
                    p->state = S_GROUND;
                    if(b >= 0x20 && b < 0x7F){
                        return emit_char(ev, b, MOD_ALT);
                    }else if(b == 0x1b) return emit_key(ev, SKEY_ESCAPE, 0);
                    return emit_char(ev, INVALID_CHAR, MOD_ALT);
            }

        case S_CSI: // Identified CSI escape sequence processing
            if(b >= '0' && b <= '9'){
                p->param = p->param * 10 + (u32)(b - '0');
                p->param_started = true;
                return false;
            }

            if(b == ';'){
                csi_push_param(p);
                return false;
            }

            if(b == '?' || b == '>' || b == '<' || b == '='){
                if(!p->param_started) p->csi_private = b;
                return false;
            }

            if(b >= 0x20 && b <= 0x2F){
                return false; /* intermediate byte */
            }

            if(b >= 0x40 && b <= 0x7E){
                if(p->param_started || p->param_count){
                    csi_push_param(p);
                }
                p->state = S_GROUND;
                return csi_dispatch(p, b, ev);
            }

            p->state = S_GROUND;
            return false;

        case S_SS3:
            p->state = S_GROUND;
            return ss3_dispatch(b, ev);

        case S_OSC:
            if(b == 0x07){          /* BEL */
                p->state = S_GROUND;
            }else if(b == 0x1B){
                p->state = S_OSC_ESC;
            }
            return false;

        case S_OSC_ESC:
            if(b == '\\')           p->state = S_GROUND;
            else if(b != 0x1B)      p->state = S_OSC;
            return false;

        case S_STRING:
            if(b == 0x1B) p->state = S_STRING_ESC;
            return false;

        case S_STRING_ESC:
            if(b == '\\')           p->state = S_GROUND;
            else if(b != 0x1B)      p->state = S_STRING;
            return false;
    }

    return false;
}

/* When a read timeout happens, this function discards whatever was previously in it, with
   the sole exception of the sole ESC button */
bool32 vt_Timeout(vt_parser *p, input_event *ev){
    memset(ev, 0, sizeof(*ev));

    if(p->state == S_ESC){
        p->state = S_GROUND;
        return emit_key(ev, SKEY_ESCAPE, 0);
    }

    if(p->state == S_CSI || p->state == S_SS3){
        p->state = S_GROUND;
        csi_reset(p);
    }

    return false;
}