#include "parser.h"

static input_chunk GlobalInputChunk;
static vt_parser GlobalParser;
static u32 GlobalCounter = 0;

bool32 IsCommand(input_event ev){
    if(ev.type == EV_CHAR && ev.modifiers == 0) return false;
    else return true;
}

input_event GetNextInputEvent(){
READ_AGAIN:
    if(GlobalInputChunk.size <= GlobalCounter){
        GlobalCounter = 0;
        read_input_chunk_error_type status = io_ReadInputChunk(&GlobalInputChunk, TIMEOUT_MS);
        if(status == READ_INPUT_ERROR_TIMEOUT){
            input_event ev;
            vt_Timeout(&GlobalParser, &ev);
            return ev;
        }
    
        else if(status < 0) Die("GetNextInputEvent fatal error %d", status);
    }

    bool32 done = false;
    input_event ev;
    while(!done){
        done = vt_Feed(&GlobalParser, GlobalInputChunk.bytes[GlobalCounter], &ev);
        if(GlobalCounter++ == GlobalInputChunk.size) goto READ_AGAIN;
    }

    return ev;
}

