// In-memory file for exercising the real serializer and legacy save loader in ARM tests.
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
static unsigned char memoryFile[6][16384];
static long fileLen[6],mockOffset;
static int which;
#define used fileLen[which]
#define saveBytes memoryFile[which]
static int file_index(const char *path){
    if(strstr(path,"history."))return strstr(path,".a")?4:5;
    if(strstr(path,".bak"))return 1;
    if(strstr(path,"run.a"))return 2;
    if(strstr(path,"run.b"))return 3;
    return 0;
}
static FILE *open_memory(const char *path,const char *mode){
    mockOffset=0;which=file_index(path);
    if(mode[0]=='w')used=0;
    else if(!used){errno=ENOENT;return NULL;}
    return (FILE*)saveBytes;
}
static size_t write_memory(const void *data,size_t size,size_t n,FILE *stream){
    if(mockOffset+size*n>sizeof saveBytes)return 0;
    memcpy(saveBytes+mockOffset,data,size*n);
    mockOffset+=size*n;used=mockOffset;return n;
}
static size_t read_memory(void *data,size_t size,size_t n,FILE *stream){
    if(mockOffset+size*n>used)return 0;
    memcpy(data,saveBytes+mockOffset,size*n);
    mockOffset+=size*n;return n;
}
#define mkdir(...) 0
#define fopen open_memory
#define fclose(...) 0
#define fread read_memory
#define fwrite write_memory
#define fseek(f,off,base) (mockOffset=((base)==SEEK_END?used:0)+(off),0)
#define fflush(f) 0
#define ftell(...) mockOffset
#define rewind(...) (mockOffset=0)
#define remove(path) (fileLen[file_index(path)]=0)
#define rename(...) 0
#include "source/save.h"
