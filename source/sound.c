#include <3ds.h>
#include <stdio.h>
#include "sound.h"
#include "sfx_index.h"
#include "../build/hermit_sfx.h"
extern FILE *hermit_audio_file(void);
static ndspWaveBuf waves[S_COUNT];
static bool ready;
// Leave the original cues on their own channels. Orb tails can overlap,
// even when three identical lightning samples are started in succession.
enum { CHANNELS=23, FIRST_ORB=S_OBTAIN };
static ndspWaveBuf voices[CHANNELS-FIRST_ORB];
static unsigned voice;
#include "ima.h"
enum { MUSIC=23, QUEUE=4, BLOCKS=3, SAMPLES=2041*BLOCKS };
static FILE *song;
static char songBuffer[12288];
static int current=-1,failed=-1,head;
static long bookmark[5]; // Title and act themes resume after a visit or encounter.
static float gain;
static ndspWaveBuf stream[QUEUE];
static s16 *musicPcm;
static void stop_song(void){
    if(song&&current>=0&&current<5){
        long pos=ftell(song);
        // Start near the currently audible block instead of skipping the prefetch.
        if(pos>=0)bookmark[current]=pos>QUEUE*BLOCKS*1024?pos-QUEUE*BLOCKS*1024:0;
    }
    ndspChnWaveBufClear(MUSIC);
    if(song)fclose(song);
    song=NULL;current=-1;head=0;gain=0;
}
static bool fill_music(ndspWaveBuf *buf){
    static u8 encoded[1024];
    s16 *dst=musicPcm+head*((SAMPLES+15)&~15);
    for(int b=0;b<BLOCKS;b++){
        if(fread(encoded,1,1024,song)!=1024){
            if(ferror(song)||fseek(song,0,SEEK_SET)||fread(encoded,1,1024,song)!=1024)return false;
        }
        if(!ima_decode(encoded,dst+2041*b))return false;
    }
    DSP_FlushDataCache(dst,SAMPLES*2);
    *buf=(ndspWaveBuf){.data_pcm16=dst,.nsamples=SAMPLES};
    ndspChnWaveBufAdd(MUSIC,buf);
    head=(head+1)%QUEUE;
    return true;
}
void music_update(int track,int level,bool dim){
    if(!ready||!musicPcm)return;
    // About +1.4 dB for music. Track 13 is the splash cue on the SFX slider.
    float base=track==13?.058f:.068f;
    float target=(track==current&&level)?level*base*(dim?(.026f/.058f):1.f):0;
    if(gain>target){gain-=.014f;if(gain<target)gain=target;}
    if(gain<target){gain+=.008f;if(gain>target)gain=target;}
    float mix[12]={gain,gain};ndspChnSetMix(MUSIC,mix);
    if(!gain&&(!level||track!=current)){
        if(song)stop_song();
        if(!level||track==failed)return;
        char path[48];snprintf(path,sizeof path,"romfs:/music/%d.ima",track);
        song=fopen(path,"rb");
        if(!song){failed=track;return;}
        setvbuf(song,songBuffer,_IOFBF,sizeof songBuffer);
        current=track;failed=-1;
        if(track>=0&&track<5&&bookmark[track]>0&&fseek(song,bookmark[track],SEEK_SET))rewind(song);
        for(int j=0;j<QUEUE;j++)stream[j]=(ndspWaveBuf){0};
    }
    if(song)for(int i=0;i<QUEUE;i++){
        int state=stream[head].status;
        if(state!=NDSP_WBUF_DONE&&state!=NDSP_WBUF_FREE)break;
        if(!fill_music(stream+head)){failed=current;stop_song();break;}
    }
}


