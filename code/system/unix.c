#ifndef UNIX_C
#define UNIX_C

#include "res/escape.h"
#include "types.h"
#include "io.h"
#include "main.h"

#include <stdlib.h>

#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <locale.h>

static inline char readByte();

static struct termios orig_termios;

static void term_disableRawMode(){
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    PrintA(ESC_MOVE_TO_MAIN_BUFFER);
    PrintA(ESC_YESOVERFLOW);
}

static void term_enableRawMode(){
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(term_disableRawMode);
    struct termios raw = orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    // raw.c_cc[VMIN] = 0;
    // raw.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

console_info term_GetConsoleSystemInfo(){
    console_info Result;

    struct winsize ws;
    if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0){
        Die("Couldn't get terminal size");
    }else{
        Result.Cols = ws.ws_col;
        Result.Rows = ws.ws_row;
    }

    Result.CurrentTime = time(NULL);

    return Result;
}

void term_PrepareConsole(){
    term_enableRawMode();
    setlocale(LC_ALL, "C.UTF-8");
    
    PrintA(ESC_MOVE_TO_AUX_BUFFER);
    PrintA(ESC_NOOVERFLOW);
    atexit(term_disableRawMode);
}

static inline char pollByte(){
    fd_set readfds;
    struct timeval timeout;
    
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    timeout.tv_sec = TIMEOUT_MS / 1000;
    timeout.tv_usec = (TIMEOUT_MS - timeout.tv_sec * 1000) * 1000;

    int ready = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);

    if(ready > 0 && FD_ISSET(STDIN_FILENO, &readfds)){
        return readByte();
    }

    return 0;
}

static inline char readByte(){
    char result;
    int readFeedback = read(STDIN_FILENO, &result, sizeof(char));
    if(readFeedback < 0){
        Die("Error reading stdin. (readByte)");
    }

    return result;
}

static inline i32 writen(int fd, const void *buffer, i32 len){
    i32 pos = 0;
    while(len){
        i32 res = write(fd, (char*)buffer + pos, len);
        if(res < 0){
            return len;
        }
        len -= res;
        pos += res;
    }

    return 0;
}

// u32 io_WriteOutput(const char *src, u32 size){
//     return writen(STDOUT_FILENO, src, size);
// }

i64 io_ReadFile(fHandle f, char *destBuffer, u32 maxBufferSize){
    i32 Feedback = read(f, destBuffer, maxBufferSize);
    if(Feedback < 0) return -1; //die("Fatal error reading f %d", f);
    
    return Feedback;
}
i64 io_WriteFile(fHandle f, char *string, u32 size){
    u32 Feedback = writen(f, string, size);
    debug_check(Feedback > 0) Die("Fatal error writting to file %d", f);
    if(Feedback > 0) return -1; //die("Fatal error writing to f %d", f);

    return size;
}

fHandle io_FileOpenForWrite(const char *path){
    int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if(fd < 0) return -1; //die("Error crating file %s", destPath);

    return fd;
}
fHandle io_FileOpenForRead(const char *path){
    int fd = open(path, O_RDONLY);
    if(fd < 0) return -1; //die("Error opening file %s", filePath);

    return fd;
}

i64 io_WriteWholeFile(const char *destPath, char *string, u32 size){
    int fd = io_FileOpenForWrite(destPath);
    
    i64 result = io_WriteFile(fd, string, size);
    close(fd);

    return result;
}

i64 io_ReadWholeFile(const char *filePath, char *destBuffer, u32 maxBufferSize){
    int fd = io_FileOpenForRead(filePath);
    
    i64 result = io_ReadFile(fd, destBuffer, maxBufferSize);
    close(fd);
    
    return result;
}

i64 io_GetFileSize(const char *filePath){
    struct stat st;
    if(stat(filePath, &st) < 0) return -1; //die("Error stating file %s", filePath);

    int64 Result = st.st_size;

    return Result;
}

bool32 io_FileExists(const char *path){
    if(path == NULL || path[0] == '\0') return false;

    struct stat st;
    if(stat(path, &st) != 0) return false;
    if(!S_ISREG(st.st_mode)) return false;

    return access(path, R_OK) == 0 ? true : false;
}

bool32 io_FileCreate(const char *path){
    if(path == NULL || path[0] == '\0') return false;

    int fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0644);
    if(fd < 0){
        if(errno != EEXIST) return false;

        /* Already existing is fine, but an existing directory is not a file */
        struct stat st;
        if(stat(path, &st) != 0) return false;
        return S_ISREG(st.st_mode) ? true : false;
    }

    close(fd);
    return true;
}

static inline bool32 isValidDir(const char *path){
    struct stat st;
    if(stat(path, &st) != 0) return false;
    return S_ISDIR(st.st_mode) ? true : false;
}

i32 io_DirCreate(const char *path){
    if(mkdir(path, 0755) == 0) return 0;
    return 1;
}

i32 io_DirCreateR(const char *path){
    char tmpBuffer[512];
    size_t len = strlen(path);

    if(len == 0 || len >= sizeof(tmpBuffer)) return 1;

    memcpy(tmpBuffer, path, len + 1);

    /* Strip trailing separators, but keep a lone root "/" */
    while(len > 1 && tmpBuffer[len - 1] == '/') tmpBuffer[--len] = '\0';

    i32 err = 0;

    /* Walk every component and create it before descending further */
    for(char *p = tmpBuffer + 1; *p; p++){
        if(*p == '/'){
            *p = '\0';
            if(!isValidDir(tmpBuffer)){
                if(mkdir(tmpBuffer, 0755) != 0) err = (i32)(p - tmpBuffer);
            }
            *p = '/';
        }
    }

    if(!isValidDir(tmpBuffer)){
        if(mkdir(tmpBuffer, 0755) != 0) err = (i32)len;
    }

    return err;
}

bool32 io_GetHomeDir(char *outPath, size_t size){
    if(size == 0) Die("io_GetHomeDir failed with size == 0");
    const char *homePath = getenv("HOME");
    if(homePath == 0) return false;
    
    size_t homePathLen = strlen(homePath);

    size_t copyLen = MIN_VAL(size-1, homePathLen);
    memcpy(outPath, homePath, copyLen);
    outPath[copyLen] = 0;

    return true;
}

i32 io_ReadInputChunk(input_chunk *out, i32 timeoutMs){
    out->size = 0;
    
    int             retval;
    fd_set          rfds;
    struct timeval  tv;

    /* Watch stdin (fd 0) to see when it has input.  */

    FD_ZERO(&rfds);
    FD_SET(STDIN_FILENO, &rfds);

    /* Wait up to five seconds.  */

    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = timeoutMs % 1000;

    retval = select(1, &rfds, NULL, NULL, &tv);

    if(retval == -1) return READ_INPUT_ERROR_FAILED;
    else if(retval){
        retval = read(STDIN_FILENO, out->bytes, sizeof(out->bytes));
        out->size = retval;
        if(retval == 0) return READ_INPUT_ERROR_EOF;
        else return READ_INPUT_ERROR_SUCESS;

    }else return READ_INPUT_ERROR_TIMEOUT;
}

#endif /* UNIX_C */
