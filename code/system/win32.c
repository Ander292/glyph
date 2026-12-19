#ifndef WIN32_C
#define WIN32_C


#define WIN32_LEAN_AND_MEAN
#define NOGDI

#include <stdio.h>
#include <io.h>
#include <windows.h>
#include <locale.h>

#include "res/escape.h"
#include "types.h"
#include "io.h"

DWORD OldConsoleModeIn;
DWORD OldConsoleModeOut;
HANDLE hStdin;
HANDLE hStdout;
HANDLE hStderr;

static inline char readByte();

/* Terminal */
static void term_disableRawMode(){
    DWORD ConsoleMode = OldConsoleModeIn;
    SetConsoleMode(hStdin, ConsoleMode);
    ConsoleMode = OldConsoleModeOut;
    SetConsoleMode(hStdout, ConsoleMode);

    PrintA(ESC_MOVE_TO_MAIN_BUFFER);
    PrintA(ESC_ENABLE_CURSOR_BLINKING);
    PrintA(ESC_RESET_CURSOR_ATTRIBUTES);
}

static void term_enableRawMode(){
    DWORD ConsoleMode;

    /* Stdin */
    GetConsoleMode(hStdin, &ConsoleMode);
    OldConsoleModeIn = ConsoleMode;

    ConsoleMode = (ConsoleMode & ~(ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT | 
        ENABLE_LINE_INPUT | ENABLE_MOUSE_INPUT | 
        ENABLE_WINDOW_INPUT)) | (ENABLE_VIRTUAL_TERMINAL_INPUT);
    SetConsoleMode(hStdin, ConsoleMode);

    /* Stdout */
    GetConsoleMode(hStdout, &ConsoleMode);
    OldConsoleModeOut = ConsoleMode;

    ConsoleMode = (ConsoleMode & ~(ENABLE_WRAP_AT_EOL_OUTPUT)) | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hStdout, ConsoleMode);
    PrintA(ESC_DISABLE_CURSOR_BLINKING);
    PrintA(ESC_FORCE_STATIC_CURSOR);
}

console_info term_GetConsoleSystemInfo(){
    console_info Result;
    CONSOLE_SCREEN_BUFFER_INFO si;
    if(!GetConsoleScreenBufferInfo(hStdout, &si)){
        Die("Invalid stdout buffer, output is probably redirected");
    }
#if 0
    Result.Rows = si.dwSize.Y;
    Result.Cols = si.dwSize.X;
#else
    Result.Rows = si.srWindow.Bottom - si.srWindow.Top;
    Result.Cols = si.srWindow.Right - si.srWindow.Left;
#endif
    Result.CurrentTime = time(NULL);
    return Result;
}

void term_PrepareConsole(){
    hStdin = GetStdHandle(STD_INPUT_HANDLE);
    if(hStdin == INVALID_HANDLE_VALUE) Die("Error getting stdin handle");
    hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
    if(hStdout == INVALID_HANDLE_VALUE) Die("Error getting stdout handle");
    hStderr = GetStdHandle(STD_ERROR_HANDLE);
    if(hStderr == INVALID_HANDLE_VALUE)  Die("Error getting stderr handle");
    
    term_enableRawMode();
    PrintA(ESC_MOVE_TO_AUX_BUFFER);

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");
    FlushConsoleInputBuffer(hStdin);
    atexit(term_disableRawMode);
}

static inline LPSTR WIN32_formatError(DWORD dwError){
    LPSTR MessageBuffer;
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | 
        FORMAT_MESSAGE_FROM_SYSTEM | 
        FORMAT_MESSAGE_IGNORE_INSERTS |
        FORMAT_MESSAGE_MAX_WIDTH_MASK,
        NULL, dwError, 0, 
        (LPSTR)&MessageBuffer,
        0, NULL
    );

    return MessageBuffer;
}

int GetNumberOfCharInputEvents(){
    DWORD TotalEvents = 0;
    
    // Get the total number of events in the buffer
    if(!GetNumberOfConsoleInputEvents(hStdin, &TotalEvents)) {
        Die("Fatal error reading input events");
    }
    if(TotalEvents == 0){
        return 0;
    }

    INPUT_RECORD *records = malloc(TotalEvents*sizeof(INPUT_RECORD));
    DWORD EventsRead = 0;

    if(!PeekConsoleInputA(hStdin, records, TotalEvents, &EventsRead)){
        return 0;
    }

    // Count only the keyboard events
    int CharMsgCount = 0;
    for(DWORD i = 0; i < EventsRead; ++i){
        if(records[i].EventType == KEY_EVENT){
            KEY_EVENT_RECORD key = records[i].Event.KeyEvent;
            
            if(key.bKeyDown && key.uChar.UnicodeChar != L'\0'){
                CharMsgCount++;
            }
        }
    }

    free(records);
    return CharMsgCount;
}

