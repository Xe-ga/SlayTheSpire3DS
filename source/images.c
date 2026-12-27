#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>
#include "images.h"
static C3D_Tex tex[HM_END];
static Tex3DS_SubTexture sub[HM_END];
#include <string.h>
#include <zlib.h>
// artpack.py stores Morton-ordered pixels in the exact GPU format.
// No texture other than the opening menu is required to show the first frame.
typedef struct {u32 offset,packed;u16 w,h,W,H;} Record;
static Record table[HM_END];
#include "hermit_manifest.h"
#include "rig.h"
static FILE *file,*extraFile;
FILE *hermit_audio_file(void){return extraFile;}
_Static_assert(HM_END-ART_COUNT==HM_N,"DLC art stride");
static u8 chunk[600000],readBuffer[16384];
static u32 fileSize,nextOffset,frame,lastUsed[HM_END],resident;
static int pending[8],pendingN;
#define LIMIT (25u*1024*1024)
static u32 bytes(const Record*r){return r->W*r->H*((r->packed>>31)?2:4);}
static void release(int id){
    C3D_TexDelete(&tex[id]);
    sub[id].width=0;resident-=bytes(&table[id]);
}
static unsigned reads;
unsigned images_reads(void){return reads;}
bool images_evict_idle(void){
    int victim=-1;
    for(int i=0;i<HM_END;i++)if(sub[i].width&&frame-lastUsed[i]>3&&
        (victim<0||frame-lastUsed[i]>frame-lastUsed[victim]))victim=i;
    if(victim<0)return false;
    release(victim);
    return true;
}
// Keep adjacent small textures in one read. Large textures go directly
// to the inflater's input buffer without reading an extra SD block per seek.
static u32 physical,cacheStart,cacheEnd;
static const u8 *packed_data(u32 offset,u32 size){
    if(offset>=cacheStart&&offset+size<=cacheEnd)return readBuffer+(offset-cacheStart);
    bool small=size<=sizeof readBuffer/2;
    u32 n=small?sizeof readBuffer:size;
    if(n>fileSize-offset)n=fileSize-offset;
    if(offset!=physical&&fseek(file,offset,SEEK_SET))return NULL;
    if(small)cacheEnd=0;
    u8 *dst=small?readBuffer:chunk;
    reads++;physical=~0u;
    if(fread(dst,1,n,file)!=n)return NULL;
    physical=offset+n;
    if(small){cacheStart=offset;cacheEnd=physical;}
    return dst;
}
static bool ensure(int id){
    if((unsigned)id>=HM_END||(id>=ART_COUNT&&!extraFile))return false;
    lastUsed[id]=frame;
    if(sub[id].width)return true;
    const Record*r=table+id;
    u32 n=r->packed&0x7fffffff;
    const u8 *packed;
    if(id>=ART_COUNT){
        if(fseek(extraFile,r->offset,SEEK_SET)||fread(chunk,1,n,extraFile)!=n)return false;
        packed=chunk;reads++;
    }else packed=packed_data(r->offset,n);
    if(!packed)return false;
    if(id<ART_COUNT)nextOffset=r->offset+n;
    // Evict only resources unused for several completed GPU frames.
    while(resident+bytes(r)>LIMIT)if(!images_evict_idle())return false;
    C3D_Tex *t=tex+id;
    // The available linear heap also depends on the loader and sound buffers.
    while(!C3D_TexInit(t,r->W,r->H,(r->packed>>31)?GPU_RGBA4:GPU_RGBA8))
        if(!images_evict_idle())return false;
    uLongf size=bytes(r);
    if(uncompress(t->data,&size,packed,n)!=Z_OK||size!=bytes(r)){
        C3D_TexDelete(t);return false;
    }
    // These outlines are alpha masks. An orange base turns cyan tints green.
    if(id==HALO||id==HUD_reticleArrow){
        if(r->packed>>31){
            u16 *pixels=t->data;
            for(unsigned j=0;j<size/2;j++)pixels[j]|=0xfff0;
        }else{
            u32 *pixels=t->data;
            for(unsigned j=0;j<size/4;j++)pixels[j]|=0xffffff00u;
        }
    }
    C3D_TexFlush(t);
    C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);
    C3D_TexSetWrap(t,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    sub[id]=(Tex3DS_SubTexture){r->w,r->h,0,1,(float)r->w/r->W,1-(float)r->h/r->H};
    resident+=size;
    return true;
}
// The manifest pins this exact conversion, including the two mesh records.
bool images_load_hermit(const char *path){
    if(extraFile)return false;
    FILE *f=fopen(path,"rb");if(!f)return false;
    u32 sum=0,h[4],left=HM_BYTES;
    while(left){
        size_t n=left>sizeof readBuffer?sizeof readBuffer:left;
        if(fread(readBuffer,1,n,f)!=n)goto fail;
        sum=crc32(sum,readBuffer,n);left-=n;
    }
    cacheStart=cacheEnd=0;
    if(fgetc(f)!=EOF||ferror(f)||sum!=HM_CRC||fseek(f,0,SEEK_SET)||
        fread(h,1,16,f)!=16||memcmp(h,"HMT1",4)||h[1]!=HM_N||h[2]!=HM_BYTES||
        fread(table+ART_COUNT,sizeof(Record),HM_N,f)!=HM_N)goto fail;
    for(unsigned i=ART_COUNT;i<HM_END;i++){
        Record r=table[i];
        if(!r.w||!r.h||r.w>r.W||r.h>r.H||r.W>512||r.H>512||
           !r.packed||r.packed>sizeof chunk||r.offset>HM_BYTES-r.packed)goto fail;
    }
    if(!rig_hermit(f))goto fail;
    extraFile=f;return true;
fail:
    cacheStart=cacheEnd=0;fclose(f);return false;
}
bool images_load(void){
    file=fopen("romfs:/art.bin","rb");
    if(!file)return false;
    setvbuf(file,NULL,_IONBF,0);
    cacheStart=cacheEnd=0;
    u32 h[4];
    if(fread(h,1,sizeof h,file)!=sizeof h||memcmp(h,"ART7",4)||h[1]!=ART_COUNT||
        fread(table,1,(sizeof(Record)*ART_COUNT),file)!=(sizeof(Record)*ART_COUNT))return false;
    fileSize=h[2];physical=nextOffset=sizeof h+(sizeof(Record)*ART_COUNT);
    if(h[3]>fileSize)return false;
    for(int i=0;i<ART_COUNT;i++){
        Record r=table[i];u32 n=r.packed&0x7fffffff;
        if(!r.w||!r.h||r.w>r.W||r.h>r.H||r.W>1024||r.H>1024||
           !n||n>sizeof chunk||n>fileSize||r.offset>fileSize-n)return false;
    }
    // Boot order matches the sequential region written by artpack.
    for(u32 pos=nextOffset;pos<h[3];pos=nextOffset){
        int i=0;while(i<ART_COUNT&&table[i].offset!=pos)i++;
        if(i==ART_COUNT||sub[i].width||!ensure(i))return false;
    }
    return sub[FONT].width&&sub[TITLE].width;
}
void images_free(void){
    for(int i=0;i<HM_END;i++)if(sub[i].width)release(i);
    if(file)fclose(file);
    file=NULL;
    if(extraFile)fclose(extraFile);
    extraFile=NULL;
}
void warm_clip(int first,int count,int k){
    if(pendingN>=8)return;
    for(int j=1;j<=count&&j<=12;j++){
        int id=first+(k+j)%count;
        if(!sub[id].width){
            for(int i=0;i<pendingN;i++)if(pending[i]==id)return;
            pending[pendingN++]=id;return;
        }
        lastUsed[id]=frame;
    }
}
void images_next_frame(void){
    // Prioritise the next sample for every visible actor, with a bounded budget.
    static int roundRobin;
    if(pendingN){
        int loops=pendingN>2?2:pendingN;
        while(loops--)ensure(pending[(roundRobin++)%pendingN]);
        pendingN=0;
    }
    frame++;
}
#include "stereo.inc"
// DLC icons are cropped to their alpha bounds, unlike the square base atlas.
static inline void fit_item_icon(int id,float*x,float*y,float*w,float*h){
    if(id<HM_ITEM_Momento||id>HM_ECLIPSE){
        fit_bottle(id,x,y,w,h);
        return;
    }
    const Record *r=&table[id];
    if(!r->w||!r->h)return;
    float s=fminf(*w/r->w,*h/r->h);
    *x+=(*w-s*r->w)*.5f;*y+=(*h-s*r->h)*.5f;
    *w=s*r->w;*h=s*r->h;
}
void art(int id,float x,float y,float w,float h) {
    if(collecting)remember((EyeDraw){D_IMAGE,id,x,y,w,h});
    fit_item_icon(id,&x,&y,&w,&h);
    if(!ensure(id))return;
    C2D_Image im={&tex[id],&sub[id]};
    C2D_DrawImageAt(im,x,y,.5f,NULL,w/sub[id].width,h/sub[id].height);
}
void sprite(int id,float cx,float bottom,float w,float h) {
    if(!ensure(id))return;
    float k=fminf(w/sub[id].width,h/sub[id].height);
    w=sub[id].width*k; h=sub[id].height*k;
    art(id,cx-w/2,bottom-h,w,h);
}


