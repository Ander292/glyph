#include "system/io.h"
#include "input/parser.h"
#include "res/command_types.h"
#include "main.h"
#include "res/res.h"


#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>

global_editor_state E = {0};
static string_a GlobalWriteBuffer = {0};
console_info GlobalConsoleInfo = {0};

char configPath[512] = {0};

static string_a *editorPromtHeader(char *promt);
static inline bool32 deleteLocalEditorState(u8 ind);
static bool32 createLocalEditorState(u8 ind);
static inline bool32 switchEditorState(u8 ind);

static void executeCommand(command_type ct);
static inline void messageCreate(editor_message *dest, time_t duration, const char *text, ...);

static void editorRefreshScreen();

static inline void syntaxHighlightGlobal(string_list *list){
    ListForeachString(list, SyntaxHighlightStringU32);
    ListForeachString(list, SyntaxHighlightStringKeywordU32);
}

static inline void syntaxHighlight(string_list *list){
    const i32 offset = GlobalConsoleInfo.Cols * 3;
    const u32 offsetFromStart = MAX_VAL(0, EC.Cursor.X - offset);
    const u32 length = offset*2;

    ListForeachStringEx(list, MAX_VAL(EC.Cursor.Y - ROW_OVERHIGHLIGHT_COUNT, 0), 
    GlobalConsoleInfo.Rows + ROW_OVERHIGHLIGHT_COUNT,
    offsetFromStart, length,
    SyntaxHighlightStringU32);

    ListForeachStringEx(list, EC.Offset.Y, GlobalConsoleInfo.Rows,
    offsetFromStart, length,
    SyntaxHighlightStringKeywordU32);
}

static inline void resetSyntaxHighlight(string_list *list){
    ListForeachStringEx(list,
    MAX_VAL(EC.Cursor.Y - ROW_OVERHIGHLIGHT_COUNT, 0),
    GlobalConsoleInfo.Rows + ROW_OVERHIGHLIGHT_COUNT,
    0, 0, ResetHighlightU32);
}

static inline void insertCharAtPosList(string_list *List, wchar32 ci, int Row, int Col){
    assert(List->type == LIST_TYPE_UTF32);
    string_u32 *RowString = (string_u32*)GetStringAtIndex(List, Row);
    InsertCharAtPosU32(RowString, ci, Col, !TEST_FLAG_GLOBAL(GLOBAL_FLAG_INSERT));
}

static inline void deleteCharFromPosList(string_list *List, int Row, int Col){
    assert(List->type == LIST_TYPE_UTF32);
    string_u32 *RowString = (string_u32*)GetStringAtIndex(List, Row);
    DeleteCharFromPosU32(RowString, Col);
}

/* Cursor */

static inline void messageCreate(editor_message *dest, time_t duration, const char *text, ...){
    va_list args;
    va_start(args, text);
    vsnprintf(dest->Data, sizeof(dest->Data), text, args);
    va_end(args);
    //strcpy(dest->Data, text);
    dest->PostTime = GlobalConsoleInfo.CurrentTime;
    dest->Duration = duration;
}

static inline void setCursorPossition(u32 x, u32 y){
    char c[16];
    x++; y++;

    u32 maxRows = GlobalConsoleInfo.Rows;
    u32 maxCols = GlobalConsoleInfo.Cols;

    x += E.TextOffsetLeft;
    y += E.TextOffsetTop;
    
    if(x > maxCols) x = maxCols;
    if(y > maxRows) y = maxRows;

    snprintf(c, sizeof(c), ESC_SEQ "%d;%dH", (y), (x));
    PrintA(c);
}

