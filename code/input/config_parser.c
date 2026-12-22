#include "parser.h"
#include "res/command_types.h"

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

i32 ParseConfigFile(const char *config){
    FILE *f = fopen(config, "r");
    if(f == NULL) return -1; //postEditorMessage("Error parsing config file %s", config);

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

        // +++ key : command
        // +-- Q : COMMAND_QUIT
        bool32 ctrl = (*(readBufferPtr++) == '+'),
        shift = (*(readBufferPtr++) == '+'), 
        alt = (*(readBufferPtr++) == '+');

        char *firstWord = strtok(readBufferPtr, ":");
        char *secondWord = strtok(NULL, "\n");
        bool32 foundCommand = false, foundKeybind = false;

        if(firstWord == NULL || secondWord == NULL) {
            lineCount++;
            continue;
        }
       
        firstWord = trim_whitespace(firstWord);
        secondWord = trim_whitespace(secondWord);
        for(u32 i = 0; i < TABLE_KEY_COUNT; i++){
            if(
                ((i >= SKEY_COUNT) && (
                    firstWord[0] && firstWord[1] == 0 &&
                    ((firstWord[0] & 0xdf) >= 'A') && ((firstWord[1] & 0xdf) <= 'Z')                    
                )) ||
                (firstWord[1] != 0 && i < SKEY_COUNT && !strcmp(firstWord, special_key_code_str[i]))
            ){
                foundKeybind = true;

                for(command_type currentCommand = 0; currentCommand < COMMAND_COUNT; currentCommand++){
                    if(!strcmp(secondWord, command_type_str[currentCommand])){
                        foundCommand = true;
                        input_event ev = {0};
                        if(firstWord[1] == 0){
                            ev.type = EV_CHAR;
                            ev.codepoint = firstWord[0] & 0xdf;
                        }else{
                            ev.type = EV_KEY;
                            ev.key = i;
                        }

                        ev.modifiers = ((ctrl ? MOD_CTRL : 0) | (shift ? MOD_SHIFT : 0) | (alt ? MOD_ALT : 0));

                        int_pair index = getKeybindIndex(ev);
                        loaded_keybind[index.Y][index.X] = currentCommand;

                        break;
                    }
                }
                break;
            }
        }
        if(!foundCommand || !foundKeybind){
            // Die("Fatal error parsing input dir (%u, %u): %s", 
            //     (foundCommand << 1) | foundKeybind, lineCount, readBufferPtr);
            return lineCount + 1;
        }
        lineCount++;
    }
    fclose(f);

    return 0;
}