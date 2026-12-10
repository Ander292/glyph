#if 0
typedef enum parser_result_type{
    RESULT_TYPE_COMMAND,
    RESULT_TYPE_CHAR
} parser_result_type;

typedef struct parser_result{
    parser_result_type type;
    union{
        command_key command;
        wchar32 character;
    };
} parser_result;

parser_result parser_ParseInput(read_result rr);

static command_key parser_ParseCommand(read_result rr){
    switch(rr.bytes[0]){
        case CTRL_KEY('c'): // Ctrl+c and ctrl+v is managed by the console host for now
        case CTRL_KEY('v'):
        //case CTRL_KEY('x'):
            break;
        
        case CTRL_KEY('q'): return KEY_CTRL_Q;
        case CTRL_KEY('e'): return KEY_CTRL_E;
        case CTRL_KEY('s'): return KEY_CTRL_S;
        case CTRL_KEY('o'): return KEY_CTRL_O;
        case CTRL_KEY('n'): return KEY_CTRL_N;
        case CTRL_KEY('t'): return KEY_CTRL_T;
        case CTRL_KEY('p'): return KEY_CTRL_P;

        case CTRL_KEY('g'): return KEY_CTRL_G;
        case CTRL_KEY('f'): return KEY_CTRL_F;
        case CTRL_KEY('u'): return KEY_CTRL_U;
        case CTRL_KEY('r'): return KEY_CTRL_R;

        case CTRL_KEY('l'): return KEY_CTRL_L;

        case CTRL_KEY('a'): return KEY_CTRL_A;
        case CTRL_KEY('b'): return KEY_CTRL_B;
        case CTRL_KEY('d'): return KEY_CTRL_D;
        case CTRL_KEY('k'): return KEY_CTRL_K;
        case CTRL_KEY('x'): return KEY_CTRL_X;
        case CTRL_KEY('y'): return KEY_CTRL_Y;
        case CTRL_KEY('z'): return KEY_CTRL_Z;

        case CTRL_KEY('\\'): return KEY_CTRL_BACKSLASH;
        case CTRL_KEY(']'): return KEY_CTRL_RIGHT_BRACKET;
        case CTRL_KEY('^'): return KEY_CTRL_CARET;
        case CTRL_KEY('_'): return KEY_CTRL_UNDERSCORE;

        case CTRL_KEY('w'): return KEY_CTRL_W;
        case '\b': // Backspace (or ctrl + h)
            return KEY_CTRL_H;
        case 127:  // Delete key in ascii but its backspace for some reason
            return KEY_BACKSPACE;

        case '\n': return KEY_NEWLINE;
        case '\r': return KEY_CARRIAGE;
        case '\t': return KEY_TAB;

        case '\x1b':{
            if(rr.size == 1) return KEY_ESCAPE;
            switch(rr.bytes[2]){
                case 'A':
                case 'a':
                    return KEY_UP_ARROW;

                case 'B':
                case 'b': 
                    return KEY_DOWN_ARROW;

                case 'C':
                case 'c':
                    return KEY_RIGHT_ARROW;

                case 'D':
                case 'd':
                    return KEY_LEFT_ARROW;

                case '5':
                    switch(rr.bytes[3]){
                        case '~': return KEY_PAGEUP;
                    }
                    break;
                case '6':
                    switch(rr.bytes[3]){
                        case '~': return KEY_PAGEDOWN;
                    }
                    break;
                case '2':
                    switch(rr.bytes[3]){
                        case '~': return KEY_INSERT;
                    }
                    break;
                case 'O':
                    switch(rr.bytes[3]){
                        case 'H': return KEY_HOME;
                        case 'F': return KEY_END;
                    }
                    break;
                case '7':
                case 'H':
                    return KEY_HOME;

                case '4':
                case '8':
                case 'F':
                    return KEY_END;

                case '3': 
                    switch(rr.bytes[3]){
                        case '~': return KEY_DELETE;
                        case ';': switch(rr.bytes[4]){
                            case '5': //ctrl
                                if(rr.bytes[5] == '~') return KEY_CTRL_DELETE;
                                break;
                            case '3': // alt
                                if(rr.bytes[5] == '~') return KEY_ALT_DELETE;
                                break;
                        }
                    }
                    break;
                
                /* Home key. Goes to X index 0 - the begining to the line */
                case '1':
                    if(rr.size == 6){
                        if(rr.bytes[3] == ';'){
                            switch(rr.bytes[4]){
                                case '5':{ // Ctrl modifier
                                    switch(rr.bytes[5]){
                                        case 'A': return KEY_CTRL_UP_ARROW;
                                        case 'B': return KEY_CTRL_DOWN_ARROW;
                                        case 'C': return KEY_CTRL_RIGHT_ARROW;
                                        case 'D': return KEY_CTRL_LEFT_ARROW;
                                    }
                                    break;
                                }
                                case '3':{ // Alt modifier
                                    switch(rr.bytes[5]){
                                        case 'A': return KEY_ALT_UP_ARROW;
                                        case 'B': return KEY_ALT_DOWN_ARROW;
                                        case 'C': return KEY_ALT_RIGHT_ARROW;
                                        case 'D': return KEY_ALT_LEFT_ARROW;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    break;
            }
            break;
        }
        default: break;
    }

    Breakpoint;
    return KEY_UNMAPPED;
}

parser_result parser_ParseInput(read_result rr){
    parser_result result = {0};

    switch(rr.type){
        case TYPE_ANSI:
            // Possible single byte command
            if(rr.bytes[0] < 32 || rr.bytes[0] > 126) {
                result.type = RESULT_TYPE_COMMAND;
                result.command = parser_ParseCommand(rr);
                break;
            }
            ATR_FALLTROUGHT;
        case TYPE_UTF32:
            // Definetly a character
            result.type = RESULT_TYPE_CHAR;
            result.character = *(u32*)rr.bytes;
            break;
        case TYPE_ESCAPE:
            // Definetly a command
            result.type = RESULT_TYPE_COMMAND;
            result.command = parser_ParseCommand(rr);
            break;
        case TYPE_EMPTY:
            break;
    }

    return result;
}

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
#endif
