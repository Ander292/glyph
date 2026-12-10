#include "parser.h"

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