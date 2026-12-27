#pragma once
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <sys/stat.h>
#include "game.h"

#ifdef STEREO_CHECK
#define RUN_DIR "sdmc:/3ds/StS3D-Depth30"
#elif defined(OPEN_TEST)
#define RUN_DIR "sdmc:/3ds/StS3D-OpenTest"
#elif defined(WATCH_CHECK)
#define RUN_DIR "sdmc:/3ds/StS3D-WatchCheck"
#elif defined(ASC_CHECK)
#define RUN_DIR "sdmc:/3ds/StS3D-AscCheck"
#elif defined(RUN_CHECK) && !defined(FIELD_CHECK) && !defined(HERO_CHECK)
#define RUN_DIR "sdmc:/3ds/StS3D-Perf29b"
#elif defined(RUN_CHECK)
#define RUN_DIR "sdmc:/3ds/StS3D-RunCheck"
#elif defined(UPDATE_ONLY)
#define RUN_DIR "sdmc:/3ds/StS3D-Polish0922"
#elif defined(RIG_LAB)
#define RUN_DIR "sdmc:/3ds/StS3D-Hermit"
#else
#define RUN_DIR "sdmc:/3ds/StS3D-Hermit"
#endif
#define SAVE RUN_DIR "/run.dat"
static unsigned checksum(const Run *r,size_t len) {
    unsigned h=2166136261u;
    for(size_t i=0;i<len;i++) h=(h^((unsigned char*)r)[i])*16777619u;
    return h;
}
static bool validate_run(Run *r,size_t len){
    if(slot5_run(r)&&(r->draftTurn||r->silent||r->variant==1||r->modifiers||r->hWeapon>999||r->hUnlock>5))return false;
    if(!r->draftTurn&&r->addon&&!slot5_run(r))return false;
    if((unsigned)r->act>4||r->resumeLane>7||(r->secondBoss&&r->resumeLane))return false;
    if((r->modifiers&~VALID_RULES)||(!r->variant&&r->modifiers)||
       (r->challengeDay&&(r->variant!=1||(r->modifiers!=daily_mask(start_seed(r))&&r->modifiers!=previous_mask(start_seed(r),2)&&r->modifiers!=previous_mask(start_seed(r),3)))))return false;
    if((unsigned)r->difficulty>MAX_ASCENSION||(unsigned)r->variant>2||(unsigned)r->silent>3)return false;
    if(r->draftTurn<0||r->draftTurn>15||(r->draftTurn&&(!daily_has(r,MOD_DRAFT)&&!daily_has(r,MOD_SEALED)))||
       (daily_has(r,MOD_SEALED)&&r->draftTurn>11)||
       (r->extended&&r->capacity<r->deckN)||(!r->extended&&r->deckN>DECK_INLINE))return false;
    if(r->draftTurn){
        if(r->floor||r->act||r->resumeLane)return false;
        for(int j=0;j<r->draftTurn-1;j++){
            int id=r->draftPicks[j];
            if(daily_has(r,MOD_SEALED)){
                if((unsigned)id>=30)return false;
                for(int i=0;i<j;i++)if(id==r->draftPicks[i])return false;
            }else if(!colour_allowed(r,id)||CARDS[id].rarity>=R_STARTER)return false;
        }
    }
    bool atHeart=r->act==3&&r->floor==17&&r->version==ACT5&&!r->resumeLane&&
        (r->route&0x80000000u)&&r->bossWins>0&&
        (r->difficulty<MAX_ASCENSION||r->secondBoss);
    if(r->deckN<1 ||
       r->floor<0 || (!atHeart&&r->floor>=((r->route&0x80000000u)?(r->secondBoss?17:16):15)) || r->relicN<1 || r->relicN>MAX_RELICS || (unsigned)r->purges>999 ||
       r->hp<=0 || r->hp>r->maxhp)return false;
    for(int i=0;i<r->deckN;i++)if((slot5_card(DECK_OF(r)[i])&&!slot5_run(r))||(unsigned)DECK_OF(r)[i]>131071||(BASE(DECK_OF(r)[i])>=CARD_COUNT&&BASE(DECK_OF(r)[i])<C_APOTHEOSIS)||BASE(DECK_OF(r)[i])==G_SHIV||(BASE(DECK_OF(r)[i])>=W_BETA&&BASE(DECK_OF(r)[i])<K_CURSE_OF_THE_BELL)||BASE(DECK_OF(r)[i])>=S5_END||(LEVEL(DECK_OF(r)[i])>1&&BASE(DECK_OF(r)[i])!=C_SEARING_BLOW&&BASE(DECK_OF(r)[i])!=H_Strike_Hermit&&BASE(DECK_OF(r)[i])!=H_Defend_Hermit))return false;
    for(int i=0;i<r->relicN;i++)if((unsigned)r->relics[i]>=(slot5_run(r)?RELIC_COUNT:I_OldLocket))return false;
    for(int i=0;i<3;i++)if((unsigned)r->bottled[i]>r->deckN)return false;
    for(int i=0;i<5;i++)if((unsigned)*slot(r,i)>=(slot5_run(r)?P_END:P_Tonic))return false;
    if(len<offsetof(Run,version))r->fights=r->floor<3?r->floor:3;
    if(len==offsetof(Run,route)){ r->potions[0]=1; r->potions[1]=2; }
    if(r->secondBoss&&(r->difficulty!=MAX_ASCENSION||r->act!=3||(!atHeart&&r->floor!=16)||
        r->secondBoss<TIME_EATER||r->secondBoss>DONU||r->secondBoss==r->boss))return false;
    if(r->version&&r->version!=ACT5)return false;
    if(r->act!=0&&(r->act<2||r->act>4))return false;
    if(r->act==4&&(r->floor>=4||(r->seenEvents&ALL_KEYS)!=ALL_KEYS))return false;
    if(r->act>=2&&(r->version!=ACT5||!(r->route&0x80000000u)))return false;
    if(r->version==ACT5){
        if((r->act==4?r->boss!=HEART_BOSS:r->act==3?(r->boss<TIME_EATER||r->boss>DONU):r->act==2?(r->boss<CHAMP||r->boss>COLLECTOR):(r->boss!=4&&r->boss!=HEXA&&r->boss!=SLIME_BOSS))||(unsigned)r->eliteN>16||(unsigned)r->fights>16)return false;
        for(int j=0;j<16;j++)if(r->path[j]>=7||r->normal[j]<1||r->normal[j]>(r->act>=3?11:r->act==2?13:14)||r->elite[j]<1||r->elite[j]>3)return false;
    }
    return true;
}
static bool read_run(Run *r,const char *path) {
    FILE *f=fopen(path,"rb");
    if(!f)return false;
    unsigned hash;
    fseek(f,0,SEEK_END);
    size_t len=ftell(f)-sizeof hash;
    size_t gap=(MAX_RELICS-16)*sizeof(int);
    if(len!=sizeof *r && len!=offsetof(Run,v5mods) && len!=offsetof(Run,act) && len!=offsetof(Run,route)-gap && len!=offsetof(Run,fights)-gap &&
       len!=offsetof(Run,version)-gap && len!=offsetof(Run,purges)-gap){fclose(f);return false;}
    rewind(f); memset(r,0,sizeof *r);
    bool ok=fread(r,len,1,f)==1 && fread(&hash,sizeof hash,1,f)==1;
    fclose(f);
    if(!ok || hash!=checksum(r,len)||r->extended||r->capacity)return false;
    if(len<offsetof(Run,act)){
        unsigned char *tail=(unsigned char*)r+offsetof(Run,relicN);
        len+=gap;memmove(tail,tail-gap,len-offsetof(Run,relicN));memset(tail-gap,0,gap);
        if(r->relicN>16)return false;
    }
    return validate_run(r,len);
}
#include "pending_rewards.h"
#include "save_slots.inc"