static inline bool32 readyToRead(){
    DWORD Feedback;
    switch(GetFileType(hStdin)){
        case FILE_TYPE_CHAR:
            Feedback = GetNumberOfCharInputEvents();
            break;
        case FILE_TYPE_PIPE:
            PeekNamedPipe(hStdin, NULL, 0, NULL, &Feedback, NULL);
            break;
        default:
            Die("Error reading stdin : Invalid stdin handle!\n");
            break;
    }

    return Feedback != 0;
}

static inline char pollByte(){
    u32 elapsed = 0, interval = 5;
    while(elapsed < TIMEOUT_MS){
        if(readyToRead()){
            return readByte();
        }
        Sleep(interval);
        elapsed += interval;
    }

    return (char)0;
}

/* Input output */
static inline char readByte(){
    char result;
    DWORD readFeedback;
    if(!ReadFile(hStdin, &result, 1, &readFeedback, NULL)){
        Die("Error reading stdin. (readByte)");
    }

    return result;
}

// u32 io_WriteOutput(const char *src, u32 size){
//     DWORD Feedback;

//     if((!WriteFile(hStdout, src, size, &Feedback, NULL)) || (Feedback != size)){
//         Die("Error writting to stdout. %p R: %u F: %u", src, size, Feedback);
//     }

//     return Feedback;
// }

// TODO: Better error handling for these functions!!!

i64 io_ReadFile(fHandle f, char *destBuffer, u32 maxBufferSize){
    DWORD Feedback;
    if(!ReadFile(f, destBuffer, maxBufferSize, &Feedback, NULL)){
        //Die("Read file failed (requested %u, read %u bytes)", maxBufferSize, Feedback);
        return -1;
    }

    return Feedback;
}
i64 io_WriteFile(fHandle f, char *string, u32 size){
    DWORD Feedback;
    if(!WriteFile(f, string, size, &Feedback, NULL)){
        return -1;
    }

    return (i64)Feedback;
}

fHandle io_FileOpenForWrite(const char *path){
    HANDLE hOutFile = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 
        FILE_ATTRIBUTE_NORMAL, NULL);
    if(hOutFile == INVALID_HANDLE_VALUE){
        //WIN32_ErrorExit("CreateFile failed for path: %s", destPath);
        return (fHandle)-1;
    }

    return hOutFile;
}
fHandle io_FileOpenForRead(const char *path){
    HANDLE hInFile = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, 
        FILE_ATTRIBUTE_NORMAL, NULL);
    if(hInFile == INVALID_HANDLE_VALUE){
        //Die("CreateFile failed for path: %s", filePath);
        return (fHandle)-1;
    }

    return hInFile;
}

i64 io_WriteWholeFile(const char *destPath, char *string, u32 size){
    fHandle hOutFile = io_FileOpenForWrite(destPath);
    if(hOutFile == (fHandle)-1) return -1;
    
    i64 result = io_WriteFile(hOutFile, string, size);
    CloseHandle(hOutFile);

    return result;
}

i64 io_ReadWholeFile(const char *filePath, char *destBuffer, u32 maxBufferSize){
    fHandle hInFile = io_FileOpenForRead(filePath);
    if(hInFile == (fHandle)-1) return -1;

    i64 result = io_ReadFile(hInFile, destBuffer, maxBufferSize);
    CloseHandle(hInFile);

    return result;
}

i64 io_GetFileSize(const char *filePath){
    WIN32_FILE_ATTRIBUTE_DATA fi;
    if(!GetFileAttributesExA(filePath, GetFileExInfoStandard, &fi)){
        return -1;
    }
    return (i64)((u64)fi.nFileSizeLow | ((u64)fi.nFileSizeHigh << 32));
}

bool32 io_FileExists(const char *path){
    if(path == NULL || path[0] == '\0') return false;

    DWORD attributes = GetFileAttributesA(path);
    if(attributes == INVALID_FILE_ATTRIBUTES) return false;
    if(attributes & FILE_ATTRIBUTE_DIRECTORY) return false;

    /* _access mode 4 = read, 2 = write */
    return _access(path, 4) == 0 ? true : false;
}

