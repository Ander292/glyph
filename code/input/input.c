#include "parser.h"

static input_chunk GlobalInputChunk;
static vt_parser GlobalParser;
static u32 GlobalCounter = 0;

input_event GetNextInputEvent(){
READ_AGAIN:
    if(GlobalInputChunk.size == GlobalCounter){
        read_input_chunk_error_type status = io_ReadInputChunk(&GlobalInputChunk, TIMEOUT_MS);
        if(status == READ_INPUT_ERROR_TIMEOUT){
            input_event ev;
            if(vt_timeout(&GlobalParser, &ev)) return ev;
        }
    
        if(status < 0) Die("GetNextInputEvent fatal error %d", status);
    }

    bool32 done = false;
    input_event ev;
    while(!done){
        done = vt_feed(&GlobalParser, GlobalInputChunk.bytes[GlobalCounter++], &ev);
        if(GlobalCounter == GlobalInputChunk.size) goto READ_AGAIN;
    }
}

command_key 