static void fixCursorPossition(){
    /* Fixing the internal cursor possition and the offsets */
    string *str = GetStringAtIndex(&EC.List, EC.Cursor.Y);
    int currentWidth = 0;
    if(str == NULL) {
        str = GetStringAtIndex(&EC.List, EC.Cursor.Y - 1);
    }
    if(str != NULL) currentWidth = str->len;
    //int destWidth = MIN_VAL(GlobalConsoleInfo.Cols, currentWidth);

    if(EC.Cursor.X < 0){
        EC.Cursor.X = 0;
    }else if(EC.Cursor.X > currentWidth){
        EC.Cursor.X = currentWidth;
    }

    // Vertical offset
    if((EC.Cursor.Y - EC.Offset.Y > GlobalConsoleInfo.Rows - 1 - GLOBAL_STRUCT_NAME.TextOffsetTop) && EC.Cursor.Y < EC.List.size){
        EC.Offset.Y = MAX_VAL(0, (EC.Cursor.Y) - (GlobalConsoleInfo.Rows - GLOBAL_STRUCT_NAME.TextOffsetTop) + 1);
    }else if((EC.Cursor.Y - EC.Offset.Y < 0)){
        EC.Offset.Y = MAX_VAL(0, EC.Offset.Y - (EC.Offset.Y - EC.Cursor.Y));
    }

    // Horizontal offset
    if(EC.Cursor.X - EC.Offset.X > GlobalConsoleInfo.Cols - 1 - GLOBAL_STRUCT_NAME.TextOffsetLeft){
        EC.Offset.X = MAX_VAL(0, EC.Cursor.X - (GlobalConsoleInfo.Cols - GLOBAL_STRUCT_NAME.TextOffsetLeft) + 1);
    }else if((EC.Cursor.X - EC.Offset.X < 0)){
        EC.Offset.X = MAX_VAL(0, EC.Offset.X - (EC.Offset.X - EC.Cursor.X));
    }

    // Verticall offset clamping
    if(EC.Offset.Y < 0) EC.Offset.Y = 0;
    if(EC.Offset.Y > EC.List.size - 1) EC.Offset.Y = EC.List.size - 1;

    if(EC.Cursor.Y < 0){
        EC.Cursor.Y = 0;
    }else if(EC.Cursor.Y > EC.List.size - 1){
        EC.Cursor.Y = EC.List.size - 1;
    }

    if(!(GLOBAL_STRUCT_NAME.maxCursor.X < 0) && (EC.Cursor.X > GLOBAL_STRUCT_NAME.maxCursor.X)) EC.Cursor.X = GLOBAL_STRUCT_NAME.maxCursor.X;
    if(!(GLOBAL_STRUCT_NAME.maxCursor.Y < 0) && (EC.Cursor.Y > GLOBAL_STRUCT_NAME.maxCursor.Y)) EC.Cursor.Y = GLOBAL_STRUCT_NAME.maxCursor.Y;
}


/* Saving */