bool32 io_FileCreate(const char *path){
    if(path == NULL || path[0] == '\0') return false;

    HANDLE hFile = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL, NULL);

    if(hFile == INVALID_HANDLE_VALUE){
        DWORD error = GetLastError();
        if(error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) return false;

        DWORD attributes = GetFileAttributesA(path);
        if(attributes == INVALID_FILE_ATTRIBUTES) return false;
        return (attributes & FILE_ATTRIBUTE_DIRECTORY) ? false : true;
    }

    CloseHandle(hFile);
    return true;
}

static inline bool32 isValidDir(const char *path){
    DWORD attributes = GetFileAttributesA(path);
    return (attributes != INVALID_FILE_ATTRIBUTES) &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) ? true : false;
}

i32 io_DirCreate(const char *path){
    if(CreateDirectoryA(path, NULL) != 0) return 0;
    return 1;
}

i32 io_DirCreateR(const char *path){
    char tmpBuffer[512];
    size_t len = strlen(path);

    if(len == 0 || len >= sizeof(tmpBuffer)) return 1;

    memcpy(tmpBuffer, path, len + 1);

    /* Strip trailing separators, but keep a drive root like "C:\" */
    while(len > 1 && (tmpBuffer[len - 1] == '\\' || tmpBuffer[len - 1] == '/') &&
          !(len == 3 && tmpBuffer[1] == ':')){
        tmpBuffer[--len] = '\0';
    }

    i32 err = 0;

    /* Walk every component and create it before descending further */
    for(char *p = tmpBuffer + 1; *p; p++){
        if(*p == '\\' || *p == '/'){
            char separator = *p;
            *p = '\0';
            if(!isValidDir(tmpBuffer)){
                if(io_DirCreate(tmpBuffer) != 0) err = (i32)(p - tmpBuffer);
            }
            *p = separator;
        }
    }

    if(!isValidDir(tmpBuffer)){
        if(io_DirCreate(tmpBuffer) != 0) err = (i32)len;
    }

    return err;
}

bool32 io_GetHomeDir(char *outPath, size_t size){
    wchar_t wpath[1024];
    u32 feedback = GetEnvironmentVariableW(L"USERPROFILE", wpath, (DWORD)size);
    if(feedback == 0) return false;

    i32 needed = WideCharToMultiByte(CP_UTF8, 0, wpath, -1, NULL, 0, NULL, NULL);
    bool32 ok = false;
    if(needed > 0 && (size_t)needed <= size){
        WideCharToMultiByte(CP_UTF8, 0, wpath, -1, outPath, needed, NULL, NULL);
        ok = true;
    }

    return ok;
}

static int getNumberOfCharInputEvents(){
    DWORD TotalEvents = 0;
    
    // Get the total number of events in the buffer
    if(!GetNumberOfConsoleInputEvents(hStdin, &TotalEvents)) {
        Die("Fatal error reading input events");
    }
    if(TotalEvents == 0){
        return 0;
    }

    INPUT_RECORD records[TotalEvents];
    DWORD EventsRead = 0;

    if(!PeekConsoleInputA(hStdin, records, TotalEvents, &EventsRead)) {
        return 0;
    }

    // Count only the keyboard events
    int CharMsgCount = 0;
    for(DWORD i = 0; i < EventsRead; ++i){
        if(records[i].EventType == KEY_EVENT){
            KEY_EVENT_RECORD key = records[i].Event.KeyEvent;
            
            if(key.bKeyDown && key.uChar.UnicodeChar != L'\0'){
                CharMsgCount++;
            }
        }
    }

    return CharMsgCount;
}

i32 io_ReadInputChunk(input_chunk *out, i32 timeoutMs){
    out->size = 0;
    DWORD dwRes = WaitForSingleObject(hStdin, timeoutMs);
    if((dwRes & WAIT_ABANDONED) || (dwRes == WAIT_FAILED)){
        return READ_INPUT_ERROR_FAILED;
    }else if(dwRes & WAIT_TIMEOUT){
        return READ_INPUT_ERROR_TIMEOUT;
    }

    i32 inputEvents = getNumberOfCharInputEvents();
    if(inputEvents == 0) return READ_INPUT_ERROR_TIMEOUT;

    DWORD dwFeedback;
    DWORD dwResult = ReadFile(hStdin, out->bytes, sizeof(out->bytes), &dwFeedback, NULL);
    out->size = dwFeedback;
    if(!dwResult){
        return (dwFeedback == 0) ? READ_INPUT_ERROR_EOF : READ_INPUT_ERROR_FAILED;
    }

    else return READ_INPUT_ERROR_SUCESS;
}

#endif