static C2D_ImageTint tint(unsigned c,float alpha){
    C2D_ImageTint t;
    C2D_PlainImageTint(&t,C2D_Color32(c>>16,(c>>8)&255,c&255,(int)(alpha*255)),1);
    return t;
}
// Flush both edges of the pass. Citro2D batches quads until the next state
// change. The normal alpha factors match the initial Citro3D state.
void additive_blend(bool enabled){
    if(collecting)remember((EyeDraw){D_BLEND,enabled});
    C2D_Flush();
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,
        enabled?GPU_ONE:GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);
}
void paint(int id,float x,float y,float w,float h,float angle,unsigned color,float alpha){
    if(collecting)remember((EyeDraw){D_TINT,id,x,y,w,h,angle,alpha,color});
    fit_item_icon(id,&x,&y,&w,&h);
    if(!ensure(id))return;
    C2D_Image im={&tex[id],&sub[id]};
    C2D_ImageTint t=tint(color,alpha);
    C2D_DrawImageAtRotated(im,x+w/2,y+h/2,.5f,angle,&t,w/sub[id].width,h/sub[id].height);
}
// Use all six coordinate fields in a stereo command. The id holds opacity.
void compass_triangle(float x,float y,float x1,float y1,float x2,float y2,unsigned c,float opacity){
    int a=(int)(255*opacity+.5f);
    if(collecting)remember((EyeDraw){D_TRIANGLE,a,x,y,x1,y1,x2,y2,c});
    u32 color=C2D_Color32(c>>16,(c>>8)&255,c&255,a);
    C2D_DrawTriangle(x,y,color,x1,y1,color,x2,y2,color,.5f);
}
void box(float x,float y,float w,float h,unsigned c,float alpha){
    if(collecting)remember((EyeDraw){D_RECT,0,x,y,w,h,0,alpha,c});
    C2D_DrawRectSolid(x,y,.5f,w,h,C2D_Color32(c>>16,(c>>8)&255,c&255,(int)(alpha*255)));
}
#include "font_pages.h"
void glyph_rot(int i,float x,float y,float scale,unsigned color,float angle,float alpha){
    if(collecting)remember((EyeDraw){D_LETTER,i,x,y,scale,0,angle,alpha,color});
    int id=color==0x263744?DIALOG_FONT:FONT;
    if(i>=EXTRA_FIRST){
        static const int sheets[]=SCRIPT_IDS;
        i-=EXTRA_FIRST;id=sheets[i/EXTRA_CELLS];i%=EXTRA_CELLS;
    }
    if(!ensure(id))return;
    int u=i%16*32,v=i/16*36;
    float h=(id==FONT||id==DIALOG_FONT)?1024.f:512.f;
    Tex3DS_SubTexture cut={32,36,u/512.f,1-v/h,(u+32)/512.f,1-(v+36)/h};
    C2D_Image im={&tex[id],&cut};
    C2D_ImageTint t=tint(color,alpha);
    if(angle)C2D_DrawImageAtRotated(im,x+16*scale,y+18*scale,.5f,angle,&t,scale,scale);
    else C2D_DrawImageAt(im,x,y,.5f,&t,scale,scale);
}
void glyph(int i,float x,float y,float scale,unsigned color){
    glyph_rot(i,x,y,scale,color,0,1);
}
void sprite_fade(int id,float cx,float bottom,float w,float h,float alpha){
    if(!ensure(id))return;
    bool mirror=w<0;
    float k=fminf(fabsf(w)/sub[id].width,h/sub[id].height);
    w=sub[id].width*k; h=sub[id].height*k;
    if(mirror)w=-w;
    paint(id,cx-w/2,bottom-h,w,h,0,0xffffff,alpha);
}