static int editorSave(char *path, string_list *src){
#define ROWS_TO_SAVE (src)

    if(*EC.File == 0){
        string_a *str = editorPromtHeader("Save location");
        if(str != NULL){
            strncpy(EC.File, str->data, sizeof(EC.File)-1);
            EC.File[sizeof(EC.File)-1] = 0;
            StringFreeHeap(str);
        }else{
            return -1;
        }
    }

    //string_a Final = StringCreateA(1024); // TODO: Is this possible
    ClearBuffer(&GlobalWriteBuffer);

    i32 sizeCount = 0;
    u32 totalPercents = (GlobalConsoleInfo.Cols / 4);
    i32 rowsPerPercent = ROWS_TO_SAVE->size / MAX_VAL(totalPercents, 1);

    if(rowsPerPercent > 1){
        setCursorPossition(0, 0);
        PrintA(ESC_CLEAR_LINE "Saving file: ");
        PrintA(ESC_HIDE_CURSOR);
    }

    const u32 formatNumber = GET_LOCAL_FORMAT_NUMBER();
    char tempWriteBuffer[32];

    if(TEST_FLAG_LOCAL(FLAG_HAS_BOM)){
        StringAppendEndA(&GlobalWriteBuffer, (const char *)file_boms[formatNumber], file_bom_lens[formatNumber]);
        sizeCount += file_bom_lens[formatNumber];
    }

    for(i32 i = 0; i < ROWS_TO_SAVE->size; i++){
        if(rowsPerPercent > 1 && i % rowsPerPercent == 0){
            PrintA(ESC_BACKGROUND_COLOR_GREEN_BRIGHT);
            PrintA(" ");
            PrintA(ESC_RESET_BACKGROUND_ATTRIBUTES);
        }

        string_u32 *row = (string_u32*)GetStringAtIndex(ROWS_TO_SAVE, i);
        // sizeCount += row->byteLen;
        // stringAppendEnd(&Final, row->data, row->byteLen);

        
        for(u32 j = 0; j < row->len; j++){
            wchar32 c = GetCharAtPosU32(row, j);
            u32 byteLen = 0;
            
            switch(formatNumber){
                case FORMAT_UTF8:
                    byteLen = wchar32ToMultibyte(c, tempWriteBuffer);
                    break;
                case FORMAT_UTF32BE:
                    c = wchar32Flip(c);
                    ATR_FALLTROUGHT;
                case FORMAT_UTF32LE:
                    *((wchar32*)tempWriteBuffer) = c;
                    byteLen = 4;
                    break;
                case FORMAT_UTF16LE:{
                    wchar16 u16High;
                    wchar16 u16Low = wchar32ToWchar16(c, &u16High);

                    byteLen = 2;
                    *((wchar16*)tempWriteBuffer) = u16Low;

                    if(u16High != 0){
                        byteLen = 4;
                        *(((wchar16*)tempWriteBuffer) + 1) = u16High;
                    }
                }break;
                case FORMAT_UTF16BE:{
                    wchar16 u16High;
                    wchar16 u16Low = wchar32ToWchar16(c, &u16High);

                    byteLen = 2;
                    *((wchar16*)tempWriteBuffer) = wchar16Flip(u16Low);

                    if(u16High != 0){
                        byteLen = 4;
                        *(((wchar16*)tempWriteBuffer) + 1) = wchar16Flip(u16High);
                    }
                }break;
            }

            StringAppendEndA(&GlobalWriteBuffer, tempWriteBuffer, byteLen);
            sizeCount += byteLen;
        }
        

        if(i < ROWS_TO_SAVE->size - 1){
            if(TEST_FLAG_LOCAL(FLAG_NEWLINE_ENTER)){
                StringAppendEndA(&GlobalWriteBuffer, newlines[1][formatNumber], newline_lens[1][formatNumber]);
                sizeCount += newline_lens[1][formatNumber];
            }else{
                StringAppendEndA(&GlobalWriteBuffer, newlines[0][formatNumber], newline_lens[0][formatNumber]);
                sizeCount += newline_lens[0][formatNumber];
            }
        }
    }
    

    PrintA(ESC_SHOW_CURSOR);
    int64 Result = io_WriteWholeFile(path, GlobalWriteBuffer.data, GlobalWriteBuffer.len);
    
    if(Result != sizeCount){
        postEditorMessage(messageDurationDefault, "Error saving file. E: %u, W: %lld", sizeCount, Result);
    }else{
        postEditorMessage(messageDurationDefault, "File properly saved (Wrote %u bytes)", Result);
        CLEAR_FLAG_LOCAL(FLAG_DIRTY);
    }

    ClearBuffer(&GlobalWriteBuffer);

    return Result != sizeCount;
#undef ROWS_TO_SAVE
}