static int fxVolume;
void sound_level(int volume){
    fxVolume=volume;
    for(int i=0;ready&&i<CHANNELS;i++){
        float level=(i==S_HOVER?.15f:i>S_CHEST?.40f:.57f)*volume/5;
        float mix[12]={level,level};ndspChnSetMix(i,mix);
    }
}
// Stream effects by offset. A voice may still point to a clip after its
// original channel is idle, so test every live NDSP reference before eviction.
enum { CLIP_LIMIT=1024*1024 };
static FILE *clips;
static unsigned stamp[S_COUNT],sequence,clipBytes;
static bool busy(const ndspWaveBuf *w){
    return w->status!=NDSP_WBUF_FREE&&w->status!=NDSP_WBUF_DONE;
}
static bool in_flight(int id){
    if(busy(waves+id))return true;
    for(unsigned j=0;j<CHANNELS-FIRST_ORB;j++)
        if(voices[j].data_pcm16==waves[id].data_pcm16&&busy(voices+j))return true;
    return false;
}
static bool evict_clip(void){
    int victim=-1;
    for(int i=0;i<S_COUNT;i++)if(waves[i].nsamples&&!in_flight(i)&&
        (victim<0||sequence-stamp[i]>sequence-stamp[victim]))victim=i;
    if(victim<0)return false;
    clipBytes-=waves[victim].nsamples*2;
    linearFree(waves[victim].data_pcm16);
    waves[victim]=(ndspWaveBuf){0};
    return true;
}
static bool clip_ready(int id){
    stamp[id]=++sequence;
    if(waves[id].nsamples)return true;
    bool extra=id>=S_HM_GUN;
    FILE *src=extra?hermit_audio_file():clips;
    const u32 *index=extra?hmClipOffsets:clipOffsets;
    int k=extra?id-S_HM_GUN:id;
    u32 n=index[k+1]-index[k]-4,len;
    if(!src||fseek(src,index[k],SEEK_SET)||fread(&len,4,1,src)!=1||n!=len)return false;
    while(clipBytes+n>CLIP_LIMIT)if(!evict_clip())return false;
    s16 *pcm;
    while(!(pcm=linearAlloc(n)))if(!evict_clip())return false;
    if(fread(pcm,1,n,src)!=n){linearFree(pcm);return false;}
    DSP_FlushDataCache(pcm,n);
    waves[id]=(ndspWaveBuf){.data_pcm16=pcm,.nsamples=n/2};
    clipBytes+=n;
    return true;
}
void sounds_pause(bool paused){
    if(ready)for(int i=0;i<=MUSIC;i++)ndspChnSetPaused(i,paused);
}
void sounds_init(void){
    ready=R_SUCCEEDED(ndspInit());
    if(!ready)return;
    clips=fopen("romfs:/sfx.bin","rb");
    for(int i=0;i<CHANNELS;i++){
        ndspChnReset(i);
        ndspChnSetRate(i,22050);
        ndspChnSetFormat(i,NDSP_FORMAT_MONO_PCM16);

    }
    sound_level(4);
    if(ready){
        musicPcm=linearAlloc(QUEUE*((SAMPLES+15)&~15)*2);
        ndspChnReset(MUSIC);
        ndspChnSetRate(MUSIC,22050);
        ndspChnSetFormat(MUSIC,NDSP_FORMAT_MONO_PCM16);
    }
}
void sound(int id){
    if(!ready||!fxVolume||(unsigned)id>=S_COUNT||!clip_ready(id))return;
    ndspWaveBuf *w=waves+id;
    if(id>=FIRST_ORB){
        unsigned v=voice++%(CHANNELS-FIRST_ORB);
        ndspChnWaveBufClear(FIRST_ORB+v);
        voices[v]=*w;
        ndspChnWaveBufAdd(FIRST_ORB+v,&voices[v]);
        return;
    }
    if(ready&&w->nsamples&&(w->status==NDSP_WBUF_DONE||w->status==NDSP_WBUF_FREE))
        ndspChnWaveBufAdd(id,w);
}
void sounds_free(void){
    if(!ready)return;
    for(int i=0;i<CHANNELS;i++)ndspChnWaveBufClear(i);
    stop_song();ndspExit();
    if(clips)fclose(clips);
    if(musicPcm)linearFree(musicPcm);
    for(int i=0;i<S_COUNT;i++)if(waves[i].nsamples)linearFree(waves[i].data_pcm16);
}
