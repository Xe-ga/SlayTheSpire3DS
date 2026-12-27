#include "rig.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
typedef struct {float a,b,x,c,d,y;} Affine;
typedef struct {uint32_t bone;float x,y,w;} Influence;
typedef struct {float u,v;uint16_t first,count;} SkinPoint;
typedef struct {uint16_t first,count;uint32_t color;} Span;
typedef struct {
    uint16_t bones;uint8_t reserved,sockets;
    uint32_t points,weights,indices,spans,width,height;
    float center,bottom,w,h;
    uint32_t clips[5];
} Rig;
typedef struct {float x,y,z,u,v,ptx,blend;unsigned color;} Vertex;
_Static_assert(sizeof(Vertex)==32 && sizeof(Rig)==64 && sizeof(Span)==8,"Rig layout");
enum { MAXPOINTS=960, MAXWEIGHTS=3584, MAXBONES=192, MAXINDICES=3600, CAPACITY=30000 };
typedef struct {Affine bone[MAXBONES];float delta[2*MAXWEIGHTS];} Pose;
static Pose idlePose,motionPose;
static Vertex points[MAXPOINTS];
static inline float mix(float a,float b,float f){return a+(b-a)*f;}
static Affine lerp(Affine a,Affine b,float f){
    return (Affine){mix(a.a,b.a,f),mix(a.b,b.b,f),mix(a.x,b.x,f),
                    mix(a.c,b.c,f),mix(a.d,b.d,f),mix(a.y,b.y,f)};
}
// World bone keys include Spine IK and path constraints solved by the importer.
static const Span *sample(const Rig *r,int key,float phase,Pose *p){
    const uint32_t *clip=(const uint32_t*)((const char*)r+r->clips[key]);
    int n=clip[0],channels=clip[1];
    const uint16_t *offset=(const uint16_t*)(clip+2);
    const Affine *local=(const Affine*)(clip+2+(channels+1)/2);
    const Span *draw=(const Span*)(local+(n+1)*r->bones);
    const float *delta=(const float*)(draw+(n+1)*r->spans);
    float t=fminf(1,fmaxf(phase,0))*n;
    int i=(int)t;
    if(i==n)i--;
    float f=t-i;
    const Affine *m=local+i*r->bones;
    for(unsigned b=0;b<r->bones;b++)p->bone[b]=lerp(m[b],m[b+r->bones],f);
    memset(p->delta,0,r->weights*2*sizeof(float));
    for(int j=0;j<channels;j++){
        const float *d=delta+i*channels+j;
        p->delta[offset[j]]=mix(*d,d[channels],f);
    }
    return draw+(int)(t+.5f)*r->spans;
}
// Emitter matrices use the same interpolated pose and scale as the mesh.
static int lastRig=-1,socketCount;
static float socketX[3],socketY[3];
bool rig_socket(int id,int emitter,float *x,float *y){
    if(id!=lastRig||(unsigned)emitter>=(unsigned)socketCount)return false;
    *x=socketX[emitter];*y=socketY[emitter];return true;
}
static int skin(const Rig *r,int key,float idle,float action,float x,float y,float w,float h,float opacity,Vertex *out,int actor){
    bool firstForm=(key&RIG_BASE_FIRST)&&r->clips[3];
    bool rising=key==RIG_RISE&&r->clips[3];
    key&=~(RIG_BASE_FIRST|RIG_RISE);
    if(key<0||key>=5||!r->clips[key])key=0;
    const Influence *weights=(const Influence*)(r+1);
    const SkinPoint *verts=(const SkinPoint*)(weights+r->weights);
    const uint16_t *indices=(const uint16_t*)(verts+r->points);
    const Span *order=sample(r,key==3||firstForm?3:0,idle,&idlePose);
    // Blend the two idle poses before skinning. Eye and back sockets now
    // travel with the visible mesh instead of jumping to the second pose.
    if(rising||(key&&key!=3&&action>=0)){
        const Span *other=sample(r,rising?3:key,rising?idle:action,&motionPose);
        float f=rising?1-action:fmaxf(0,fminf(1,fminf(action*9,(1-action)*6)));
        f=f*f*(3-2*f);
        if(f>.5f)order=other;
        for(unsigned b=0;b<r->bones;b++)idlePose.bone[b]=lerp(idlePose.bone[b],motionPose.bone[b],f);
        for(unsigned k=0;k<2*r->weights;k++)idlePose.delta[k]=mix(idlePose.delta[k],motionPose.delta[k],f);
    }
    float scale=fminf(fabsf(w)/r->w,h/r->h);
    float sxScale=w<0?-scale:scale;
    lastRig=actor;
    socketCount=r->sockets<=3&&r->sockets<=r->bones?r->sockets:0;
    for(int i=0;i<socketCount;i++){
        socketX[i]=x+(idlePose.bone[i].x-r->center)*sxScale;
        socketY[i]=y-(idlePose.bone[i].y-r->bottom)*scale;
    }
    float lift=0,lean=0;
    if(actor==RIG_DEFECT){
        float cycle=idle*12.5663706f;
        lift=6.5f*sinf(cycle)+1.8f*sinf(2*cycle);
        lean=4.2f*cosf(cycle);
    }
    for(unsigned i=0;i<r->points;i++){
        SkinPoint v=verts[i];
        float sx=0,sy=0;
        for(int k=v.first;k<v.first+v.count;k++){
            Influence inf=weights[k];
            Affine m=idlePose.bone[inf.bone];
            float a=inf.x+idlePose.delta[2*k],b=inf.y+idlePose.delta[2*k+1];
            sx+=(m.a*a+m.b*b+m.x)*inf.w;
            sy+=(m.c*a+m.d*b+m.y)*inf.w;
        }
        if(actor==RIG_DEFECT){
            float upper=fminf(1,fmaxf(0,((sy-r->bottom)/r->h-.18f)*1.35f));
            sx+=lean*upper;sy+=lift*upper;
        }
        points[i]=(Vertex){x+(sx-r->center)*sxScale,y-(sy-r->bottom)*scale,.5f,v.u,v.v,0,1,0};
    }
    int count=0;
    for(unsigned i=0;i<r->spans;i++){
        Span s=order[i];
        if(!s.count||!(s.color>>24))continue;
        if((unsigned)s.first+s.count>r->indices||s.count>MAXINDICES-count||s.count%3)return 0;
        unsigned color=(s.color&0xffffff)|((unsigned)((s.color>>24)*opacity)<<24);
        for(int k=s.first;k<s.first+s.count;k++){
            if(indices[k]>=r->points)return 0;
            Vertex v=points[indices[k]];v.color=color;
            out[count++]=v;
        }
    }
    return count;
}
#ifndef RIG_TEST
#include <3ds.h>
#include <citro2d.h>
#include "images.h"
#include <stdio.h>
#include <zlib.h>
typedef struct {uint32_t pos,packed,bytes;} Record;
typedef struct {Rig *rig;C3D_Tex sheet;unsigned last;int id;} Page;
// Five enemies may replace five others while the GPU is still using their
// textures. Keep overflow slots only for this overlap, then trim back to eight.
enum { CACHE_TARGET=8, PAGE_LIMIT=11 };
static Page pages[PAGE_LIMIT];
static Vertex *stream;
static FILE *file;
static unsigned frame,failures,retryAt[RIG_COUNT];
unsigned rig_failures(void){return failures;}
static int cursor;
static Record table[RIG_COUNT][2];
static FILE *hermitFile;
bool rig_hermit(FILE *f){
    if(fread(table[RIG_HERMIT],sizeof(Record),2,f)!=2)return false;
    hermitFile=f;return true;
}
static void release(Page *p){
    if(p->rig){C3D_TexDelete(&p->sheet);free(p->rig);p->rig=NULL;}
}
void rig_begin(void){
    cursor=0;frame++;
    int n=0;
    for(int i=0;i<PAGE_LIMIT;i++)n+=pages[i].rig!=NULL;
    while(n>CACHE_TARGET){
        Page *old=NULL;
        for(int i=0;i<PAGE_LIMIT;i++){
            Page *q=pages+i;
            if(q->rig&&frame-q->last>2&&(!old||q->last<old->last))old=q;
        }
        if(!old)break;
        release(old);n--;
    }
}
void rig_free(void){
    for(unsigned i=0;i<PAGE_LIMIT;i++)release(&pages[i]);
    if(stream)linearFree(stream);
    if(file)fclose(file);
    stream=NULL;file=NULL;
}
static bool inflate_record(FILE *input,Record rec,void *dst){
    static unsigned char buffer[524288];
    uLongf bytes=rec.bytes;
    return rec.packed<=sizeof buffer&&!fseek(input,rec.pos,SEEK_SET)&&
        fread(buffer,1,rec.packed,input)==rec.packed&&
        uncompress(dst,&bytes,buffer,rec.packed)==Z_OK&&bytes==rec.bytes;
}
static Page *try_page(unsigned id){
    if(id>=RIG_COUNT)return NULL;
    if(!file){
        unsigned head[2];
        file=fopen("romfs:/rig.bin","rb");
        if(!file)return NULL;
        if(fread(head,1,8,file)!=8||memcmp(head,"RIG3",4)||head[1]!=RIG_HERMIT||
           fread(table,sizeof table[0],RIG_HERMIT,file)!=RIG_HERMIT){fclose(file);file=NULL;return NULL;}
    }
    if(!stream&&!(stream=linearAlloc(sizeof(Vertex)*CAPACITY)))return NULL;
    Page *p=NULL,*freePage=NULL;int n=0;
    for(int i=0;i<PAGE_LIMIT;i++){
        Page *q=&pages[i];
        if(q->rig&&q->id==(int)id){q->last=frame;return q;}
        if(!q->rig){freePage=q;continue;}
        n++;
        if(frame-q->last>2&&(!p||q->last<p->last))p=q;
    }
    if(n<CACHE_TARGET||!p)p=freePage;
    if(!p){retryAt[id]=frame+3;return NULL;}
    release(p);
    FILE *input=id==RIG_HERMIT?hermitFile:file;
    if(!input)return NULL;
    Record *rec=table[id];
    if(rec->bytes<sizeof(Rig)||rec->bytes>1048576)return NULL;
    Rig *r=malloc(rec->bytes);
    if(!r)return NULL;
    if(!inflate_record(input,rec[0],r)||r->bones>MAXBONES||r->points>MAXPOINTS||
       r->weights>MAXWEIGHTS||r->indices>MAXINDICES||r->width>512||r->height>512||
       rec[1].bytes!=r->width*r->height*4){
        free(r);return NULL;
    }
    // Texture pages share linear memory with the sprite cache. Leave in-flight
    // textures alone and keep the decoded skeleton through allocation retries.
    while(!C3D_TexInit(&p->sheet,r->width,r->height,GPU_RGBA8)){
        if(!images_evict_idle()){free(r);return NULL;}
    }
    p->rig=r;p->last=frame;p->id=id;
    if(!inflate_record(input,rec[1],p->sheet.data)){release(p);return NULL;}
    C3D_TexFlush(&p->sheet);
    C3D_TexSetFilter(&p->sheet,GPU_LINEAR,GPU_LINEAR);
    C3D_TexSetWrap(&p->sheet,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    return p;
}
bool rig_draw(int id,int key,float idle,float action,float x,float y,float w,float h,float opacity){
    return rig_layered(id,key,idle,action,x,y,w,h,opacity,NULL);
}
bool rig_layered(int id,int key,float idle,float action,float x,float y,float w,float h,float opacity,RigLayer layer){
    lastRig=-1;
    if((unsigned)id>=RIG_COUNT||frame<retryAt[id])return false;
    Page *p=try_page(id);
    if(!p){failures++;if(retryAt[id]<=frame)retryAt[id]=frame+60;}
    if(!p||cursor>CAPACITY-MAXINDICES)return false;
    int base=cursor;
    int count=skin(p->rig,key,idle,action,x,y,w,h,opacity,stream+base,id);
    if(!count)return false;
    // The second eye references this exact slice until the frame ends.
    // Keep each 32-byte stream aligned to 128 bytes, without reserving
    // 3600 vertices for a mesh that only uses a few dozen.
    cursor=(base+count+3)&~3;
    if(layer)layer(true,w,opacity);
    int page=(int)(p-pages);
    bool ok=rig_submit(page,base,count);
    if(ok)stereo_rig(page,base,count);
    if(layer)layer(false,w,opacity);
    return ok;
}
bool rig_submit(int page,int base,int count){
    if((unsigned)page>=PAGE_LIMIT||!pages[page].rig||!stream||
       count<=0||count>MAXINDICES||base<0||base>cursor-count)return false;
    Page *p=pages+page;
    Tex3DS_SubTexture cut={1,1,0,1,1,0};
    C2D_Image image={&p->sheet,&cut};
    if(!C2D_DrawImageAt(image,-8,-8,.5f,NULL,1,1))return false;
    C2D_Flush();
    C3D_BufInfo saved=*C3D_GetBufInfo(),buf;
    BufInfo_Init(&buf);
    if(BufInfo_Add(&buf,stream+base,sizeof(Vertex),4,0x3210)<0)return false;
    C3D_SetBufInfo(&buf);
    C3D_DrawArrays(GPU_TRIANGLES,0,count);
    C3D_SetBufInfo(&saved);
    return true;
}
#endif