static void stringIntoInput(string_u32 *inputString){
    //string_u32 *inputString = BufferCreateFromStringU32(str, len);

    PrintA(ESC_HIDE_CURSOR);

    i32 wasRdonly = TEST_FLAG_LOCAL(FLAG_RDONLY);
    CLEAR_FLAG_LOCAL(FLAG_RDONLY);

    u32 totalPercents = (GlobalConsoleInfo.Cols / 4);
    u32 lenPerPercent = inputString->len / MAX_VAL(totalPercents, 1);
    //u32 percent = 0;

    list_node *currentNode = EC.List.head;
    i32 currentRow = 0;

    for(u32 i = 0; i < inputString->len; i++){
        if(lenPerPercent > 1 && i % lenPerPercent == 0){
            PrintA(ESC_BACKGROUND_COLOR_GREEN_BRIGHT);
            PrintA(" ");
            PrintA(ESC_RESET_BACKGROUND_ATTRIBUTES);
        }
        wchar32 c = GetCharAtPosU32(inputString, i);
        input_event ev;

        // TODO: Loads after the first one dont input newlines properly
        if(c == '\n' && TEST_FLAG_LOCAL(FLAG_NEWLINE_ENTER)) ev = EVENT_FROM_SKEY(SKEY_ENTER);
        else if(c == '\n') continue;
        else if(c == '\r') ev = EVENT_FROM_SKEY(SKEY_ENTER);
        else if(c == '\t') ev = EVENT_FROM_SKEY(SKEY_TAB);
        else if(c < 0x20) ev = EVENT_FROM_CTRL_CHAR(c);
        else ev = EVENT_FROM_CHAR(c);

        switch(ev.type){
            case EV_CHAR:
                while(EC.Cursor.Y > currentRow){
                    currentRow++;
                    currentNode = currentNode->next;
                }
                while(EC.Cursor.Y < currentRow){
                    currentRow--;
                    currentNode = currentNode->prev;
                }
                InsertCharAtPosU32((string_u32*)currentNode->str, ev.codepoint, EC.Cursor.X, 0);
                //insertCharAtPosList(&EC.List, pr.character, EC.Cursor.Y, EC.Cursor.X);
                EC.Cursor.X++;
                break;
            case EV_KEY:
                executeCommand(translateKey(ev));
                break;
            default: Die("Should happen");
        }
    }

    PrintA(ESC_SHOW_CURSOR);
    if(wasRdonly) SET_FLAG_LOCAL(FLAG_RDONLY);
}

