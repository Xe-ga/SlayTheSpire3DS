// Stable Russian source keys; all gameplay IDs and save data stay language independent.
#include "font_pages.h"
#ifndef UI_TEST
static unsigned char languageData[262144];
#endif
static const unsigned char *strings;
static unsigned stringBytes,stringCount;
static int loadedLang=-1;
static unsigned ui_word(unsigned offset){
    unsigned v;memcpy(&v,strings+offset,4);return v;
}
static bool load_strings(int code){
    if((unsigned)code>=LANG_COUNT)return false;
    slot5_language(code!=0);
    if(code==loadedLang)return !code||stringCount>0;
    loadedLang=code;stringCount=0;
    if(!code)return true;
#ifdef UI_TEST
    // ui_test.py maps the same ROMFS packs as the hardware loader.
    strings=(const unsigned char*)(0x1200004u+(code-1)*262144u);
    memcpy(&stringBytes,strings-4,4);
#else
    char path[80];
    snprintf(path,sizeof path,"romfs:/lang/%s.ui",langCodes[code]);
    FILE*f=fopen(path,"rb");
    if(!f)return false;
    strings=languageData;
    stringBytes=fread(languageData,1,sizeof languageData,f);fclose(f);
#endif
    if(stringBytes<8||memcmp(strings,"UI01",4)||strings[stringBytes-1]||ui_word(4)>(stringBytes-8)/8)return false;
    stringCount=ui_word(4);return true;
}
static const char *tr(const char*s){
    if(!uiLang||!s||!*s)return s;
    if(loadedLang!=uiLang&&!load_strings(uiLang)){uiLang=0;slot5_language(false);return s;}
    uint32_t h=2166136261u;
    for(const unsigned char *p=(const unsigned char*)s;*p;p++)h=(h^*p)*16777619u;
    unsigned lo=0,hi=stringCount;
    while(lo<hi){
        unsigned m=(lo+hi)/2,k=ui_word(8+m*8);
        if(k<h)lo=m+1;
        else if(k>h)hi=m;
        else{
            unsigned pos=ui_word(12+m*8);
            return pos<stringBytes?(const char*)strings+pos:s;
        }
    }
    return s;
}
// Translate templates before formatting, and translate name arguments separately.
// Format strings are checked against their source signatures by the packer.
static int ui_format(char *dst,size_t size,const char *fmt,va_list args){
    if(!uiLang)return vsnprintf(dst,size,fmt,args);
    fmt=tr(fmt);
    if(!strstr(fmt,"%s"))return vsnprintf(dst,size,fmt,args);
    size_t used=0;
    while(*fmt&&used+1<size){
        if(*fmt!='%'){dst[used++]=*fmt++;continue;}
        fmt++;
        if(*fmt=='%'){dst[used++]='%';fmt++;continue;}
        char spec[12]="%";int n=1;
        while(*fmt&&strchr("+0123456789",*fmt)&&n<9)spec[n++]=*fmt++;
        if(!*fmt)break;
        char type=*fmt++;spec[n]=type;
        int len=type=='s'?snprintf(dst+used,size-used,"%s",tr(va_arg(args,const char*))):
            type=='d'?snprintf(dst+used,size-used,spec,va_arg(args,int)):
            type=='u'||type=='X'?snprintf(dst+used,size-used,spec,va_arg(args,unsigned)):-1;
        if(len<0)break;
        if((size_t)len>=size-used){used=size-1;break;}
        used+=len;
    }
    if(size)dst[used]=0;
    return used;
}
static int ui_print(char *dst,size_t size,const char *fmt,...){
    va_list args;va_start(args,fmt);int n=ui_format(dst,size,fmt,args);va_end(args);return n;
}
static int character_cell(unsigned cp){
    if(cp>=32&&cp<127)return cp-32;
    if(cp>=1040&&cp<1104)return cp-1040+95;
    for(int i=159;i<EXTRA_FIRST;i++)if(chars[i]==cp)return i;
    int lo=EXTRA_FIRST,hi=sizeof advances;
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(chars[mid]==cp)return mid;
        if(chars[mid]<cp)lo=mid+1;else hi=mid;
    }
    return -1;
}
