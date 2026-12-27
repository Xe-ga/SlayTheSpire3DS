// Each size/read sequence shares its stream. Close the writer before CRC readback.
#include <errno.h>
#include "../modules/storage/store.h"
#define RUN_A RUN_DIR "/run.a"
#define RUN_B RUN_DIR "/run.b"
enum { RUN_SCHEMA=6, RUN_V4_BYTES=offsetof(Run,v5mods), OLD_ACT=offsetof(Run,spent)+328, OLD_TAIL=offsetof(Run,unlocks)-offsetof(Run,act)+4,
       OLD_RUN_BYTES=OLD_ACT+OLD_TAIL };
_Static_assert((int)I_Omamori==163&&(int)I_PureWater==166,"Legacy relic IDs");
static bool expand_run(Run*r,size_t bytes){
    if(bytes!=OLD_RUN_BYTES&&bytes!=OLD_RUN_BYTES+4)return false;
    bool v2=bytes==OLD_RUN_BYTES+4;
    size_t n=v2?166:163;
    unsigned char *raw=(unsigned char*)r;
    memmove(raw+offsetof(Run,act),raw+bytes-OLD_TAIL,OLD_TAIL);
    memmove(r->count,raw+offsetof(Run,spent)+n,n);
    memset(r->spent+n,0,I_DimensionalCoin-n);
    memset(raw+offsetof(Run,count)+n,0,offsetof(Run,act)-offsetof(Run,count)-n);
    memset(raw+offsetof(Run,unlocks)+4,0,sizeof *r-offsetof(Run,unlocks)-4);
    r->secondBoss=v2?r->unlocks[3]:0;
    r->unlocks[3]=0;
    return true;
}
static bool legacy_run(Run*r,ps_info info){
    if(info.schema==5&&info.bytes==RUN_V4_BYTES+12){
        r->modifiers=r->v5mods;r->v5mods=0;return true;
    }
    r->modifiers=r->challengeDay=r->resumeLane=0;
    if(info.schema==4&&info.bytes==RUN_V4_BYTES)return true;
    if(info.schema==3&&info.bytes==RUN_V4_BYTES-8){
        unsigned char *raw=(unsigned char*)r;
        size_t pos=offsetof(Run,act);
        memmove(raw+pos,raw+pos-8,RUN_V4_BYTES-pos);
        memmove(r->count,raw+offsetof(Run,spent)+175,175);
        memset(raw+offsetof(Run,count)+175,0,pos-offsetof(Run,count)-175);
        memset(r->spent+175,0,4);
        return true;
    }
    if(info.schema==1&&info.bytes==OLD_RUN_BYTES)return expand_run(r,info.bytes)&&r->difficulty<=6;
    return info.schema==2&&info.bytes==OLD_RUN_BYTES+4&&expand_run(r,info.bytes);
}
typedef struct { FILE *f; unsigned slot; size_t pos; bool writing,history; } RunStream;
static int run_close(RunStream *s){
    if(!s->f)return 0;
    FILE *f=s->f;s->f=NULL;
    return fclose(f);
}
static int run_size(void *ctx,unsigned slot,size_t *size){
    RunStream *s=ctx;
    if(run_close(s))return -1;
    s->slot=slot;s->writing=false;
    s->f=fopen(s->history?(slot?RUN_DIR "/history.b":RUN_DIR "/history.a"):(slot?RUN_B:RUN_A),"rb");
    if(!s->f)return errno==ENOENT?1:-1;
    // Read the small header, CRC blocks and trailer in one buffered SD request.
#ifdef __3DS__
    setvbuf(s->f,NULL,_IOFBF,16384);
#endif
    if(fseek(s->f,0,SEEK_END))return -1;
    long len=ftell(s->f);
    if(len<0)return -1;
    *size=s->pos=(size_t)len;return 0;
}
static int run_read(void *ctx,unsigned slot,size_t off,void *dst,size_t n){
    RunStream *s=ctx;
    if(!s->f||s->slot!=slot||s->writing){
        size_t size;
        if(run_size(ctx,slot,&size)!=0)return -1;
    }
    // Header, payload chunks and trailer are consecutive. Keep the SD read buffer.
    if(s->pos!=off&&fseek(s->f,(long)off,SEEK_SET))return -1;
    if(fread(dst,1,n,s->f)!=n)return -1;
    s->pos=off+n;
    return 0;
}
static int run_replace(void *ctx,unsigned slot){
    RunStream *s=ctx;
    if(run_close(s))return -1;
    s->slot=slot;s->writing=true;
    s->f=fopen(s->history?(slot?RUN_DIR "/history.b":RUN_DIR "/history.a"):(slot?RUN_B:RUN_A),"wb");
#ifdef __3DS__
    if(s->f)setvbuf(s->f,NULL,_IOFBF,16384);
#endif
    return s->f?0:-1;
}
static int run_append(void *ctx,unsigned slot,const void *src,size_t n){
    RunStream *s=ctx;
    return s->writing&&s->slot==slot&&s->f&&fwrite(src,1,n,s->f)==n?0:-1;
}
static int run_sync(void *ctx,unsigned slot){
    RunStream *s=ctx;
    return s->writing&&s->slot==slot&&s->f&&!fflush(s->f)?run_close(s):-1;
}
static ps_io run_io(RunStream *s){
    return (ps_io){s,run_size,run_read,run_replace,run_append,run_sync};
}
// Fixed headers stay on the fast path. Larger payloads append their
// card IDs and are validated by the same two-slot reader before decoding.
static ps_status read_payload_growing(ps_io *io,void *header,size_t n,ps_info *info,void **payload){
    *payload=NULL;
    ps_status status=ps_load(io,header,n,info);
    if(status!=PS_SMALL)return status;
    if(info->schema!=6||info->bytes>INT_MAX||info->bytes%4)return PS_VERSION;
    size_t size=info->bytes;
    void *p=malloc(size);
    if(!p)return PS_SMALL;
    status=ps_load(io,p,size,info);
    if(status!=PS_OK||info->bytes!=size){free(p);return PS_IO;}
    memcpy(header,p,n);*payload=p;return PS_OK;
}
static bool decode_run(Run *r,ps_info info,const void *payload,PendingRewards *pending){
    if(info.schema!=RUN_SCHEMA){
        if(!legacy_run(r,info))return false;
    }else{
        if(r->extended||r->capacity||info.bytes<sizeof *r)return false;
        size_t n=r->deckN>DECK_INLINE?(size_t)r->deckN:0;
        if(n>(info.bytes-sizeof *r)/sizeof(int))return false;
        size_t end=sizeof *r+n*sizeof(int);
        if(info.bytes!=end){
            if(!payload||info.bytes-end!=sizeof(PendingRewards))return false;
            const PendingRewards *m=(const PendingRewards*)((const char*)payload+end);
            if(!valid_rewards(r,m))return false;
            if(pending)*pending=*m;
        }
        if(n){
            if(!payload||!deck_reserve(r,r->deckN))return false;
            memcpy(r->extended,(const char*)payload+sizeof *r,n*sizeof(int));
        }
    }
    if(validate_run(r,sizeof *r))return true;
    deck_release(r);return false;
}
static bool load_checkpoint(Run *r,PendingRewards *pending){
    if(pending)memset(pending,0,sizeof *pending);
    RunStream s={0};ps_io io=run_io(&s);ps_info info;Run candidate={0};void *payload;
    ps_status status=read_payload_growing(&io,&candidate,sizeof candidate,&info,&payload);
    if(run_close(&s)){free(payload);return false;}
    if(status==PS_EMPTY)return read_run(r,SAVE)||read_run(r,SAVE ".bak");
    bool ok=status==PS_OK&&decode_run(&candidate,info,payload,pending);
    free(payload);
    if(ok)*r=candidate;
    return ok;
}
static bool load_saved_run(Run *r){return load_checkpoint(r,NULL);}
static bool save_checkpoint(const Run *r,const PendingRewards *pending){
    if(pending&&!valid_rewards(r,pending))return false;
    Run candidate=*r;
    if(!validate_run(&candidate,sizeof candidate))return false;
    mkdir("sdmc:/3ds",0777);mkdir(RUN_DIR,0777);
    RunStream s={0};ps_io io=run_io(&s);ps_info info;
    size_t n=r->deckN>DECK_INLINE?(size_t)r->deckN:0;
    size_t size=sizeof candidate+n*sizeof(int)+(pending?sizeof *pending:0);
    candidate.extended=NULL;candidate.capacity=0;
    if(r->extended&&!n)memcpy(candidate.deck,r->extended,r->deckN*sizeof(int));
    void *wire=&candidate;
    if(n||pending){
        wire=malloc(size);if(!wire)return false;
        memcpy(wire,&candidate,sizeof candidate);
        if(n)memcpy((char*)wire+sizeof candidate,DECK_OF(r),n*sizeof(int));
        if(pending)memcpy((char*)wire+size-sizeof *pending,pending,sizeof *pending);
    }
    ps_status status=ps_save_fixed(&io,wire,size,RUN_SCHEMA,&info);
    if(status==PS_VERSION&&!run_close(&s)){
        Run old={0};void *buf;
        status=read_payload_growing(&io,&old,sizeof old,&info,&buf);
        bool valid=!run_close(&s)&&status==PS_OK&&decode_run(&old,info,buf,NULL);
        free(buf);
        if(valid){
            deck_release(&old);
            status=ps_save(&io,wire,size,RUN_SCHEMA,&info);
        }else status=PS_VERSION;
    }
    if(n||pending)free(wire);
    return !run_close(&s)&&status==PS_OK;
}
static bool save_run(const Run *r){return save_checkpoint(r,NULL);}
static void clear_run(void){
    remove(RUN_A);remove(RUN_B);remove(SAVE);remove(SAVE ".bak");
}