static int editorLoadFile(u8 index){
    editor_state *destState = E.states + index;
    char *path = destState->File;
    //string_list *dest = &destState->List;
    
    //clearEditorMessage();
    destState->Cursor = (int_pair){0,0};
    setCursorPossition(0, 0);
    PrintA(ESC_CLEAR_SCREEN);
    io_PrintOutputFormated("Loading file " ESC_TEXT_COLOR_GREEN_BRIGHT ESC_TEXT_BOLD "%s" ESC_RESET_TEXT_ATTRIBUTES "...\n", EC.File);
    //editorRefreshScreen();

    int64 fileSize = io_GetFileSize(path);
    if(fileSize < 0) {
        postEditorMessage(2*messageDurationDefault, "FileSize error: %s : %s", path, io_GetInputOutputErrorString());
        return 1;
    }
    io_PrintOutputFormated("Size: %lld\nReading", fileSize);

    char *tempBuffer = malloc(fileSize + 1);
    if(tempBuffer == NULL) Die("malloc fault (%zu)", fileSize);
    tempBuffer[fileSize] = 0;

    int64 Feedback = io_ReadWholeFile(path, tempBuffer, fileSize);
    if(Feedback < 0){
        postEditorMessage(2*messageDurationDefault, "io_ReadWholeFile error: %s : %s", path, io_GetInputOutputErrorString());
        free(tempBuffer);
        return 1;
    }

    io_PrintOutputFormated("\rTranslating: ");

    if(Feedback != fileSize)
        postEditorMessage(messageDurationDefault, "Possible load error (Exp: %u | Rec: %lld)", fileSize, Feedback);

    FreeList(&destState->List);
    destState->List = CreateListWithRows(1, LIST_TYPE_UTF32);

    char *readPtr = tempBuffer;
    if(!TEST_FLAG_LOCAL(FLAG_FORCE)){
        // TODO: 
        
        for(u32 i = 0; i < FORMAT_COUNT; i++){
            bool32 broke = false;
            for(u32 j = 0; j < file_bom_lens[i]; j++){
                if(file_boms[i][j] != (byte)tempBuffer[j]) {
                    broke = true;
                    break;
                }
            }
            if(!broke){
                SET_LOCAL_FORMAT_NUMBER(i);
                SET_FLAG_LOCAL(FLAG_HAS_BOM);
                readPtr += file_bom_lens[i];
                Feedback -= file_bom_lens[i];
                break;
            }
        }

        if(!TEST_FLAG_LOCAL(FLAG_HAS_BOM)){
            bool32 broke = false;
            for(u32 i = 0; i < Feedback; i++){
                if(readPtr[i] == 0){
                    if(readPtr[i+1] == 0){
                        SET_LOCAL_FORMAT_NUMBER(FORMAT_UTF32LE);
                        if(broke == true) break;
                        broke = true;
                    }else{
                        SET_LOCAL_FORMAT_NUMBER(FORMAT_UTF16LE);
                        if(broke == true) break;
                        broke = true;
                    }
                }
            }
            if(!broke) SET_LOCAL_FORMAT_NUMBER(FORMAT_UTF8);
        }

        for(int64 i = 0; i < Feedback; i++){
            if(readPtr[i] == '\n') {
                SET_FLAG_LOCAL(FLAG_NEWLINE_ENTER);
                break;
            }
            else if(readPtr[i] == '\r'){
                CLEAR_FLAG_LOCAL(FLAG_NEWLINE_ENTER);
                break;
            }
        }
    }

    if(TEST_FLAG_LOCAL(FLAG_NEWLINE_ENTER)){
        assingKey(EVENT_FROM_SKEY(SKEY_ENTER), COMMAND_NEWLINE);
    }

    string_u32 *inputString;
    switch(GET_LOCAL_FORMAT_NUMBER()){
        case FORMAT_UTF8:{
            inputString = BufferCreateFromStringU32(readPtr, Feedback);
            break;
        }
        case FORMAT_UTF16BE:
            for(u32 i = 0; i < Feedback/2; i++){
                ((wchar16*)readPtr)[i] = wchar16Flip(((wchar16*)readPtr)[i]);
            }
            ATR_FALLTROUGHT;
        case FORMAT_UTF16LE:
            inputString = BufferU32CreateFromWchar16((wchar16*)readPtr, Feedback/2);
            break;
        case FORMAT_UTF32BE: // TODO: Doesnt work yet
            for(u32 i = 0; i < Feedback/4; i++){
                ((wchar32*)readPtr)[i] = wchar32Flip(((wchar32*)readPtr)[i]);
            }
            ATR_FALLTROUGHT;
        case FORMAT_UTF32LE:
            inputString = BufferU32CreateFromWchar32((wchar32*)readPtr, Feedback/4);
            break;
        case FORMAT_BIN:{
            // TODO: Maybe this too one day (will require a separate memory representation)
            break;
        }
    }

    stringIntoInput(inputString);
    assingKey(EVENT_FROM_SKEY(SKEY_ENTER), COMMAND_NEUTRAL);
    

    StringFreeHeap(inputString);
    free(tempBuffer);
    EC.Cursor.X = 0;
    EC.Cursor.Y = 0;
    fixCursorPossition();
    CLEAR_FLAG_LOCAL(FLAG_DIRTY);
    
    return 0;
}


/* Rendering */

