#include "input_parser.h"
#include "main.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

static char *trim_whitespace(char *str){
    char *end;

    while(isspace((u8)*str)) str++;

    if(*str == 0) return str;

    end = str + strlen(str) - 1;
    while(end > str && isspace((u8)*end)) end--;
    end[1] = '\0';

    return str;
}

void parseConfigFile(const char *config){
    FILE *f = fopen(config, "r");
    if(f == NULL) Die("Error parsing config file %s", config);

    char readBuffer[256];

    u32 lineCount = 0;
    while(fgets(readBuffer, sizeof(readBuffer), f)){
        char *readBufferPtr = readBuffer;
        if((u8)readBuffer[0] == 0xEF && (u8)readBuffer[1] == 0xBB && (u8)readBuffer[2] == 0xBF) 
            readBufferPtr += 3; 

        if(readBufferPtr[0] == '#') {
            lineCount++;
            continue;
        }

        // key : command
        char *firstWord = strtok(readBufferPtr, ":");
        char *secondWord = strtok(NULL, "\n");
        bool32 foundCommand = false, foundKeybind = false;

        if(firstWord == NULL || secondWord == NULL) {
            lineCount++;
            continue;
        }
       
        firstWord = trim_whitespace(firstWord);
        secondWord = trim_whitespace(secondWord);
        for(size_t i = 0; i < KEYBIND_COUNT; i++){
            if(!strcmp(firstWord, command_key_str[i])){
                foundKeybind = true;

                for(size_t j = 0; j < COMMAND_COUNT; j++){
                    if(!strcmp(secondWord, command_type_str[j])){
                        foundCommand = true;
                        loaded_keybind[i] = j;
                        break;
                    }
                }
                break;
            }
        }
        if(!foundCommand || !foundKeybind){
            Die("Fatal error parsing input dir (%u, %u): %s", 
                (foundCommand << 1) | foundKeybind, lineCount, readBufferPtr);
        }
        lineCount++;
    }
    fclose(f);
}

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