static void drawRows(string_a *buffer){
    debug_check(EC.List.type != LIST_TYPE_UTF32){
        Breakpoint
        Die("Invalid list type caught in drawRows()");
    }

    char rowNum[6];
    i32 maxRows = GlobalConsoleInfo.Rows;
    if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWHEADER)) maxRows -= 1;

    i32 maxCols = GlobalConsoleInfo.Cols - 1;
    if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWNUMBERS)) maxCols -= 3;

    /* Calculating verticall offset */
    i32 horizontalOffset = EC.Offset.X;
    i32 verticallOffset = EC.Offset.Y;

    i32 targetRows = MIN_VAL(EC.List.size - verticallOffset, maxRows);
    for(i32 i = 0; i < maxRows; i++){
        WriteToBufferA(buffer, ESC_CLEAR_LINE);
        if(i < targetRows){
            if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWNUMBERS)){
                snprintf(rowNum, sizeof(rowNum), "%3d|", (i + verticallOffset + 1) % 1000);
                WriteToBufferA(buffer, rowNum);
            }else{
                WriteToBufferA(buffer, "~");
            }

            string *row = GetStringAtIndex(&EC.List, i + verticallOffset);
            if(row == NULL) Die("Row was null, im out");

            i32 rowRemainingCharCount = (row->len - horizontalOffset);
            i32 targetCols = MIN_VAL(maxCols, rowRemainingCharCount);

            if(rowRemainingCharCount <= 0 && row->len != 0){
                WriteToBufferA(buffer, "<--");
            }else{
                byte prevTokenId = TOKEN_NEUTRAL;

                for(i32 j = 0; j < targetCols; j++){
                    wchar32 c = GetCharAtPosU32((string_u32*)row, horizontalOffset + j);
                    byte currentTokenId = GetTokenAtPosU32(row, horizontalOffset + j);

                    char utf8[4];
                    u32 byteCount = wchar32ToMultibyte(c, utf8);

                    if(prevTokenId != currentTokenId){
                        prevTokenId = currentTokenId;
                        const char *escSeqInsert = token_escape[currentTokenId];
                        const i32 escSeqLen = strlen(escSeqInsert);
                        StringAppendEndA(buffer, escSeqInsert, escSeqLen);
                    }
                    StringAppendEndA(buffer, utf8, byteCount);
                }
                WriteToBufferA(buffer, ESC_RESET_TEXT_ATTRIBUTES);
            }
        }

        if(i < maxRows - 1)
            WriteToBufferA(buffer, "\r\n");
    }
}

static void formatHeader(string_a *buffer){
    // TODO: Show only part of the header in case the width is too small?

    i32 offsetLeft = 2;
    i32 width = GlobalConsoleInfo.Cols - offsetLeft;
    if(width < 10) width = 10;
    char dest[2*width];
    char fileNameStr[1024];

    snprintf(fileNameStr, 1024, "%s %3s", (*EC.File == 0) ? ("New") : EC.File, (TEST_FLAG_LOCAL(FLAG_READONLY) ? ("(r)") : (TEST_FLAG_LOCAL(FLAG_DIRTY) ? "(m)" : "")));
    
    WriteToBufferA(buffer, ESC_CLEAR_LINE);
    for(i32 i = 0; i < offsetLeft; i++) WriteToBufferA(buffer, " ");
    
    i32 feedback = snprintf(dest, width*2, "|| F(%u): %s | LC: %4d | L: %4d | C: %4d | Mode: %s %2s %s ||    |: %s :|",
        GET_EDITOR_ID(), fileNameStr, EC.List.size, EC.Cursor.Y + 1, EC.Cursor.X, GET_FORMAT_STRING(GET_LOCAL_FORMAT_NUMBER()), bom_existance_string[TEST_FLAG_LOCAL(FLAG_HAS_BOM) != 0],end_line_name[TEST_FLAG_LOCAL(FLAG_NEWLINE_ENTER) != 0], (*E.Message.Data == 0 ? "---" : E.Message.Data));
    
    if(feedback > width && *E.Message.Data != 0){
        feedback = snprintf(dest, 2*width, "|: %s :|", (*E.Message.Data == 0 ? "---" : E.Message.Data));
    }

    WriteToBufferA(buffer, ESC_INVERTED_TEXT_COLOR ESC_TEXT_BOLD);
    WriteToBufferA(buffer, "    ");
    
    WriteToBufferA(buffer, dest);

    for(i32 i = 0; i < (width - feedback) - 4; i++) WriteToBufferA(buffer, " ");

    WriteToBufferA(buffer, ESC_RESET_TEXT_ATTRIBUTES);
    WriteToBufferA(buffer, "\r\n");
}

static void editorRefreshScreen(){
    /* Reseting cursor */
    PrintA(ESC_HIDE_CURSOR);
    PrintA(ESC_RESET_CURSOR_POSSITION);

    ClearBuffer(&GlobalWriteBuffer);
    /* Formating output */
    if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWHEADER)) formatHeader(&GlobalWriteBuffer);
    drawRows(&GlobalWriteBuffer);
    
    
    /* Printing the output buffer */
    PrintBufferA(GlobalWriteBuffer);
    ClearBuffer(&GlobalWriteBuffer);

    setCursorPossition(EC.Cursor.X - EC.Offset.X,
        EC.Cursor.Y - EC.Offset.Y);
    PrintA(ESC_SHOW_CURSOR);
}

static bool32 createLocalEditorState(u8 ind){
    if(ind >= EDITOR_STATE_COUNT) return false;
    editor_state *const focusedState = E.states + ind;
    
    if(TEST_FLAG(focusedState->Flags, FLAG_INITIALIZED)) return false;
    
    E.stateCount++;

    focusedState->File[0] = 0;
    focusedState->Flags = DEFAULT_LOCAL_FLAGS;
    focusedState->Cursor = (int_pair){0, 0};
    focusedState->Offset = (int_pair){0, 0};
    //focusedState->oldCursor = (int_pair){-1, -1};
    focusedState->List = CreateListWithRows(1, LIST_TYPE_UTF32);
    return true;
}

// IMPORTANT: Fix this, reset especially
static inline bool32 deleteLocalEditorState(u8 ind){
    if(ind >= EDITOR_STATE_COUNT) return false;
    editor_state *const focusedState = E.states + ind;
    
    if(!TEST_FLAG(focusedState->Flags, FLAG_INITIALIZED)) return false;

    FreeList(&focusedState->List);
    CLEAR_FLAG(focusedState->Flags, FLAG_INITIALIZED);

    E.stateCount--;
    return true;
}

static inline bool32 switchEditorState(u8 ind){
    if(ind >= EDITOR_STATE_COUNT) return false;
    editor_state *focused = E.states + ind;

    if(!TEST_FLAG(focused->Flags, FLAG_INITIALIZED)){
        createLocalEditorState(ind);
    }

    SET_EDITOR_ID(ind);

    return true;
}

static inline bool32 switchEditorStateRestricted(u8 ind){
    if(ind > EDITOR_STATE_COUNT - 1) return false;
    return switchEditorState(ind);
}

static inline void updateStatus(){
    /* Message expiring */
    if(E.Message.Duration != 0){
        if(GlobalConsoleInfo.CurrentTime - E.Message.PostTime > E.Message.Duration){
            *E.Message.Data = 0;
            E.Message.Duration = 0;
            E.Message.PostTime = 0;
            SET_FLAG_LOCAL(FLAG_RENDER);
        }
    }

    /* Offsets from top and left side */
    if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWNUMBERS)){
        E.TextOffsetLeft = 4;
    }else{
        E.TextOffsetLeft = 1;
    }
    if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SHOWHEADER)){
        E.TextOffsetTop = 1;
    }else{
        E.TextOffsetTop = 0;
    }
}
static string_a *editorPromtHeader(char *promt){
    char *format = "%s : %s";
    string_a *strBuffer = StringCreateHeapA(64);
    NullTerminateStringA(strBuffer);

    while(1){
        NullTerminateStringA(strBuffer);
        postEditorMessage(messageDurationInfinite, format, promt, strBuffer->data);
        editorRefreshScreen();

        input_event ev = GetNextInputEvent();
        if(IsCommand(ev)){
            switch(ev.key & 0xdf){
                case 'Q': 
                    if(!(ev.modifiers & MOD_CTRL)) break;
                    ATR_FALLTROUGHT;
                case SKEY_ESCAPE:
                    clearEditorMessage();
                    StringFreeHeap(strBuffer);
                    return NULL;
                case SKEY_BACKSPACE:
                    if(strBuffer->len)
                        DeleteCharFromPosA(strBuffer, strBuffer->len - 1);
                    break;
                case SKEY_ENTER:
                    clearEditorMessage();
                    NullTerminateStringA(strBuffer);
                    return strBuffer;
            }
        }else{
            char utf8[4];
            u32 charCount = wchar32ToMultibyte(ev.codepoint, utf8);
            StringAppendEndA(strBuffer, utf8, charCount);
        }
    }

    clearEditorMessage();
    return NULL; // NOTE: There was a problem here
}
#include "command.c"

static void loadAndParseConfigFile(){    
    char homePath[256];
    if(!io_GetHomeDir(homePath, sizeof(homePath))) Die("Cannot get homePath");
    
    i32 configPathLen = snprintf(configPath, sizeof(configPath)-1, "%s/.glyph/", homePath);
    configPath[sizeof(configPath)-1] = 0;

    io_DirCreate(configPath);
    strncat(configPath, "input_config.ini", sizeof(configPath) - configPathLen);

    if(!io_FileExists(configPath)){
        FILE *f = fopen(configPath, "wt");
        if(f == NULL)
            Die("Fatal error creating config file %s", configPath);
        fputs(defaultConfig, f);
        fclose(f);
    }
    
    i32 code;
    if((code = ParseConfigFile(configPath))){
        memset(loaded_keybind, COMMAND_NEUTRAL, sizeof(loaded_keybind));
        postEditorMessage(messageDurationDefault, "Error loading config file, error on line %d", code);
    }
}

int main(int argc, char *argv[]){
    term_PrepareConsole();

    GlobalWriteBuffer = StringCreateA(4096);
    CLEAR_FLAG_GLOBAL(0xffffffff);
    SET_FLAG_GLOBAL(DEFAULT_GLOBAL_FLAGS);
    E.maxCursor.X = DEFAULT_CURSOR_MAXIMUM_X;
    E.maxCursor.Y = DEFAULT_CURSOR_MAXIMUM_Y;

    GlobalConsoleInfo = term_GetConsoleSystemInfo();

    postEditorMessage(messageDurationDefault, "Ctrl+e to open help");

    createLocalEditorState(0);

    setCursorPossition(0, 0);
    loadAndParseConfigFile();
    resetKeybinds();

    if(argc > 1){
        strncpy(EC.File, argv[1], sizeof(EC.File));
        if(io_FileExists(EC.File)) editorLoadFile(0);
    }else{
        EC.File[0] = 0;
    }

    setCursorPossition(0, 0);
    SET_FLAG_LOCAL(FLAG_RENDER);

    while(TEST_FLAG_GLOBAL(GLOBAL_FLAG_RUNNING)){
        console_info conInfo = term_GetConsoleSystemInfo();
        if(conInfo.Rows != GlobalConsoleInfo.Rows || conInfo.Cols != GlobalConsoleInfo.Cols){
            SET_FLAG_LOCAL(FLAG_RENDER);
        }
        GlobalConsoleInfo = conInfo;

        updateStatus();

        if(TEST_FLAG_LOCAL(FLAG_RENDER)){
            if(TEST_FLAG_GLOBAL(GLOBAL_FLAG_SYNTAX)){
                syntaxHighlight(&EC.List);
            }else{
                resetSyntaxHighlight(&EC.List);
            }

            editorRefreshScreen();
            CLEAR_FLAG_LOCAL(FLAG_RENDER);
        }

        input_event ev = GetNextInputEvent();
        if(ev.type != EV_NONE){
            if(IsCommand(ev)){
                executeCommand(translateKey(ev));
            }else if(!TEST_FLAG_LOCAL(FLAG_READONLY)){
                SET_FLAG_LOCAL(FLAG_DIRTY);
                insertCharAtPosList(&EC.List, ev.codepoint, EC.Cursor.Y, EC.Cursor.X);
                EC.Cursor.X++;
            }

            SET_FLAG_LOCAL(FLAG_RENDER);
            fixCursorPossition();
        }
    }

    return 0;
}