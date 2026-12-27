#ifndef UI_TEST
#include <3ds.h>
#include <citro2d.h>
#endif
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "images.h"
#include "pending_rewards.h"
#ifndef UI_TEST
#include "save.h"
#endif
#include "glyphs.h"
#include "sound.h"
#include <math.h>
// Use one raw Circle Pad sample for both edges and holds. The digital
// diagonal bits can arrive on different frames during a single tilt.
static u32 circleHeld,verticalCandidate;
static u32 circle_press(int x,int y){
    u32 old=circleHeld,next=0;
    int ax=abs(x),ay=abs(y),threshold=old?30:44;
    if(ax*ax+ay*ay>=threshold*threshold){
        bool horizontal=old&(KEY_DLEFT|KEY_DRIGHT);
        bool vertical=old&(KEY_DUP|KEY_DDOWN);
        // +/-18 degrees from vertical to enter, +/-24 degrees to stay.
        // Require a more deliberate turn when already moving horizontally.
        if(horizontal?ay>=5*ax:vertical?ay*4>=9*ax:ay>=3*ax)
            next=y>0?KEY_DUP:KEY_DDOWN;
        else next=x>0?KEY_DRIGHT:KEY_DLEFT;
    }
    // Ignore a single stray vertical sample as the thumb starts or releases.
    if((next&(KEY_DUP|KEY_DDOWN))&&next!=old&&next!=verticalCandidate){
        verticalCandidate=next;
        return 0;
    }
    verticalCandidate=0;
    circleHeld=next;
    return next&~old;
}
static u32 directions(u32 keys){
    keys&=~(KEY_CPAD_LEFT|KEY_CPAD_RIGHT|KEY_CPAD_UP|KEY_CPAD_DOWN);
    if(keys&KEY_CSTICK_LEFT)keys|=KEY_DLEFT;
    else if(keys&KEY_CSTICK_RIGHT)keys|=KEY_DRIGHT;
    else if(keys&KEY_CSTICK_UP)keys|=KEY_DUP;
    else if(keys&KEY_CSTICK_DOWN)keys|=KEY_DDOWN;
    return keys;
}
static u32 held_directions(void){return directions(hidKeysHeld())|circleHeld;}
static bool resume, saved, shop, previewMap, pauseMap;
static unsigned tick,startupMs;
static int tempo=1,volume=4,musicVolume=3;
#include "languages.h"
static int uiLang;
#include "community_text.h"
#include "slot5_strings.h"
#include "translate.inc"
#include "scene_text.h"
static const char *scene_line(int index){
    if(!uiLang)return sceneRu[index];
    char key[20];snprintf(key,sizeof key,"!scene%d",index);
    const char *line=tr(key);
    return line==key?sceneRu[index]:line;
}
static bool swapXY,reverseLR,wideBattle;
static bool softFx=false,shake=true,cardMotion=true;
static int duration(int frames){return tempo==1?frames:tempo==0?(frames*5+3)/4:(frames*2+2)/3;}

static int pulse,fxTime,fxSpan,fxStep;
static int foe_x(int i);
static bool regrowing(const Enemy*);
static bool deckOpen;
static int deckIndex;

/* ================= Состояние ================= */
typedef enum { ST_TITLE, ST_MAP, ST_BATTLE, ST_REWARD, ST_CHEST, ST_CAMP, ST_EVENT, ST_MERCHANT, ST_OVER, ST_DRAFT, ST_SPIRE } State;
typedef enum { N_FIGHT, N_ELITE, N_REST, N_TREASURE, N_BOSS, N_SHOP, N_EVENT } Node;
static const char *NODE_NAME[] = {"Бой", "Элита", "Отдых", "Сокровище", "Босс", "Торговец", "Событие"};


static State st;
static Run run;
static bool keys_enabled(void);
static void spire_start(void);
static Battle bt;
static RoomType room;
#include "dimension.h"
static bool dim2DS;
static int dimPulse,dimPulseId;
// Keep the base game's translation keys for existing non-Russian language packs.
#if defined(UPDATE_ONLY) || __has_include("../build/relic_lore.h")
#include "../build/relic_lore.h"
#define HAVE_RELIC_LORE 1
_Static_assert(sizeof ruRelicNames/sizeof *ruRelicNames==I_DimensionalCoin,"relic names");
_Static_assert(sizeof ruRelicEffects/sizeof *ruRelicEffects==I_DimensionalCoin,"relic descriptions");
_Static_assert(sizeof relicStories/sizeof *relicStories==LANG_COUNT*I_DimensionalCoin,"relic stories");
#endif
#include "../build/hermit_items.h"
static const char *hm_potion_name(int id){
    return id>=P_Tonic?hermitPotionText[!!uiLang][id-P_Tonic][0]:POTIONS[id].name;
}
static const char *hm_potion_desc(int id){
    return id>=P_Tonic?hermitPotionText[!!uiLang][id-P_Tonic][1]:POTIONS[id].desc;
}
static const char *relic_name(int id){
    if(id>=I_OldLocket)return hermitRelicText[!!uiLang][id-I_OldLocket][0];
#ifdef HAVE_RELIC_LORE
    if(!uiLang&&(unsigned)id<I_DimensionalCoin)return ruRelicNames[id];
#endif
    return RELICS[id].name;
}
static const char *relic_desc(int id){
    if(id>=I_OldLocket)return hermitRelicText[!!uiLang][id-I_OldLocket][1];
#ifdef HAVE_RELIC_LORE
    if(!uiLang&&(unsigned)id<I_DimensionalCoin)return ruRelicEffects[id];
#endif
    if(id==I_DimensionalDevice&&dim2DS)
        return "Раз за бой в свой ход наклоните консоль вбок на 45 градусов на полсекунды, чтобы получить 5 Защиты.";
    return RELICS[id].desc;
}
static int dim_charge(int id){
    if(id==I_DimensionalDevice)return room==ROOM_ARENA?DIM_ARENA_BLOCK:DIM_BLOCK;
    if(id==I_DimensionalRest)return room==ROOM_ARENA?DIM_ARENA_HEAL:DIM_HEAL;
    return id==I_DimensionalCoin?DIM_PAID:0;
}
static Node choice[7]; static int choiceN, mapSel;
static int sel, target;                       /* выбранная карта в руке, цель */
static bool rewardCompare,unclaimed;
static void reopen_loot(void);
static void reopen_shop(void);
static bool snapshot_shop(PendingRewards *m,bool onRug);
static PendingRewards pendingRewards;
static bool snapshot_loot(PendingRewards *m);
static bool save_map_checkpoint(void){
#if defined(UI_TEST) && !defined(CAMPAIGN_TEST)
    return !unclaimed||valid_rewards(&run,&pendingRewards);
#else
    return save_checkpoint(&run,unclaimed?&pendingRewards:NULL);
#endif
}
static int reward[REWARD_SLOTS],rewardSel,rewardGold;
enum { MASTER, DRAW_PILE, DISCARD_PILE, BURNT_PILE, LIBRARY, SMITH, PURGE, CHANGE, BOOKS, MIRROR_POOL, WING_POOL, OFFER_FIRE, COPY_CARD, BOTTLE, CAGE, ASTRO };
static Shop merchant;
static void begin_shop(void);
static void begin_loot(RoomType type);
static void chest_loot(void);
static void obtain_fx(int id);
static bool won;
static char msg[192];

/* ================= Рисование ================= */

#define WHITE 0xfff3d6
#define AMBER 0xffcd66
#define ICE 0x86e3ff
static u32 hex(u32 c){return C2D_Color32(c>>16,(c>>8)&255,c&255,255);}
static bool in(touchPosition p,int x,int y,int w,int h){return p.px>=x&&p.px<x+w&&p.py>=y&&p.py<y+h;}
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
static float ease(float a,float b){return fabsf(b-a)<.35f?b:a+(b-a)*.27f;}
static int letter(const char **s){
    unsigned v=(unsigned char)*(*s)++;
    if(v>=192){
        int n=v>=240?3:v>=224?2:1;
        v&=127>>(n+1);
        while(n-- && **s)v=v*64+(*(*s)++&63);
    }
    int idx=character_cell(v);
    return idx<0?'?'-32:idx;
}
static float measure(const char *s,float size,bool word){
    if(!word)s=tr(s);
    float w=0;
    while(*s&&(!word||*s!=' '))w+=advances[letter(&s)]*size/25;
    return w;
}
// Use one layout pass for measuring and painting, including changed values.
static int value_lines(float x,float y,float size,u32 color,float wrap,const char *s,bool draw,const char *before){
    s=tr(s);
    float pen=x,k=size/25;
    int count=1;
    bool changed=false;
    while(*s){
        if(before&&*s>='0'&&*s<='9'){
            while(*before&&(*before<'0'||*before>'9'))before++;
            changed=atoi(before)!=atoi(s);
            while(*before>='0'&&*before<='9')before++;
            while(*s>='0'&&*s<='9'){
                int digit=letter(&s);
                if(draw)glyph(digit,roundf(pen-3*k),roundf(y-4*k),k,changed?0xaaff61:color);
                pen+=advances[digit]*k;
            }
            continue;
        }
        int i=letter(&s);
        if(i&&wrap&&pen>x&&pen+advances[i]*k>x+wrap){y+=size+2;pen=x;count++;}
        if(!i&&wrap&&pen+advances[0]*k+measure(s,size,true)>x+wrap){
            y+=size+2;pen=x;count++;continue;
        }
        if(i&&draw)glyph(i,roundf(pen-3*k),roundf(y-4*k),k,color);
        pen+=advances[i]*k;
    }
    return count;
}
static int lines(float x,float y,float size,u32 color,float wrap,const char *s,bool draw){
    return value_lines(x,y,size,color,wrap,s,draw,NULL);
}
static void text(float x,float y,float scale,u32 c,float wrap,const char *fmt,...){
    char tmp[256];va_list ap;va_start(ap,fmt);ui_format(tmp,sizeof tmp,fmt,ap);va_end(ap);
    lines(x,y,scale*28,c,wrap,tmp,true);
}
static void center(float x,float y,float size,u32 c,const char *fmt,...){
    char tmp[180];va_list ap;va_start(ap,fmt);ui_format(tmp,sizeof tmp,fmt,ap);va_end(ap);
    lines(x-measure(tmp,size,false)/2,y,size,c,0,tmp,true);
}
static void panel(float x,float y,float w,float h){
    const float d=11;
    float xs[]={x,x+d,x+w-d,x+w},ys[]={y,y+d,y+h-d,y+h};
    for(int j=0;j<3;j++)for(int i=0;i<3;i++)
        art(RIM0+j*3+i,xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j]);
}
static void tooltip(float x,float y,float w,float h){
    float cap=fminf(roundf(w*.10f),h*.42f);
    art(UI_TIP_Top,x,y,w,cap);
    art(UI_TIP_Mid,x,y+cap,w,h-2*cap);
    art(UI_TIP_Bot,x,y+h-cap,w,cap);
}
static void key_hint(int x,int y,int width,int size,u32 color,const char *src){
    const char *s=tr(src);
    if(s[0]&&s[1]==' '&&strchr("ABXYLR",s[0])){s++;while(*s==' ')s++;}
    while(size>9&&measure(s,size,false)>width-22)size--;
    int left=x-(int)(measure(s,size,false)+20)/2;
    const char *keys="ABXYLR";
    const char *key=strchr(keys,src[0]);
    if(key)art(PAD_A+(key-keys),left,y-1,16,16);
    lines(left+20,y,size,color,0,s,true);
}
static void page_keys(int x,int y,int span){
    art(PAD_LB,x-span-8,y,16,16);art(PAD_RB,x+span-8,y,16,16);
}
// The fixed cyan frame comes on immediately. A second, faint copy expands
// OVER that frame, under the lettering. Its corners move with the long edges.
// Reference: 04:21 in the controller recording and 06:39 in the slower one.
static unsigned turnStart,turnLast;
static void turn_button(bool ready,bool locked){
    const float cx=260,cy=214,w=116,h=55;
    art(ready?TURN_LIT:TURN_IDLE,cx-w/2,cy-h/2,w,h);
    if(ready&&!softFx){
        if(tick-turnLast>1)turnStart=tick;
        turnLast=tick;
        unsigned elapsed=tick-turnStart;
        // One pair of flushes for the entire pass, including overlapping pulses.
        additive_blend(true);
        for(unsigned age=elapsed%72;age<=elapsed&&age<120;age+=72){
            float t=age/120.f,fade=t*t*t*(10+t*(6*t-15));
            float alpha=.20f*(1-fade);
            if(alpha<1.f/255)continue;
            float width=w*(1+fade),height=h*(1+fade);
            paint(TURN_LIT,cx-width/2,cy-height/2,width,height,0,0xffffff,alpha);
        }
        additive_blend(false);
    }else turnLast=tick-2;

    const char *s=tr(swapXY?"Y   Конец хода":"X   Конец хода");
    if((*s=='X'||*s=='Y')&&s[1]==' '){s++;while(*s==' ')s++;}
    float size=15;
    while(size>10&&measure(s,size,false)>63)size--;
    if(locked){
        center(cx,cy-roundf(size/2)-1,size,0x8c9eab,"%s",s);
        return;
    }
    art(swapXY?PAD_Y:PAD_X,roundf(cx-(measure(s,size,false)+19)/2),cy-8,16,16);
    center(cx+9.5f,cy-roundf(size/2)-1,size,ready?0xffdf73:0xfff5df,"%s",s);
}
static void button(float x,float y,float w,float h,const char *s,bool hl){
    s=tr(s);
    // Keep the two bevels at their native aspect ratio.
    float bh=fminf(h-4,w<70?22:29),by=roundf(y+(h-bh)/2),cap=roundf(bh/2);
    int base=hl?ENABLED0:DISABLED0;
    u32 color=hl?0x8fffff:0xc1e1ed;
    bool back=s[0]=='B'&&s[1]==' '&&w<=150&&x<24;
    bool accept=s[0]=='A'&&s[1]==' '&&w>=120&&x+w>=305;
    if(back){
        art(UI_BACK,0,by,x+w,bh);w-=9;
    }else{
        if(accept){base=UI_ACCEPT0;w=320-x;cap=16;color=hl?0xffffff:0x787878;}
        paint(base,x,by,cap,bh,0,color,1);
        paint(base+1,x+cap,by,w-cap*2,bh,0,color,1);
        paint(base+2,x+w-cap,by,cap,bh,0,color,1);
    }
    if((s[0]=='L'||s[0]=='R')&&!s[1]){
        art(s[0]=='L'?PAD_LB:PAD_RB,x+w/2-9,by+(bh-18)/2,18,18);return;
    }
    if((s[0]=='L'||s[0]=='R')&&s[1]==' '&&(strchr(s,'<')||strchr(s,'>'))){
        art(s[0]=='L'?PAD_LB:PAD_RB,x+w/2-10,by+(bh-20)/2,20,20);return;
    }
    if(!strncmp(s,"L R ",4)){
        s+=4;while(*s==' ')s++;
        page_keys(x+w/2,by+(bh-16)/2,29);
        float fs=12;while(fs>8&&measure(s,fs,false)>41)fs--;
        center(x+w/2,by+(bh-fs)/2-1,fs,WHITE,"%s",s);return;
    }
    int key=-1;
    if(*s&&s[1]==' '&&strchr("ABXYLR",*s)){
        const char*keys="ABXYLR";key=PAD_A+(strchr(keys,*s)-keys);
        s++;while(*s==' ')s++;
    }
    float size=15,pad=key<0?0:19;
    while(size>10&&measure(s,size,false)+pad>w-cap*1.55f)size--;
    float cx=x+w/2;
    if(key>=0)art(key,roundf(cx-(measure(s,size,false)+pad)/2),by+roundf((bh-16)/2),16,16);
    center(cx+pad/2,by+roundf((bh-size)/2)-1,size,hl?WHITE:0xe8edf1,"%s",s);
}
// Compose a button from the existing translated label, even on 1.0.1 RomFS.
static void keyed_button(int x,int y,int w,int h,char key,const char *label,bool hl){
    char caption[176];
    snprintf(caption,sizeof caption,"%c  %s",key,tr(label));
    button(x,y,w,h,caption,hl);
}
static int campSel,campAction;
static bool campSpent,campReward;
static unsigned campEnd;
static void open_browser(int kind);
static int relic_art(int id);
static int bottle_art(int id){return id>=P_Tonic?HM_TONIC+id-P_Tonic:id>=P_BottledMiracle?WP0+id-P_BottledMiracle:ELIXIR0+id-1;}
static int *potion_slot(int i){return slot(&run,i);}
static int scene_bg(void){return run.act==4?ENDING_BG:run.act==3?BEYOND_BG:run.act==2?CITY_BG:DUNGEON;}
#include "depth_sizes.h"
// Static views keep the flattened scene. Live rooms share a rear/actor/front pass.
// Positive parallax recedes into the panel. Overscan only the rear plate
// so the extreme slider positions never expose a strip of clear color.
static void backdrop(int id){
    float pad=4*stereo_strength();
    scene_depth(3.8f);
    art(id,-pad,0,400+2*pad,240);
    scene_depth(1.45f);
}
static void room_rear(bool court){
    int id=court?REAR_COURT:run.act==4?ENDING_BG:run.act==3?REAR_BEYOND:
           run.act==2?REAR_CITY:REAR_DUNGEON;
    backdrop(id);
}
static void room_front(void){
    scene_depth(0);
    if(run.act==4)return;
    int id=run.act==3?FRONT_BEYOND:run.act==2?FRONT_CITY:FRONT_BOTTOM;
    int height=id==FRONT_BEYOND?FRONT_BEYOND_H:id==FRONT_CITY?FRONT_CITY_H:FRONT_BOTTOM_H;
    art(id,0,240-height,400,height);
}
// Persistent counters live on Run. Per-turn counters come from the active combat only.
static int relic_counter(int id){
    if(id>=I_DimensionalCoin)return -1;
    int value=run.count[id];
    switch(id){
    case I_NeowsLament:case I_WingBoots:return 3-value;
    case I_DuVuDoll:return curse_count(&run);
    case I_Omamori:case I_Matryoshka:return 2-value;
    case I_Girya:case I_Sundial:case I_HappyFlower:case I_IncenseBurner:
    case I_PenNib:case I_InkBottle:case I_Nunchaku:case I_TinyChest:
    case I_Inserter:case I_Circlet:return value;
    default:break;
    }
    if(st!=ST_BATTLE)return -1;
    switch(id){
    case I_Kunai:case I_Shuriken:case I_OrnamentalFan:return bt.attacks%3;
    case I_LetterOpener:return bt.skills%3;
    case I_VelvetChoker:case I_Pocketwatch:return bt.cardsThisTurn;
    case I_StoneCalendar:return bt.turn<=7?bt.turn:-1;
    case I_CaptainsWheel:return bt.turn<=3?bt.turn:-1;
    default:return -1;
    }
}
static void relic_badge(int id,int x,int y,int size){
    int v=relic_counter(id);
    if(v<0)return;
    char digits[12];snprintf(digits,sizeof digits,"%d",v);
    int left=x-1-(int)ceilf(measure(digits,size,false));
    // Four one-pixel offsets keep the relic visible between the digits.
    lines(left-1,y,size,0,0,digits,true);
    lines(left+1,y,size,0,0,digits,true);
    lines(left,y-1,size,0,0,digits,true);
    lines(left,y+1,size,0,0,digits,true);
    lines(left,y,size,v?0xffffff:ICE,0,digits,true);
}
#include "gain_fx.inc"
static void header(void){
    scene_depth(0);
    paint(SLATE,0,0,400,24,0,0xffffff,.94);
    box(0,23,400,1,0xb4a890,.45);
    float flashHP=hpFlash?hpFlash/(float)hpDuration:0;
    if(hpFlash){
        if(!softFx)flashHP=sqrtf(flashHP)*(.58f+.42f*cosf(12.56637f*flashHP));
        paint(GLOW,-6,-16,104,56,0,hpTint,.7f*flashHP);
    }
    art(HEART,7,3,19,18);
    if(hpFlash)paint(HEART,7,3,19,18,0,hpTint,.55f*flashHP);
    text(30,4,.55,flashHP>.3f?hpTint:WHITE,0,"%d/%d",header_hp(),run.maxhp);
    art(GOLD,88,3,18,18);text(110,4,.55,AMBER,0,"%d",shown_gold());
    for(int i=0;i<slots(&run);i++){
        int p=*potion_slot(i),w=slots(&run)>3?16:21;
        art(p&&!arriving(GAIN_BOTTLE,i)?bottle_art(p):EMPTY_SLOT,144+i*w,(24-w)/2,w,w);
    }
    art(FLOOR,226,3,19,18);text(247,4,.55,WHITE,0,"%d",floor_number(&run));
    art(DECK,275,2,22,20);text(301,4,.55,WHITE,0,"%d",run.deckN);
    if(keys_enabled())art(KEYART_slots,322,2,20,20);
    for(int j=0;j<3;j++)if(keys_enabled()&&(run.seenEvents&(RUBY<<j)))art(KEYART_red+j,322,2,20,20);
    if(st==ST_BATTLE)text(344,5,.46,WHITE,0,"Ход %d",bt.turn);
    else text(344,5,.46,WHITE,0,run.act==4?"Акт IV":run.act==3?"Акт III":run.act==2?"Акт II":"Акт I");
    for(int i=0;i<run.relicN&&i<(st==ST_BATTLE&&bt.eN&&bt.e[0].kind==COLLECTOR?12:17);i++){
        if(arriving(GAIN_ITEM,i))continue;
        int id=run.relics[i],x=4+i*23;
        float glow=dimPulse&&dimPulseId==id?sinf(dimPulse*(3.141593f/43)):st==ST_BATTLE?sinf(bt.relicGlow[id]*(3.141593f/43)):0;
        if(glow>0){
            scene_depth(-1.05f*glow);
            paint(GLOW,x-16,9,53,53,0,0xffb326,glow);
            paint(relic_art(id),x-4*glow,25-4*glow,21+8*glow,21+8*glow,0,0xffffff,1);
        }else if(id>=I_DimensionalCoin&&(run.dimFlags&dim_charge(id)))
            paint(relic_art(id),x,25,21,21,0,0xa5acb0,.62f);
        else art(relic_art(id),x,25,21,21);
        relic_badge(id,x+22,37,11);
        if(glow>0)scene_depth(0);
    }
}
static int mode,item,flash,fail,flight,played,damage[MAX_ENEMIES+1],impact;
static float handX[10],handY[10],handTilt[10],handScale[10],panelH,flyX,flyY;
static bool aiming,cardReady,endWarning;
// Confirmed user input is independent of the combat engine's replay stack.
typedef struct { int slot,id,foe; } PlayIntent;
static PlayIntent intents[3];
static int intentN;
static int queued_at(int slot){
    for(int j=0;j<intentN;j++)if(intents[j].slot==slot)return j+1;
    return 0;
}
// Manual navigation wraps. Automatic focus stays near the played card,
// preferring the next card to the right only when both are equally close.
static void focus_free_card(void){
    if(!queued_at(sel))return;
    for(int d=1;d<bt.handN;d++){
        if(sel+d<bt.handN&&!queued_at(sel+d)){sel+=d;return;}
        if(sel>=d&&!queued_at(sel-d)){sel-=d;return;}
    }
}
static int observedStance,observedMantra,stanceAt;
static int waveTimer,waveAge,orbWait,flaskSpan,splashTime,splashTarget;
// The last 12 animation ticks contain only the fading card, trail and numbers.
// A new play can replace the live hit list while this small copy finishes.
enum { FX_TAIL=12, FX_HITS=sizeof bt.hitCard/sizeof bt.hitCard[0] };
static struct {
    int left,span,step,wave,card,cost,count;
    bool burns;
    int targets[FX_HITS],cards[FX_HITS],loss[FX_HITS];
} cardTail;
typedef struct {
    int age,life,slot,kind,value;
    unsigned targets;
    bool evoke,channel,removed;
    int loss[MAX_ENEMIES];
} OrbFlash;
static OrbFlash flashes[6];
static int flashIndex;
static bool orb_busy(void){return bt.orbPhase||bt.channelLeft||orbWait;}
// A card stops being queued as soon as its animation STARTS. Keep the
// turn locked through the last impact, including automatic repeats.
static bool play_busy(void){
    return fxTime||flight||orb_busy()||pending_strikes(&bt)||bt.pick;
}
static touchPosition lastTouch;
static int dragStartY,dragSlot,dragId,dragTarget;
static unsigned aimSince;
// Keep the full card face on the touch screen.
static float drag_x(void){return clamp(lastTouch.px,35,285);}
static bool drag_live(void){
    return aiming&&lastTouch.py<100&&lastTouch.py+18<=dragStartY;
}
static void grab_card(int i,touchPosition tp){
    cardReady=false;aiming=true;
    dragSlot=sel=i;dragStartY=tp.py;lastTouch=tp;
    dragId=bt.hand[i];dragTarget=target;
}

static int relic_art(int id){return id>=I_OldLocket?HM_ITEM_Momento+id-I_OldLocket: id>=I_DimensionalCoin?DIM_COIN+id-I_DimensionalCoin:id>=I_CursedKey?EXTRA27_0+id-I_CursedKey:id>=I_PureWater?WI0+id-I_PureWater:id>=I_Omamori?UNLOCK_ITEM0+id-I_Omamori:id>I_Circlet?ALT_ITEM0+id-I_OddMushroom:ITEM0+id;}
static int chestSize,chestTime,chestRelic,chestGold;
static int inspectIndex,effectPage,effectPages=1,orbIndex;
static void orb_input(u32 k,touchPosition p);
static int enemyPhase,phaseTime,enemyIndex,hitIndex,actionMove,blocked;
static int phaseLength,poisonTime;
static Fighter previous[MAX_ENEMIES+1];

static void set_phase(int state,int frames){
    enemyPhase=state;phaseLength=phaseTime=duration(frames);
}
static char eventLine[128];

static Node alternative(int floor){
    unsigned x=(run.seed+floor*2654435761u);
    x=(x^(x>>16))*2246822519u;
    if(floor==2 || floor==10)return N_SHOP;
    if(floor==5 || floor==12)return N_ELITE;
    if(floor==8)return N_TREASURE;
    if(floor==14)return N_REST;
    return (Node[]){N_EVENT,N_REST,N_SHOP,floor>=4?N_ELITE:N_EVENT}[(x>>16)%4];
}


static float scrollY,goalY,speed;
static int dragStart,dragLast,pressNode,notice,stamp;
static bool dragging,moved;
// Two bits per floor. Bit 31 distinguishes new graphs from 0.2 saves.
static unsigned mix(unsigned a){
    a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;return a^(a>>16);
}
static unsigned roll_at(int f,int i){return mix(run.seed+f*0x9e3779b9u+i*0x85ebca6bu);}
static int last_floor(void){if(run.act==4)return 4;return (run.route&0x80000000u)?16:15;}
#include "routes.inc"
static int count_at(int f){
    if(run.act==4)return 1;
    if(run.version==ACT5){build_paths();return width[f];}
    if(!(run.route&0x80000000u))return f==1||f>=14?1:3;
    if(f==16)return 1;
    if(f==1)return 3;
    return 2+roll_at(f,8)%3;
}
static int visited(int f){if(run.version==ACT5)return run.path[f-1];return (run.route>>(2*(f-1)))&3;}
static bool linked(int f,int a,int b){
    int n=count_at(f),m=count_at(f+1);
    if(a<0||a>=n||b<0||b>=m)return false;
    if(run.act==4)return true;
    if(run.version==ACT5)return edges[f][a]&(1<<b);
    if(n==1||m==1)return true;
    if(run.route&0x80000000u){
        // Monotone walk through pairs of columns: no crossing, no orphan.
        int x=0,y=0;
        unsigned r=roll_at(f,9);
        if(r&0x80000000u){a=n-1-a;b=m-1-b;}
        while(1){
            if(x==a&&y==b)return true;
            if(x==n-1&&y==m-1)return false;
            int left=n-1-x,right=m-1-y;
            if(left>right)x++;
            else if(right>left)y++;
            else if(r&1){x++;y++;}
            else if(r&2)x++;
            else y++;
            r>>=2;
        }
    }
    return a==b || (abs(a-b)==1 && ((f+run.seed)%2 ? a==1 : b==1));
}
static bool available(int i){
    return !run.floor||daily_has(&run,DAILY_FLIGHT)||linked(run.floor,visited(run.floor),i)||(has_relic(&run,I_WingBoots)&&run.count[I_WingBoots]<3);
}
static Node rooms[17][7];
static int fireFloor,fireLane;
static bool fire_battle;
static bool burning(int f,int i){
    return keys_enabled()&&run.act!=4&&run.version==ACT5&&!(run.seenEvents&EMERALD)&&f==fireFloor&&i==fireLane;
}
static void generate_rooms(void){
    if(run.act==4)return;
    static bool valid;
    static unsigned seed,version,ascension;
    static bool onePath,hunterMap;
    bool single=daily_has(&run,MOD_SINGLE_PATH);
    bool hunter=daily_has(&run,MOD_HUNTER);
    if(valid&&hunterMap==hunter&&seed==run.seed&&version==run.version&&ascension==(run.seenEvents&ASCEND_ONE)&&onePath==single)return;
    hunterMap=hunter;onePath=single;
    ascension=run.seenEvents&ASCEND_ONE;
    version=run.version;
    seed=run.seed;valid=true;
    memset(rooms,0,sizeof rooms);
    int total=0;
    for(int f=1;f<=15;f++)if(f!=14)total+=count_at(f);
    // Match Exordium's base quotas. Place constrained rooms first.
    const int rates[]={12,8,5,22};
    const Node types[]={N_REST,N_ELITE,N_SHOP,N_EVENT};
    for(int t=0;t<4;t++){
        Node type=types[t];
        int count=type==N_ELITE&&hunter?(total*20+50)/100:type==N_ELITE&&ascension?(total*128+500)/1000:(total*rates[t]+50)/100;
        for(int k=0;k<count;k++){
            unsigned best=0;
            int row=0,col=0;
            for(int f=(t<2?6:2);f<=(t?14:13);f++){
                if(f==9)continue;
                for(int i=0;i<count_at(f);i++){
                    if(rooms[f][i]!=N_FIGHT)continue;
                    bool allowed=true;
                    for(int j=0;j<count_at(f);j++)if(rooms[f][j]==type){
                        for(int a=0;a<count_at(f-1);a++)
                            if(linked(f-1,a,i)&&linked(f-1,a,j))allowed=false;
                    }
                    if(type!=N_EVENT){
                        for(int a=0;a<count_at(f-1);a++)
                            if(rooms[f-1][a]==type&&linked(f-1,a,i))allowed=false;
                        for(int a=0;a<count_at(f+1);a++)
                            if(rooms[f+1][a]==type&&linked(f,i,a))allowed=false;
                    }
                    unsigned score=roll_at(f,100+t*80+k*(run.version==ACT5?7:4)+i);
                    if(allowed&&score>best){best=score;row=f;col=i;}
                }
            }
            if(!row)break;
            rooms[row][col]=type;
        }
    }
    fireFloor=fireLane=0;
    unsigned best=0;
    for(int f=6;f<=14;f++)for(int i=0;i<count_at(f);i++)if(rooms[f][i]==N_ELITE){
        unsigned score=roll_at(f,900+i);
        if(!fireFloor||score>best){fireFloor=f;fireLane=i;best=score;}
    }
}
static Node node(int f,int i){
    if(run.act==4)return (Node[]){N_REST,N_SHOP,N_ELITE,N_BOSS}[f-1];
    if(f==last_floor())return N_BOSS;
    if(f==last_floor()-1)return N_REST;
    if(f==1)return N_FIGHT;
    if(run.route&0x80000000u){
        if(f==9)return N_TREASURE;
        return rooms[f][i];
    }
    int lane=(i+run.seed+f)%3;
    if(lane==0)return N_FIGHT;
    if(lane==1)return alternative(f);
    Node other=f%4==0?N_TREASURE:f%3==0?N_REST:N_EVENT;
    if(other==alternative(f))return other==N_EVENT?N_REST:N_EVENT;
    return other;
}
static int nx(int f,int i){
    int n=count_at(f);
    if(run.act==4)return 160;
    // Reserve the outer paper edges for the torn margin and for the upper legend.
    if(run.version==ACT5&&f<16)return 160+29*(column[f][i]-3)+(int)(roll_at(f,i+20)%5)-2;
    if(n==1)return 160;
    int step=n==4?58:n==3?87:114;
    return 160+(2*i-n+1)*step/2+(int)(roll_at(f,i+20)%5)-2;
}
enum { STEP_Y=53, BOSS_SIZE=124, BOSS_GAP=38, CREST_Y=143 };
static int crest_scroll(void){
    int d=(last_floor()-1-run.floor)*STEP_Y+CREST_Y-360+BOSS_GAP;
    return d>0?d:0;
}
static int actTime,actLength;
static float act_progress(void){return actTime&&actLength?1-actTime/(float)actLength:1;}
static float opening_scroll(void){
    if(!actTime||st!=ST_MAP)return 0;
    float u=clamp((act_progress()-.34f)/.49f,0,1);
    // Ease away from the crest, and decelerate at the first playable row.
    return crest_scroll()*(1-u*u*(3-2*u));
}
static int ny(int f){
    return 360+(run.floor+1-f)*STEP_Y+(int)roundf(scrollY+opening_scroll())-(f==last_floor()?BOSS_GAP:0);
}
static int node_y(int f,int i){
    if(f==last_floor()||run.act==4)return ny(f);
    return ny(f)+(int)(roll_at(f,155+run.act*17+i)%17)-8;
}
// Permit the first row to reach the top of the touch area and the boss
// to reach the stylus too. Keep the original overview for the act intro.
static int map_bottom(void){return -run.floor*STEP_Y-68;}
static int map_top(void){return (last_floor()-1-run.floor)*STEP_Y+BOSS_GAP-24;}
static float map_limit(float y){return clamp(y,map_bottom(),fmaxf(0,map_top()));}
#include "ink.inc"
static void act_begin(void){
    ink_reset();
    actTime=actLength=duration(st==ST_MAP?218:162);
    notice=0;msg[0]=0;
    sound(S_MAP_OPEN);
}
static void act_caption(const char *s,int y,float size,u32 color,float alpha){
    s=tr(s);
    float k=size/25,px=200-measure(s,size,false)/2;
    while(*s){
        int i=letter(&s);
        if(i)glyph_rot(i,roundf(px-3*k),roundf(y-4*k),k,color,0,alpha);
        px+=advances[i]*k;
    }
}
static void act_banner(bool top){
    float t=act_progress();
    float a=clamp(fminf(t*7,(1-t)*6),0,1);
    if(!top||a<=0)return;
    int y=st==ST_MAP?90:88;
    paint(GLOW,12,y-66,376,142,0,0x100d14,.74f*a);
    act_caption(run.act==4?"Акт IV":run.act==3?"Акт III":run.act==2?"Акт II":"Акт I",y-32,16,ICE,a);
    act_caption(run.act==4?"Финал":run.act==3?"Запределье":run.act==2?"Город":"Эксордиум",y-15,32,AMBER,a);
    if(!softFx)for(int j=0;j<15;j++){
        float u=fmodf(t*1.46f+j*.153f,1);
        paint(GLOW,25+(j*97)%344+6*sinf(5*u),170-108*u,8,8,0,0xffb843,.57f*a*sinf(u*3.14159f));
    }
}
// Only replace the extension of the pre-room checkpoint. Never serialize a
// half-played hand, shop inventory or a partially collected reward list.
static bool dim_checkpoint(void){
#ifdef UI_TEST
    return true;
#else
    Run base={0};
    PendingRewards receipt={0};
    if(!saved||!load_checkpoint(&base,&receipt))return false;
    bool store=receipt.tag==STORE_TAG&&base.floor==run.floor;
    bool match=base.seed==run.seed&&base.act==run.act&&hero_id(&base)==hero_id(&run)&&
        (store||(base.resumeLane==(unsigned)mapSel+1&&base.floor+1==run.floor)||
         (run.secondBoss&&base.secondBoss==run.secondBoss&&base.floor==run.floor));
    if(match){
        base.dimReward=run.dimReward;base.coinBefore=run.coinBefore;
        // Revisited stores resume from a post-purchase balance, not from the
        // pre-room balance. Commit any newly settled credit exactly once.
        if(store&&(run.dimFlags&DIM_PAID)&&!(base.dimFlags&DIM_PAID))gain_gold(&base,25);
        base.dimFlags=run.dimFlags;
        match=save_checkpoint(&base,store?&receipt:NULL);
    }
    deck_release(&base);
    return match;
#endif
}
static void map_view_init(void){
    dragging=false;speed=goalY=stamp=0;pressNode=-1;
    scrollY=run.floor?-STEP_Y:0;
    if(run.route&0x80000000u)generate_rooms();
    choiceN=count_at(run.floor+1);
    for(int i=0;i<choiceN;i++)choice[i]=node(run.floor+1,i);
    mapSel=choiceN==1?0:1;
    if(!available(mapSel)){
        mapSel=0;
        while(mapSel<choiceN-1&&!available(mapSel))mapSel++;
    }
}
static void open_map_checkpoint(bool restoring){
    // Keep the exact offers, selections and sold flags with the corresponding
    // inventory. Entering the next node saves a new checkpoint without them.
    bool store=st==ST_MERCHANT||(st==ST_REWARD&&shop);
    unclaimed=restoring?valid_rewards(&run,&pendingRewards):
        store?snapshot_shop(&pendingRewards,st==ST_REWARD):st==ST_REWARD&&snapshot_loot(&pendingRewards);
    if(!unclaimed)pendingRewards=(PendingRewards){0};
    if(!run.resumeLane&&pendingRewards.tag!=STORE_TAG)dim_clear_room(&run);
    campSpent=campReward=false;st=ST_MAP;mode=0;shop=false;previewMap=false;
    map_view_init();notice=msg[0]?170:0;
    // A pre-entry checkpoint stays on disk until the next safe boundary.
    if(restoring)saved=true;
    else if(!run.resumeLane)saved=save_map_checkpoint();
}
static void enter_map(void){open_map_checkpoint(false);}
static int intro,outro,healShown,energyPulse;
// Angles in sixtieths of a degree. Change speeds without changing the
// current phase on the frame that spends or restores the last energy.
static int energyAngle[3];
static void advance_energy(void){
    static const int speed[2][3]={{8,5,72},{40,20,360}};
    for(int i=0;i<3;i++){
        energyAngle[i]+=speed[bt.energy>0][i];
        if(energyAngle[i]>=360*60)energyAngle[i]-=360*60;
    }
}
static void attach_card_animation(void);
static void reset_notices(void);
static void start_battle(RoomType r) {
    observedStance=observedMantra=0;intentN=0;cardReady=endWarning=false;splashTime=orbWait=waveTimer=waveAge=flashIndex=0;memset(flashes,0,sizeof flashes);
    intro=duration(96);outro=healShown=energyPulse=0;reset_notices();
    memset(energyAngle,0,sizeof energyAngle);
    sound(r==ROOM_BOSS?(run.act==4?S_PULSE:S_BOSS):S_FIGHT);
    room = r; st = ST_BATTLE; sel = 0; target = 0;
    enemyPhase=phaseTime=blocked=fxTime=cardTail.left=0;
    mode=impact=fail=flight=pulse=flash=0;aiming=false;panelH=49;
    for(int i=0;i<10;i++){handX[i]=-38;handY[i]=185;handTilt[i]=-.28f;handScale[i]=.72f;}
    if(r==ROOM_BOSS&&run.secondBoss)srand(mix(run.seed^run.route^(run.secondBoss*0x9039u)));
    free(bt.piles);bt.piles=NULL;
    battle_start(&bt, &run, r);bt.paced=true;attach_card_animation();sel=bt.handN/2;
    fire_battle=r==ROOM_ELITE&&burning(run.floor,mapSel);
    if(fire_battle)for(int i=0;i<bt.eN;i++){
        Enemy*e=bt.e+i;
        int tier=run.act?run.act:1;
        switch(roll_at(run.floor,923)%4){
        case 0:e->f.str+=tier+1;break;
        case 1:e->f.hp=e->f.maxhp=e->f.maxhp*5/4;break;
        case 2:e->metal+=tier*2;break;
        case 3:e->regen+=tier*2+1;break;
        }
    }
}

static void begin_event(bool intro);
static void take_node(Node n) {
    unclaimed=false;pendingRewards=(PendingRewards){0};
    if(run.floor&&!daily_has(&run,DAILY_FLIGHT)&&has_relic(&run,I_WingBoots)&&!linked(run.floor,visited(run.floor),mapSel))run.count[I_WingBoots]++;

    if(run.version==ACT5){
        run.path[run.floor]=mapSel;
        run.route=0x80000000u|(mix(run.route^((mapSel+1)*0xab9fu))>>1);
        if(n==N_EVENT){
            run.mysteries++;
            if(has_relic(&run,I_SsserpentHead))gain_gold(&run,50);
            n=resolve_unknown();
        }
        run.lastShop=n==N_SHOP;
    }else run.route|=(unsigned)mapSel<<(run.floor*2);
    srand(run.seed ^ ((run.floor+1)*2654435761u) ^ (n*1009u) ^ (mapSel*0x8ba9u));
    if(has_relic(&run,I_MawBank)&&!run.count[I_MawBank])gain_gold(&run,12);
    if(daily_has(&run,DAILY_TERMINAL)&&run.maxhp>1){
        run.maxhp--;if(run.hp>run.maxhp)run.hp=run.maxhp;
    }
    run.floor++; msg[0] = 0;
    switch (n) {
    case N_FIGHT: start_battle(ROOM_NORMAL); return;
    case N_ELITE: start_battle(ROOM_ELITE);  return;
    case N_BOSS:  start_battle(ROOM_BOSS);   return;
    case N_SHOP:begin_shop();st=ST_MERCHANT;shop=false;return;
    case N_EVENT:begin_event(false);return;
    case N_REST:
        if(has_relic(&run,I_EternalFeather)){heal_run(&run,3*(run.deckN/5));}
        if(has_relic(&run,I_AncientTeaSet))run.count[I_AncientTeaSet]=1;
        st=ST_CAMP;campSel=0;campAction=-1;campSpent=campReward=false;msg[0]=0;return;
    case N_TREASURE:
        st=ST_CHEST;chestTime=-1;chestRelic=chest_roll(&run,&chestGold,&chestSize);

        return;
    }
    enter_map();
}


static int node_hit(int x,int y){
    if(y<22||y>=202)return -1;
    int best=-1,distance=10000;
    for(int i=0;i<choiceN;i++)if(available(i)){
        int dx=x-nx(run.floor+1,i),dy=y+240-node_y(run.floor+1,i);
        bool boss=choice[i]==N_BOSS;
        if(abs(dx)>(boss?58:run.version==ACT5?18:26)||abs(dy)>(boss?58:23))continue;
        int d=dx*dx+dy*dy;
        if(d<distance){best=i;distance=d;}
    }
    return best;
}
static void map_items(u32 k,touchPosition p);
static void open_items(void);
static void map_update(u32 k,touchPosition tp){
    if(!mode&&!stamp&&!dragging&&ink_input(k,tp))return;
    if(mode==2){map_items(k,tp);return;}
    if(unclaimed&&!drawing&&!stamp&&!dragging&&((k&KEY_B)||((k&KEY_TOUCH)&&in(tp,86,205,144,35)))){
        if(pendingRewards.tag==STORE_TAG)reopen_shop();else reopen_loot();
        return;
    }
    if(!stamp&&!dragging&&((k&KEY_X)||((k&KEY_TOUCH)&&in(tp,232,205,88,35)))){
        open_items();return;
    }
    u32 held=held_directions();
    if(stamp){
        if(!--stamp){
            // Persist only the map snapshot, never partially resolved room actions.
            if(pendingRewards.tag==STORE_TAG)dim_clear_room(&run);
            run.resumeLane=mapSel+1;
            saved=save_run(&run);
            run.resumeLane=0;
            take_node(choice[mapSel]);
        }
        return;
    }
    if(notice)notice--;
    if(!dragging&&(k&(KEY_DLEFT|KEY_DRIGHT))){
        int dir=k&KEY_DLEFT?-1:1;
        do mapSel=(mapSel+choiceN+dir)%choiceN;while(!available(mapSel));
        speed=goalY=0;
    }
    if(k&KEY_A&&!dragging){
        if(fabsf(scrollY)>60){goalY=speed=0;return;}
        stamp=9;sound(S_MAP_SELECT);return;
    }
    if(k&KEY_TOUCH){
        if(tp.py>=205){
            if(tp.px<82){open_browser(0);}
            else goalY=speed=0;
            return;
        }
        dragging=true;moved=false;dragLast=dragStart=tp.py;
        speed=0;goalY=scrollY;
        pressNode=node_hit(tp.px,tp.py);
        if(pressNode>=0)mapSel=pressNode;
    }
    if(dragging&&(held&KEY_TOUCH)){
        if(abs(tp.py-dragStart)>5)moved=true;
        speed=tp.py-dragLast;dragLast=tp.py;
        goalY+=speed;
        if(!moved&&pressNode!=node_hit(tp.px,tp.py))pressNode=-1;
    }else if(dragging){
        dragging=false;
        if(!moved&&pressNode>=0){mapSel=pressNode;stamp=9;sound(S_MAP_SELECT);return;}
    }else{
        if(held&(KEY_DUP|KEY_DDOWN)){
            speed=0;
            goalY+=held&KEY_DUP?4:-4;
        }
        goalY+=speed;speed*=.84f;
    }
    if(k&KEY_B)goalY=speed=0;
    goalY=map_limit(goalY);
    if(goalY==map_bottom()||goalY==map_top())speed=0;
    scrollY=dragging?goalY:ease(scrollY,goalY);
}
// Read-only views never enter a room, consume a map choice or save a run.
static bool close_map_view(u32 k,touchPosition p){
    if((k&(KEY_B|KEY_Y|KEY_SELECT|KEY_START))||((k&KEY_TOUCH)&&p.py>=205&&p.px<105)){
        dragging=false;speed=goalY=scrollY=0;return true;
    }
    u32 held=held_directions()|k;
    if((k&KEY_TOUCH)&&p.py<205){dragging=true;dragLast=p.py;goalY=scrollY;}
    if(dragging&&(held&KEY_TOUCH)){
        goalY+=(int)p.py-dragLast;dragLast=p.py;
    }else{
        dragging=false;
        if(held&KEY_DUP)goalY+=5;
        if(held&KEY_DDOWN)goalY-=5;
    }
    goalY=map_limit(goalY);
    scrollY=dragging?goalY:ease(scrollY,goalY);
    return false;
}
static int map_boss_art(void){
    if(run.act==4)return MAP_heart;
    if(run.act==3)return MAP_timeeater+run.boss-TIME_EATER;
    if(run.act==2)return MAP_champ+run.boss-CHAMP;
    if(boss_kind(&run)==4)return NODE_ART+N_BOSS;
    return boss_kind(&run)==HEXA?MAP_hexaghost:MAP_slime;
}
#include "../modules/text/layout.h"
static tl_result fit_text(const char*,const tl_span*,int,int,int,tl_box,u32,bool);
// The atlas stores tight crops in square cells. Restore source aspect on draw.
static void node_icon(int id,float x,float y,float size,u32 color,float alpha){
    static const float aspect[]={54.f/52,84.f/68,63.f/70,76.f/55,1,63.f/60,49.f/72};
    float r=id>=NODE_ART&&id<=NODE_ART+N_EVENT?aspect[id-NODE_ART]:1;
    float w=size*fminf(1,r),h=size/fmaxf(1,r);
    paint(id,x-w/2,y-h/2,w,h,0,color,alpha);
}
static void map_layer(bool top){
    int dx=top?40:0,dy=top?0:240;
    if(top){backdrop(scene_bg());scene_depth(0);}
    else art(scene_bg(),dx-40,0,400,240);
    box(0,0,top?400:320,240,0x04090f,.72);
    for(int i=0;i<5;i++){
        int y=ny(last_floor())-88+278*i-dy;
        if(y<240&&y+278>0)art(SCROLL0+i,dx+10,y,300,278);
    }
    for(int f=1;f<last_floor();f++){
        if(ny(f)-dy< -8||ny(f)-dy>335)continue;
        for(int a=0;a<count_at(f);a++)for(int b=0;b<count_at(f+1);b++){
            if(!linked(f,a,b))continue;
            int y=node_y(f,a)-dy,rise=y+dy-node_y(f+1,b);
            int x=nx(f,a)+dx,x2=nx(f+1,b)+dx;
            bool used=f<run.floor&&a==visited(f)&&b==visited(f+1);
            bool next=f==run.floor&&a==visited(f)&&available(b);
            float len=hypotf(x2-x,rise),angle=atan2f(-rise,x2-x);
            float bend=2.5f*((a+b+f)%2?1:-1);
            bool selected=next&&b==mapSel;
            for(float dist=13;dist<len-(f+1==last_floor()?60:10);dist+=8.4f){
                float q=dist/len;
                float px=x+(x2-x)*q+bend*sinf(q*3.14159f);
                float py=y-rise*q;
                paint(DOT1,px-3.6f,py-1.5f,7.2f,selected||used?3.6f:2.7f,angle,
                      selected||used?0x102030:0x383744,used||next?1:.62f);
            }
        }
    }
    for(int f=1;f<=last_floor();f++){
        for(int i=0;i<count_at(f);i++){
            int y=node_y(f,i)-dy;if(y<-64||y>304)continue;
            int x=nx(f,i)+dx;
            bool active=f==run.floor+1&&available(i),focus=active&&!pauseMap&&i==mapSel;
            bool past=f<=run.floor&&i==visited(f);
            float size=f==last_floor()?BOSS_SIZE:focus?25+1.3f*sinf(tick*.065f):active?21:15;
            if(active){
                float radius=focus?23+1.5f*sinf(tick*.06f):17;
                paint(GLOW,x-radius,y-radius,2*radius,2*radius,0,0xffefaa,.64f);
            }
            if(burning(f,i))paint(FIRE0+(tick/8)%6,x-15,y-28,30,37,0,0xffb33f,1);
            int nodeArt=f==last_floor()?map_boss_art():NODE_ART+node(f,i);
            if(focus)for(int d=0;d<8;d++)
                node_icon(nodeArt,x+1.4f*cosf(d*.7854f),y+1.4f*sinf(d*.7854f),size,0xfffae7,1);
            node_icon(nodeArt,x,y,size,focus||active||past?0x142032:0x252936,active||past?1:f<=run.floor+1?.32f:.72f);
            if(focus&&stamp){
                float radius=(f==last_floor()?BOSS_SIZE/2:16)+1.2f*(9-stamp);
                for(int j=0;j<24;j++){
                    float a=j*.261799f;
                    paint(DOT1,x+radius*cosf(a)-2,y+radius*sinf(a)-2,5,5,0,0xb23516,stamp/9.f);
                }
            }
            if(past||(focus&&stamp)){
                float w=f==last_floor()?size*1.55f:size*2.08f+10;
                for(int j=0;j<(past?5:(10-stamp)*5/9);j++)
                    paint(RING1+j,x-w/2,y-w/2,w,w,.03f*f,past?0x222333:0x8c2a19,1);
            }
        }
    }
    ink_draw(dx,dy);
    if(top){
        header();
        // The six room types fit outside even the rightmost selectable route.
        static const int legend[]={N_EVENT,N_SHOP,N_TREASURE,N_REST,N_FIGHT,N_ELITE};
        art(LEGEND_PAPER0,299,51,100,20);
        art(LEGEND_PAPER1,299,71,100,122);
        art(LEGEND_PAPER2,299,193,100,22);
        for(int j=0;j<6;j++){
            int i=legend[j],y=63+j*23;
            node_icon(NODE_ART+i,318,y+9,14,0x182731,1);
            const char *label=i==N_TREASURE?(uiLang?NODE_NAME[N_TREASURE]:"Сундук"):i==N_SHOP?"Лавка":i==N_EVENT?"Тайна":NODE_NAME[i];
            fit_text(label,NULL,0,330,y+2,(tl_box){54,17,8,14,1,1,TL_LEFT},0x263744,true);
        }
        if(!pauseMap&&!previewMap&&(notice||!saved)){
            panel(10,53,293,47);
            text(20,60,.45,AMBER,271,"%s",saved?msg:"Ошибка сохранения на SD");
        }
    }else if(!actTime){
        box(0,205,320,35,0x111f2b,.96);
        if(previewMap||pauseMap){
            button(1,206,102,33,"B  Назад",false);
            art(PAD_UP,139,214,16,16);art(PAD_DOWN,165,214,16,16);
            return;
        }
        ink_toolbar();
        if(drawing){
            button(0,206,106,33,"L Отмена",false);button(106,206,106,33,"R Очистить",false);button(212,206,108,33,"B Готово",true);
            return;
        }
        button(1,206,83,33,"Y  Колода",false);
        char place[112];ui_print(place,sizeof place,"%d   /   %s",floor_number(&run)+1,
            burning(run.floor+1,mapSel)?"Элита + ключ":NODE_NAME[choice[mapSel]]);
        if(choice[mapSel]==N_BOSS)snprintf(place,sizeof place,"%d",floor_number(&run)+1);
        int sz=14;while(sz>10&&measure(place,sz,false)>143)sz--;
        if(unclaimed&&pendingRewards.tag==STORE_TAG)keyed_button(86,206,144,33,'B',"Торговец",true);
        else if(unclaimed){
            int left=0;
            for(int j=0;j<pendingRewards.count;j++)if(!(pendingRewards.sold&(1u<<j)))left++;
            char label[100];snprintf(label,sizeof label,"%s  %d",PATCH_TEXT.rewards,left);
            keyed_button(86,206,144,33,'B',label,true);
        }
        else center(158,215,sz,AMBER,"%s",place);
        button(232,206,88,33,"X  Вещи",true);
    }
}

static void fix_target(int dir) {
    for (int k = 0; k < bt.eN; k++) {
        if (targetable(bt.e+target)) return;
        target = (target + dir + bt.eN) % bt.eN;
    }
}

static void next_target(int dir) {
    for (int k = 0; k < bt.eN; k++) {
        target = (target + dir + bt.eN) % bt.eN;
        if (targetable(bt.e+target)) return;
    }
}



static void after_battle(void) {
    if(outro)return;
    intro=0;
    int hp=bt.p.hp;
    battle_finish(&bt);
    if(bt.p.hp>0&&!bt.escaped)sound(S_WIN);
    healShown=bt.p.hp-hp;
    outro=duration(90);
    enemyPhase=mode=0;intentN=0;aiming=cardReady=false;
}
static void arena_next(void);
static void settle_battle(void) {
    outro=0;
    if(bt.p.hp<=0)clear_run();
    int res = battle_result(&bt);
    if (res < 0) { st = ST_OVER; won = false; return; }
    if(!bt.escaped){
        if(room==ROOM_NORMAL)run.foesKilled++;
        if(room==ROOM_ELITE){
            run.eliteWins++;
            if(run.act<4)run.eliteUnits+=run.act?run.act:1;
            if(!bt.hpLoss)run.champions++;
        }
        if(room==ROOM_BOSS){
            if(daily_has(&run,MOD_CURSED)){
                int curse=K_INJURY+roll_at(run.floor,719+run.bossWins)%(K_NORMALITY-K_INJURY+1);
                int before=run.deckN;
                acquire_card(&run,curse);
                if(run.deckN>before)obtain_fx(curse);
            }
            run.bossWins++;
            if(!bt.hpLoss)run.perfects++;
        }
    }
    if(room==ROOM_BOSS&&run.act==3&&run.difficulty>=20&&!run.secondBoss){
        // Freeze the second encounter before any battle-only state is created.
        // Keep the first map emblem and route intact, including path[15].
        unsigned branch=mix(run.seed^0xa20b055u)&1u;
        dim_clear_room(&run);
        run.secondBoss=TIME_EATER+(run.boss-TIME_EATER+1+branch)%3;
        saved=save_run(&run);
        start_battle(ROOM_BOSS);
        return;
    }
    if(room==ROOM_BOSS&&run.act>=3){
        if(run.act==3){
            // Floor 17 is the event, outside the 16-node path. A20 has
            // already added its extra floor through secondBoss.
            run.floor=17;run.resumeLane=0;dim_clear_room(&run);
            saved=save_run(&run);
            spire_start();
        }else{clear_run();won=true;st=ST_OVER;}
        return;
    }
    if(fire_battle&&!bt.escaped)run.seenEvents|=EMERALD;
    // UI timing and random attacks must not reroll room rewards.
    srand(mix(run.seed^run.route^(run.floor*0xab3cu)));
    if(room==ROOM_SLAVERS&&!bt.escaped){arena_next();return;}
    begin_loot(room);
}


// Only the second form expands into the space left by fallen cultists.
static unsigned wingAge;
static float wingWidth=162;
static bool awakened_room(void){return bt.eN==3&&bt.e[2].kind==AWAKENED;}
static bool throne_room(void){return bt.eN>0&&bt.e[0].kind==COLLECTOR;}
static int visual_slot(int i){return throne_room()?(i+bt.eN-1)%bt.eN:i;}
static bool surrounded(void){return bt.eN==2&&bt.e[0].kind==SPIRE_SHIELD&&bt.e[1].kind==SPIRE_SPEAR;}
// Keep combat and targeting indices stable when a dead summon is replaced.
enum { BYRD_LIFT=22 };
static int foe_bottom(int i){
    int k=bt.e[i].kind;
    // Offset the rear cultist in depth, keeping indices and targeting intact.
    if(awakened_room()&&i==0)return 172;
    if(k==BYRD&&bt.e[i].wings)return 187-BYRD_LIFT;
    if(k==COLLECTOR)return 164;
    if(k==BRONZE_ORB)return i==1?126:145;
    if(k==DAGGER)return i<3?85:(i==3?173:184);
    if(k==HEART_BOSS)return 156;
    return 187;
}
static int base_foe_x(int i){
    int k=bt.e[i].kind;
    if(awakened_room()){
        if(i==2)return 316-(int)roundf(.49f*(wingWidth-162));
        return i==0?150:209;
    }
    if(k==BRONZE_ORB)return i==1?190:358;
    if(k==AUTOMATON||k==REPTOMANCER)return 274;
    if(k==DAGGER)return (i==0||i==3)?190:357;
    if(k==HEART_BOSS)return 288;
    if(surrounded())return i?328:66;
    if(throne_room())return i==0?330:i==1?161:239;
    return bt.eN==1?282:bt.eN==2?217+i*112:bt.eN==3?164+i*91:bt.eN==4?154+i*69:148+i*56;
}
static int foe_x(int i){
    int x=base_foe_x(i);
    if(!wideBattle)return x;
    if(surrounded())return x+(i?7:-7);
    // Keep special formations on their scenery, including the throne and wings.
    if(awakened_room()||throne_room()||bt.e[i].kind==HEART_BOSS)return x;
    // Shift the group together. Never push the rightmost bar out of the viewport.
    int right=x;
    for(int j=0;j<bt.eN;j++)if(base_foe_x(j)>right)right=base_foe_x(j);
    return x+(int)clamp(355-right,0,bt.eN==1?17:9);
}
static void remember(int hp[MAX_ENEMIES+1]){
    memset(previous,0,sizeof previous);
    memset(hp,0,(MAX_ENEMIES+1)*sizeof *hp);
    for(int i=0;i<=bt.eN;i++){
        previous[i]=i?bt.e[i-1].f:bt.p;
        hp[i]=previous[i].hp;
    }
}
// A hit can spend the last stack before the renderer sees the battle.
static bool ruggedImpact;
static void effects(int hp[MAX_ENEMIES+1]){
    ruggedImpact=false;
    impact=32;
    for(int i=0;i<=bt.eN;i++){
        const Fighter *now=i?&bt.e[i-1].f:&bt.p,*was=previous+i;
        damage[i]=hp[i]-now->hp;
        if(i&&(!was->maxhp||bt.e[i-1].newborn)){damage[i]=0;continue;}

    }
}
// Compact card face shared by hand, piles, compendium and smithing.
static int playedCost;
static void face_label(int id,float x,float y,float w,float h,float angle,float alpha){
    const char *name=tr(card_def(id)->name);
    float advance=measure(name,25,false);
    if(!advance)return;
    float k=fminf(h*.113f/25.f,w*.70f/advance);
    float pen=-advance*k*.5f+w*.047f,co=cosf(angle),si=sinf(angle);
    float dy=h*(.174f-.5f)+1*k;
    while(*name){
        int idx=letter(&name);
        float dx=pen+13*k;
        if(idx)glyph_rot(idx,x+w*.5f+dx*co-dy*si-16*k,y+h*.5f+dx*si+dy*co-18*k,k,
                        LEVEL(id)?0xa3ff57:0xfff9e7,angle,alpha);
        pen+=advances[idx]*k;
    }
}
#include "slot5_ui.inc"
static void upgrade_rank(int id,float x,float y,float w,float h,float angle,float alpha){
    if(!LEVEL(id)||!numbered_upgrade(id)||w<30||alpha<.45f)return;
    float off=h*.325f,sz=clamp(w*.205f,10,16);
    float cx=x+w*.5f-off*sinf(angle),cy=y+h*.5f+off*cosf(angle);
    center(roundf(cx),roundf(cy-sz*.52f),sz,0xafff6a,"+%d",LEVEL(id));
}
static void draw_face(int id,int price,float x,float y,float w,float h,float angle,float alpha){
    // The packed faces are 96 x 128. Centre the same aspect ratio in
    // every layout, including floating cards, shops and deck thumbnails.
    float ratio=fminf(w/96.f,h/128.f);
    // Static cards snap to the pixel grid. Prefer 1:1 texels in the
    // detail panel; keep fractional motion for the rotating hand.
    if(fabsf(angle)<.001f&&alpha==1&&(st!=ST_BATTLE||deckOpen||mode==3||w>=66)){
        angle=0;
        float width=roundf(96*ratio),height=roundf(128*ratio);
        if(ratio>=1&&ratio<1.1f){width=96;height=128;}
        x=roundf(x+(w-width)*.5f);y=roundf(y+(h-height)*.5f);
        w=width;h=height;
    }else{
        x+=(w-96*ratio)*.5f;y+=(h-128*ratio)*.5f;
        w=96*ratio;h=128*ratio;
    }
    if(slot5_card(id)){slot5_face(id,price,x,y,w,h,angle,alpha);upgrade_rank(id,x,y,w,h,angle,alpha);return;}
    int index=BASE(id);
    bool special=(index>=S_BITE&&index<=S_JAX)||index==K_NECRONOMICURSE;
    int img=index>=K_CURSE_OF_THE_BELL?CURSE27_0+(index-K_CURSE_OF_THE_BELL)*2+(uiLang!=0):index>=W_ALPHA?WF0+(index-W_ALPHA)*3+(uiLang?2:LEVEL(id)?1:0):index==K_ASCENDERS_BANE?(uiLang?ROOM_BLANK4:ROOM_BASE4):special?(uiLang?ROOM_BLANK0:LEVEL(id)?ROOM_PLUS0:ROOM_BASE0)+(index==K_NECRONOMICURSE?3:index-S_BITE)*3:
        (uiLang?BLANK0:LEVEL(id)?PLUSFACE0:MINI0)+index-(index>=K_INJURY?3:0);
    paint(img,x,y,w,h,angle,0xffffff,alpha);
    if(uiLang)face_label(id,x,y,w,h,angle,alpha);
    int normal=card_def(BASE(id))->cost;
    if(price!=normal&&price>=0){
        float ow=w*73/338,oh=h*73/451;
        float dx=(ow-w)/2,dy=(oh-h)/2;
        float cx=x+w*.5f+dx*cosf(angle)-dy*sinf(angle);
        float cy=y+h*.5f+dx*sinf(angle)+dy*cosf(angle);
        int badge=index>=W_ALPHA&&index<W_BETA?WB0:BASE(id)>=D_AGGREGATE&&BASE(id)<S_RITUAL_DAGGER?ENERGY_blue0_0:BASE(id)>=G_A_THOUSAND_CUTS&&BASE(id)<G_SHIV?ENERGY_green0_0:BASE(id)>=C_WOUND?ENERGY_colorless0_0:ENERGY_red0_0;
        if(price<=6){
            paint(badge+price+7*(price>normal&&normal>=0),cx-ow*.5f,cy-oh*.5f,ow,oh,angle,0xffffff,alpha);
        }else{
            // The baked cost sprites stop at six. Never fall back to the printed zero.
            int size=(int)clamp(oh*.84f,10,16);
            char value[16];snprintf(value,sizeof value,"%d",price);
            int width=(int)fmaxf(ow+3,measure(value,size,false)+7);
            cx=fmaxf(cx,width/2+1);
            paint(COST_BADGE,roundf(cx)-width/2,roundf(cy)-size/2-3,width,size+6,0,0x802736,alpha);
            if(alpha>.35f)center(roundf(cx),roundf(cy)-size/2,size,WHITE,"%d",price);
        }
    }
    upgrade_rank(id,x,y,w,h,angle,alpha);
}
#include "upgrade_fx.inc"
// The 96x128 mask has a 76x108 opaque core and a soft 10px margin.
static void focus_light(float cx,float cy,float w,float h,float angle,u32 color,float opacity){
    float shimmer=softFx?0:.5f+.5f*sinf(tick*.082f);
    for(int layer=0;layer<2;layer++){
        float edge=layer?.85f:2.1f+shimmer*.65f;
        float width=(w+2*edge)*96/76,height=(h+2*edge)*128/108;
        paint(HALO,cx-width/2,cy-height/2,width,height,angle,
              layer?(color==ICE?0xcfffff:color==AMBER?0xffefb7:color):color,
              opacity*(layer?.87f:.22f+.11f*shimmer));
    }
}
static void card_focus(float x,float y,float w,float h,u32 color){
    focus_light(x+w/2,y+h/2,w,h,0,color,1);
}
static void card_face(const Battle *b,int id,float x,float y,float w,float h,float angle){
    draw_face(id,card_cost(b,id),x,y,w,h,angle,1);
}
static const char *card_type(int id){
    if(is_curse(id))return "Проклятие";
    return ((const char*[]){"Атака","Навык","Талант","Статус"})[card_def(id)->type];
}
static void card_title(int id,char *out,int cap){
    if(numbered_upgrade(id)&&LEVEL(id))ui_print(out,cap,"%s+%d",card_def(BASE(id))->name,LEVEL(id));
    else ui_print(out,cap,"%s",card_def(id)->name);
}
#include "card_text.inc"
#include "slot5_status.inc"
static const char *tier_name(int rarity);
// Reuse the pile art and flame so exhaust is distinct from Feel No Pain.
static void keyword_icon(int icon,int x,int y,int d){
    if(icon==FIRE0){
        art(relic_art(I_BurningBlood),x-d/6,y-d/6,d+d/3,d+d/3);
    }else if(icon==FX_combat_stance_eye3){
        paint(icon,x,y+d/8,d,d*3/4,0,0xf5beff,1);
    }else art(icon,x,y,d,d);
}

static void card_info(const Battle *b,int id,int t){
    char name[90];card_title(id,name,sizeof name);
    card_face(b,id,9,22,104,149,0);
    fit_text(name,NULL,0,125,10,(tl_box){189,22,11,17,2,1,TL_LEFT},LEVEL(id)?0x91f8aa:AMBER,true);
    text(125,37,.46,ICE,190,"%s / %s",card_type(id),tier_name(card_def(id)->rarity));
    text(125,52,.41,card_def(id)->type==T_STATUS?WHITE:0xff9682,190,card_def(id)->type==T_STATUS?"Без класса":owner_name(id));
    effect_text(b,id,t,125,69,185,97);
    const CardDef *def=card_def(id);
    const char *hint=NULL;
    if(def->ethereal)hint="Эфирная карта сгорает в конце хода, если осталась в руке.";
    else if(def->innate)hint="Врождённая карта приходит в стартовую руку.";
    else if(BASE(id)==C_PERFECTED_STRIKE)hint="Учитываются Удары в руке, сбросе и доборе.";
    else if(BASE(id)==C_WHIRLWIND)hint="X равно запасу энергии в момент розыгрыша.";
    else if(b&&b->corruption&&def->type==T_SKILL)hint="Скверна обнуляет цену навыка и сжигает его.";
    else if(def->exhaust)hint="После розыгрыша карта попадёт в сожжённые.";
    else if(def->type==T_POWER)hint="Талант действует до конца боя.";
    int power=hermit_card_power(id);
    if(power)hint=hermit_power_help(power);
    if(hint){
        int icon=power?power:def->ethereal?POW_phantasmal:def->innate?DRAW:BASE(id)==C_PERFECTED_STRIKE?SWORD:
            BASE(id)==C_WHIRLWIND?POW_energized_green:b&&b->corruption&&def->type==T_SKILL?POW_corruption:
            def->exhaust?FIRE0:BUFF;
        keyword_icon(icon,12,171,18);
        fit_text(hint,NULL,0,34,172,(tl_box){278,25,10,12,2,0,TL_LEFT},ICE,true);
    }
}
static int pickIndex;
static void update_pick(u32 k,touchPosition p){
    int n=bt.optionN;
    if(pickIndex>=n)pickIndex=0;
    int d=(k&KEY_DLEFT)?-1:(k&KEY_DRIGHT)?1:(k&(KEY_L|KEY_DUP))?-4:(k&(KEY_R|KEY_DDOWN))?4:0;
    bool done=((k&KEY_B)||((k&KEY_TOUCH)&&p.py<36))&&(pick_optional(bt.pick));
    bool accept=(k&KEY_A)||done;
    if(k&KEY_TOUCH){
        if(p.py>=192){
            if(p.px<64)d=-4;
            else if(p.px>255)d=4;
            else accept=true;
        }else if(p.py>=39&&p.py<=147){
            int at=pickIndex/4*4+p.px/80;
            if(at<n){accept=pickIndex==at;pickIndex=at;}
        }
    }
    if(d)pickIndex=(int)clamp(pickIndex+d,0,n-1);
    int hp[MAX_ENEMIES+1];
    bool lucky=bt.scryHit!=0;
    if(accept)remember(hp);
    if(accept&&choose_card(&bt,done?-1:pickIndex)){
        for(int i=0;i<=bt.eN;i++)if(hp[i]!=(i?bt.e[i-1].f.hp:bt.p.hp)){effects(hp);break;}
        if(lucky&&!bt.scryHit){fxStep=0;fxSpan=fxTime=54;pulse=duration(34);waveAge=1;sound(S_GOLD);}
        sound(S_CARD);pickIndex=0;
        sel=bt.handN?((sel>=bt.handN)?bt.handN-1:sel):0;
        fix_target(1);
        if(battle_result(&bt))after_battle();
    }
}
static bool pending_deal(int slot);
static void draw_pick(void){
    static const char *title[]={"","Улучшить карту","Сжечь карту","Скопировать карту","Вернуть из сожжённых","Из сброса наверх колоды","Сжечь карту","Из руки наверх колоды","Выбрать карту","Взять из добора","Вернуть из сброса","Выберите для сброса","Наверх добора за 0","Кошмар   /   3 копии","Голограмма   /   Из сброса","Переработать карту","Поиск   /   Из добора","Сжечь карты","Сбросить карты","Вниз колоды","Сохранить в руке","Предвидение  /  Сбросить","Желание","Выберите стойку","Выбрать карту","Сыграть дважды","Вернуть и оставить"};
    if(pickIndex>=bt.optionN)pickIndex=0;
    int n=bt.optionN,first=pickIndex/4*4;
    center(160,6,17,AMBER,"%s",bt.toolbox==3?RELICS[I_Nilry].name:title[bt.pick]);
    if(pick_optional(bt.pick)){art(PAD_B,244,23,15,15);center(285,24,12,WHITE,"Готово");}
    center(160,26,12,ICE,"%d / %d",pickIndex+1,n);
    for(int i=first;i<n&&i<first+4;i++){
        int x=8+(i-first)*80;
        if(bt.pick==PICK_DISCARD&&pending_deal(OPTIONS_OF(&bt)[i])){
            art(DRAW,x+24,27,15,15);
            if(i!=pickIndex)card_focus(x,47,64,92,ICE);
        }
        if(i==pickIndex)card_focus(x,47,64,92,AMBER);
        card_face(&bt,option_card(&bt,i),x,47,64,92,0);
    }
    int id=option_card(&bt,pickIndex);
    if(bt.pick==PICK_ARM)id=upgraded(id);
    effect_text(&bt,id,target,10,149,300,42);
    button(1,195,61,42,"L  <",false);button(65,195,190,42,"A   Выбрать",true);button(258,195,61,42,"R  >",false);
}
enum { PLAYER, ROUND_END, WINDUP, REPEAT_HIT, RECOVER, ROUND_START };
static float effect_height(int t);
static float ease01(float);
#include "card_motion.inc"
static bool pending_deal(int slot){
    return (unsigned)slot<MAX_HAND&&deals[slot].span&&deals[slot].age<=0&&deals[slot].id==bt.hand[slot];
}
#include "card_hurt.inc"
static void attach_card_animation(void){
    memset(arcs,0,sizeof arcs);bt.cardMoved=move_card;bt.cardHurt=record_card_hurt;bt.fireHit=record_fire_hit;
    memset(deals,0,sizeof deals);memset(tosses,0,sizeof tosses);
    for(int i=0;i<bt.handN;i++)move_card(bt.hand[i],TO_DEAL+i);
}
enum BubbleKind { SPEECH, THOUGHT_CLOUD, SHOP_TALK };
static void dialog_bubble(int cx,int y,const char *s,float opacity,int kind){
    // Short lines stay compact. Wrap longer translations inside the body, clear of the tail.
    bool shopLine=kind==SHOP_TALK;
    int w=clamp(ceilf(measure(s,13,false))+27,84,shopLine?174:126);
    tl_box area={w-20,shopLine?29:41,9,13,1,3,TL_CENTER};
    tl_result r=fit_text(s,NULL,0,0,0,area,0x263744,false);
    int body=clamp(r.height+13,shopLine?32:35,shopLine?40:54);
    int h=body*10/7,x=clamp(cx-w/2,2,398-w),middle=y+body/2;
    if(kind==THOUGHT_CLOUD){
        for(int i=0;i<3;i++){
            float bob=softFx?0:1.3f*sinf(.071f*tick+i*2);
            paint(THOUGHT,x+i*w*.222f,y+bob,w*.556f,body,0,0xffffff,opacity);
        }
        paint(THOUGHT_DOT,cx-2,y+body-2,11,9,0,0xffffff,opacity);
        paint(THOUGHT_DOT,cx+6,y+body+10,6,6,0,0xffffff,opacity);
    }else{
        if(shopLine){h=body+9;middle=y+(h*7/10)/2;}
        paint(MERCHANT_SPEECH,x,y,w,h,0,0xf5fcff,opacity);
    }
    if(opacity>=.55f)fit_text(s,NULL,0,x+10,middle-r.height/2,area,0x263744,true);
}
static void speech(int cx,int y,const char *s,float opacity){
    dialog_bubble(cx,y,s,opacity,SPEECH);
}
#include "fx.inc"
static void try_play(void){
    int hp[MAX_ENEMIES+1];remember(hp);
    if((unsigned)sel>=(unsigned)bt.handN)return;
    int oldCount=bt.handN,oldBurnt=bt.burntN;
    played=bt.hand[sel];playedCost=card_cost(&bt,played);flyX=handX[sel];flyY=handY[sel];
    // Move outstanding deals before play_card can emit draws or discards.
    PileFlight pending=deals[sel];
    memmove(deals+sel,deals+sel+1,(oldCount-sel-1)*sizeof *deals);
    deals[oldCount-1].span=0;
    if(play_card(&bt,sel,target)){
        cardBurns=false;
        for(int j=oldBurnt;j<bt.burntN;j++)if(BASE(BURNT_OF(&bt)[j])==BASE(played))cardBurns=true;
        sound(S_CARD); fail=0;flight=duration(13);effects(hp);start_fx();if(bt.scryHit)fxTime=0;
        pickIndex=0;
        pulse=!bt.scryHit&&card_def(played)->type==T_ATTACK?duration(34):0;
        for(int i=sel;i<bt.handN;i++){
            if(i+1<oldCount){handX[i]=handX[i+1];handY[i]=handY[i+1];handTilt[i]=handTilt[i+1];handScale[i]=handScale[i+1];}
            else{handX[i]=-35;handY[i]=145;handTilt[i]=-.28f;handScale[i]=.72f;}
        }
        if(sel>=bt.handN)sel=bt.handN?bt.handN-1:0;
        fix_target(1);
    }else {
        memmove(deals+sel+1,deals+sel,(oldCount-sel-1)*sizeof *deals);
        deals[sel]=pending;sound(S_REJECT);fail=83;
    }
}

static void confirm_card(void){
    if(!play_busy()&&!intentN){try_play();return;}
    if(sel>=bt.handN||intentN==3||queued_at(sel)){sound(S_REJECT);return;}
    deals[sel].span=0;
    intents[intentN++]=(PlayIntent){sel,bt.hand[sel],target};
    sound(S_CLICK);
    focus_free_card();
}
static void dispatch_card(void){
    PlayIntent a=intents[0];
    memmove(intents,intents+1,(--intentN)*sizeof *intents);
    if(a.slot>=bt.handN||bt.hand[a.slot]!=a.id||
       (card_def(a.id)->targeted&&(a.foe>=bt.eN||!targetable(bt.e+a.foe)))){
        sound(S_REJECT);return;
    }
    int keep=sel,foe=target;
    sel=a.slot;target=a.foe;fix_target(1);
    try_play(); // Validate energy and play restrictions only when the card starts.
    if(fxTime){
        if(keep>a.slot)keep--;
        for(int i=0;i<intentN;i++)if(intents[i].slot>a.slot)intents[i].slot--;
        if(bt.pick||bt.ending||bt.timeStop||battle_result(&bt))intentN=0;
    }else intentN=0;
    sel=keep<bt.handN?keep:bt.handN?bt.handN-1:0;
    focus_free_card();
    target=foe;fix_target(1);
}

static void finish_turn(void){
    intentN=0;
    if(request_retain(&bt)){pickIndex=0;return;}
    sound(S_TURN);
    fxTime=0;enemies_begin(&bt);
    enemyIndex=bt.vault?bt.eN-1:-1;set_phase(ROUND_END,bt.vault?18:44);poisonTime=duration(24);
    fail=flight=pulse=impact=blocked=0;
    strcpy(eventLine,bt.vault?"Ваш ход":"Ход противников");
}
static void advance_turn(void){
    if(enemyPhase==ROUND_END&&phaseTime==poisonTime)poison_tick(&bt);
    if(--phaseTime>0)return;
    if(enemyPhase==ROUND_START){enemyPhase=PLAYER;return;}
    if(enemyPhase==ROUND_END||enemyPhase==RECOVER){
        if(battle_result(&bt)){enemyPhase=PLAYER;after_battle();return;}
        do enemyIndex++;while(enemyIndex<bt.eN&&((!bt.e[enemyIndex].alive&&bt.e[enemyIndex].kind!=DARKLING)||bt.e[enemyIndex].newborn));
        if(enemyIndex==bt.eN){
            enemies_end(&bt);
            if(battle_result(&bt)){enemyPhase=PLAYER;after_battle();return;}
            sel=bt.handN/2;fix_target(1);flash=12;
            for(int i=0;i<10;i++){handX[i]=-40-i*16;handY[i]=185;handTilt[i]=-.28f;handScale[i]=.72f;}
            sound(S_ROUND);set_phase(ROUND_START,33);return;
        }
        set_phase(WINDUP,38);hitIndex=0;blocked=0;
        Enemy *e=&bt.e[enemyIndex];
        actionMove=e->move;
        if(e->kind==AWAKENED){
            static const int delay[]={20,16,24,40,22,16};
            set_phase(WINDUP,delay[actionMove]);
            if(actionMove==0)sound(S_AW_POUNCE);
            if(actionMove==2)sound(S_AW_WAKE);
            if(actionMove==3)sound(S_AW_ECHO);
            if(actionMove==5)sound(S_AW_MULTI);
        }
        if(e->kind==DARKLING&&!e->alive){
            set_phase(WINDUP,24);
            if(actionMove==4)sound((tick&1)?S_REGROW1:S_REGROW2);
        }
        if(e->kind==8)sound(enemy_intent(e).type==M_DAZE?S_THUNDER:S_DEFECT);
        const EnemyDef *d=ENEMIES+e->kind;
        const Move *m=d->moves+actionMove;
        static const char *verbs[]={"Атака","Защита","Усиление","Слабость","Уязвимость","Головокружение","Хрупкость","Сон","Пробуждение","Истощение","Сеть","Побег","Деление","Подготовка","Слизь"};
        const char *verb=e->kind==DARKLING&&actionMove==3?"Восстановление...":verbs[m->type];
        ui_print(eventLine,sizeof eventLine,"%s   /   %s",d->name,verb);
        return;
    }
    Enemy *e=bt.e+enemyIndex;
    Move step=enemy_intent(e);
    const Move *m=&step;
    int hp[MAX_ENEMIES+1];remember(hp);
    int before=bt.p.block;
    bool hadRugged=bt.ward>0;
    bool again=enemy_step(&bt,enemyIndex,hitIndex++);
    effects(hp);blocked=before-bt.p.block;
    ruggedImpact=hadRugged&&damage[0]>0&&m->type==M_ATTACK;
    // The dedicated revival effect already animates the restored HP.
    if((e->kind==AWAKENED&&actionMove==2)||(e->kind==DARKLING&&actionMove==4))
        damage[enemyIndex+1]=0;
    if(m->type==M_ATTACK){
        sound(blocked&&!damage[0]?S_GUARD:S_IMPACT);
        ui_print(eventLine,sizeof eventLine,"Удар %d из %d     Блок %d     Урон %d",hitIndex,m->hits,blocked,damage[0]);
    }else{
        if(!(e->kind==AWAKENED&&actionMove==2)&&!(e->kind==DARKLING&&actionMove>=3))
            sound(m->type==M_BLOCK||m->type==M_BUFF?S_BUFF:S_DEBUFF);
        if(e->kind==CHOSEN&&actionMove==1)strcpy(eventLine,"Избранный накладывает порчу");
        else if(m->type==M_DAZE)ui_print(eventLine,sizeof eventLine,"Головокружение в сброс   +%d",m->val);
        if(m->type==M_FRAIL)ui_print(eventLine,sizeof eventLine,"Хрупкость на вас   %d",bt.p.frail);
        if(m->type==M_BLOCK)ui_print(eventLine,sizeof eventLine,"Противник получает %d блока",m->val);
        if(m->type==M_WEAK)ui_print(eventLine,sizeof eventLine,"Слабость на вас   %d",bt.p.weak);
        if(m->type==M_VULN)ui_print(eventLine,sizeof eventLine,"Уязвимость на вас   %d",bt.p.vuln);
    }
    set_phase(again?REPEAT_HIT:RECOVER,again?24:cardMotion&&m->type==M_DAZE?62:38);
}
static void set_mode(int m){
    if(m==1){inspectIndex=-1;effectPage=0;effectPages=1;}
    mode=m;item=0;aiming=false;
    if(m==2)open_items();
}
static bool can_use(void){
    if(item<run.relicN||item>=run.relicN+slots(&run))return false;
    int p=*potion_slot(item-run.relicN);
    if(st!=ST_BATTLE)return p==P_BloodPotion||p==P_EntropicBrew||p==P_FruitJuice;
    if((has_relic(&run,I_BartenderGlass)&&bt.hGlass>=2)||(p==P_Eclipse&&(!bt.burntN||bt.handN>=MAX_HAND)))return false;
    return p&&p!=P_FairyPotion&&!(p==P_SmokeBomb&&room==ROOM_BOSS);
}
#include "inventory.inc"
static void map_items(u32 k,touchPosition tp){
    if((k&KEY_B)||((k&KEY_TOUCH)&&tp.py>=198)){mode=0;return;}
    if(move_item(k,tp))return;
    if(item<run.relicN)return;
    int *p=potion_slot(item-run.relicN),id=*p,m=1+has_relic(&run,I_SacredBark);
    if((k&KEY_X)||((k&KEY_TOUCH)&&in(tp,241,151,76,42)))*p=0;
    else if(can_use()&&((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,80,151,160,42)))){
        *p=0;
        if(id==P_BloodPotion)heal_run(&run,run.maxhp*m/5);
        if(id==P_FruitJuice){run.maxhp+=5*m;heal_run(&run,5*m);}
        if(id==P_EntropicBrew&&!has_relic(&run,I_Sozu))
            for(int i=0;i<slots(&run);i++)if(!*potion_slot(i))*potion_slot(i)=roll_potion(&run);
        if(has_relic(&run,I_ToyOrnithopter))heal_run(&run,5);
        if(run.hp>run.maxhp)run.hp=run.maxhp;
    }else return;
    // Preserve the pre-entry checkpoint until the pending event is resolved.
    if(st==ST_MAP)saved=save_map_checkpoint();
    sound(S_CARD);
}
static void use_item(void){
    int hp[MAX_ENEMIES+1];remember(hp);
    if(!can_use()||!drink(&bt,item-run.relicN,target)){sound(S_REJECT);return;}
    flash=14;set_mode(0);pickIndex=0;sel=0;fix_target(1);effects(hp);
    if(bt.escaped){run.hp=bt.p.hp;enter_map();return;}
    if(battle_result(&bt))after_battle();
}
// Preserve the usual overlap and the visible costs. Only a crowded queue
// needs both halves stacked toward the cursor to expose every order badge.
static int fan_slot(int layer){
    if(intentN&&bt.handN>6)return layer<sel?layer:bt.handN-1-(layer-sel);
    return layer==bt.handN-1?sel:layer+(layer>=sel);
}
static int card_hit(touchPosition tp){
    if(!intentN){
        int hit=-1;float best=100;
        for(int i=0;i<bt.handN;i++){
            float d=fabsf(tp.px-handX[i]);
            if(d<best&&d<=34&&fabsf(tp.py-handY[i])<=48){best=d;hit=i;}
        }
        return hit;
    }
    // An exposed part of a reserved card must never play the card beneath.
    for(int layer=bt.handN-1;layer>=0;layer--){
        int i=fan_slot(layer);
        if(deals[i].span&&deals[i].age<=0)continue;
        float dx=tp.px-handX[i],dy=tp.py-handY[i];
        float co=cosf(handTilt[i]),si=sinf(handTilt[i]);
        if(fabsf(dx*co+dy*si)<=33*handScale[i]&&fabsf(dy*co-dx*si)<=46*handScale[i])
            return queued_at(i)?-1:i;
    }
    return -1;
}
static bool turn_locked(void){return intentN||play_busy()||bt.ending||bt.timeStop||enemyPhase;}
static void request_end(void){
    if(turn_locked()){sound(S_REJECT);return;}
    if(first_playable(&bt)>=0){endWarning=true;sound(S_CLICK);}
    else finish_turn();
}
static void player_input(u32 k,touchPosition tp){
    int pressed;
    if(!mode&&!cardReady&&!aiming&&intentN&&((k&KEY_B)||((k&KEY_TOUCH)&&tp.py>=201&&tp.px<104))){intentN--;focus_free_card();sound(S_CLICK);return;}
    if(endWarning){
        if(k&(KEY_B|(swapXY?KEY_Y:KEY_X))){endWarning=false;return;}
        if((k&KEY_TOUCH)&&in(tp,12,140,144,50))endWarning=false;
        else if((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,164,140,144,50))){
            endWarning=false;if(!turn_locked())finish_turn();
        }
        return;
    }
    if(cardReady){
        if((k&KEY_TOUCH)&&tp.py<197&&(pressed=card_hit(tp))>=0){
            grab_card(pressed,tp);return;
        }
        const CardDef*c=card_def(bt.hand[sel]);
        if((k&KEY_B)||((k&KEY_TOUCH)&&in(tp,0,197,85,43))){cardReady=false;return;}
        if((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,205,197,115,43))){
            cardReady=false;confirm_card();return;
        }
        if(c->targeted){
            if(k&((reverseLR?KEY_R:KEY_L)|KEY_DLEFT))next_target(-1);
            if(k&((reverseLR?KEY_L:KEY_R)|KEY_DRIGHT))next_target(1);
            if((k&KEY_TOUCH)&&tp.py>=197&&tp.px>=85&&tp.px<205)next_target(tp.px<145?-1:1);
        }
        return;
    }
    if(mode==4){orb_input(k,tp);return;}
    if(mode){
        if(mode==1&&inspectIndex<0&&bt.slots&&((k&KEY_X)||((k&KEY_TOUCH)&&in(tp,10,159,145,35)))){
            mode=4;orbIndex=0;sound(S_HOVER);return;
        }
        if((k&KEY_B)||(k&(mode==3&&swapXY?KEY_X:KEY_Y))||((k&KEY_TOUCH)&&tp.py>=198)){set_mode(0);return;}
        int dir=(k&(KEY_DLEFT|KEY_L))?-1:(k&(KEY_DRIGHT|KEY_R))?1:0;
        if(mode==3&&bt.handN)sel=(sel+bt.handN+dir)%bt.handN;
        if(mode==1){
            if(effectPages>1&&((k&(KEY_A|KEY_DUP|KEY_DDOWN))||((k&KEY_TOUCH)&&tp.py>=158))){
                effectPage=(effectPage+((k&KEY_DUP)?effectPages-1:1))%effectPages;
                return;
            }
            if(k&KEY_TOUCH)dir=tp.px<160?-1:1;
            if(dir)effectPage=0;
            if(dir)do{
                int pos=inspectIndex<0?0:visual_slot(inspectIndex)+1;
                pos=(pos+dir+bt.eN+1)%(bt.eN+1);
                inspectIndex=!pos?-1:throne_room()?pos%bt.eN:pos-1;
            }while(inspectIndex>=0&&!bt.e[inspectIndex].alive);
        }
        if(mode==2){
            if(target_potion()&&((k&(KEY_L|KEY_R))||((k&KEY_TOUCH)&&in(tp,0,150,75,45)))){
                next_target(k&(reverseLR?KEY_R:KEY_L)?-1:1);return;
            }
            if(move_item(k,tp)||item<run.relicN)return;
            if((k&KEY_X)||((k&KEY_TOUCH)&&in(tp,241,151,76,42))){*potion_slot(item-run.relicN)=0;return;}
            if((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,80,151,160,42)))use_item();
        }
        return;
    }
    if(aiming){
        if((k&KEY_B)||dragSlot!=sel||sel>=bt.handN||bt.hand[sel]!=dragId){
            aiming=false;target=dragTarget;fix_target(1);return;
        }
        if(hidKeysHeld()&KEY_TOUCH){
            bool wasLive=drag_live();
            lastTouch=tp;
            if(!drag_live())return;
            if(!wasLive)aimSince=tick;
            if(card_def(dragId)->targeted){
                int closest=999;
                for(int i=0;i<bt.eN;i++)if(targetable(bt.e+i)){
                    int d=abs((int)tp.px-(visual_slot(i)*320+160)/bt.eN);
                    if(d<closest){target=i;closest=d;}
                }
            }
        }else{
            // The release sample itself has no coordinates on 3DS.
            bool play=drag_live()&&(!card_def(dragId)->targeted||
                      (target>=0&&target<bt.eN&&targetable(bt.e+target)));
            aiming=cardReady=false;
            if(play){
                handX[sel]=drag_x();
                handY[sel]=fmaxf(50,lastTouch.py);
                confirm_card();
            }else{target=dragTarget;fix_target(1);}
        }
    }else if(k&KEY_DUP)set_mode(1);
    else if(k&KEY_DDOWN){if(!intentN)set_mode(2);else sound(S_REJECT);}
    else if((k&(swapXY?KEY_X:KEY_Y))&&bt.handN)set_mode(3);
    else if(k&(KEY_DLEFT|KEY_DRIGHT)){
        int step=k&KEY_DLEFT?-1:1;
        for(int distance=1;distance<bt.handN;distance++){
            int i=(sel+bt.handN+step*distance)%bt.handN;
            if(!queued_at(i)){sel=i;break;}
        }
    }
    else if((k&KEY_A)&&bt.handN&&!queued_at(sel)){cardReady=true;aimSince=tick;sound(S_HOVER);}
    else if(k&(swapXY?KEY_Y:KEY_X))request_end();
    else if(k&KEY_TOUCH){
        if(tp.py>=203){
            if(tp.px<63)set_mode(1);
            else if(tp.px<135){if(!intentN)set_mode(2);else sound(S_REJECT);}
            else if(tp.px<206){if(bt.handN&&!queued_at(sel)){cardReady=true;aimSince=tick;}}
            else request_end();
        }else if(in(tp,286,60,34,34))open_browser(BURNT_PILE);
        else if(tp.py>=64&&tp.py<94&&tp.px<60)open_browser(tp.px<30?DRAW_PILE:DISCARD_PILE);
        else if(bt.slots&&in(tp,0,0,72,65)){set_mode(4);orbIndex=0;}
        else if(tp.py<57&&bt.handN)set_mode(3);
        else if((pressed=card_hit(tp))>=0){
            grab_card(pressed,tp);
        }
    }
}
// While a multi-hit effect resolves, allow only hand navigation and reservation.
static void buffer_input(u32 k,touchPosition tp){
    if(enemyPhase||bt.pick||bt.timeStop||bt.ending||mode||endWarning||!bt.handN||battle_result(&bt))return;
    if(!cardReady&&!aiming&&(tp.py<92||tp.py>=198)&&!(intentN&&tp.py>=201&&tp.px<104))k&=~KEY_TOUCH;
    if(k||aiming)player_input(k&(KEY_A|KEY_B|KEY_L|KEY_R|KEY_DLEFT|KEY_DRIGHT|KEY_TOUCH),tp);
}
static void battle_step(u32 k,touchPosition tp){
    if(intro||outro){
        bool skip=k&(KEY_TOUCH|KEY_A);
        if(intro){
            if((skip||intro==duration(50))&&intro>=duration(50)&&bt.orbN){
                sound(S_CH_LIGHTNING+bt.orbs[0].kind-1);
                for(int j=0;j<bt.orbN;j++)
                    flashes[flashIndex++%6]=(OrbFlash){.life=duration(32),.slot=j,.kind=bt.orbs[j].kind,.channel=true};
            }
            if(skip)intro=0;else intro--;
        }
        else if(!--outro)settle_battle();
        return;
    }
    // Test the lock before advancing time. A press on the last busy frame
    // is consumed and cannot stall dispatch or spill into the next turn.
    if(!mode&&!cardReady&&!aiming&&!bt.pick&&!endWarning&&turn_locked()){
        k&=~(swapXY?KEY_Y:KEY_X);
        if(tp.py>=201&&tp.px>=205)k&=~KEY_TOUCH;
    }
    if(fxTime||cardTail.left){
        int dt=tempo==0&&tick%5==0?0:tempo==2&&tick%2?2:1;
        cardTail.left=cardTail.left>dt?cardTail.left-dt:0;
        if(fxTime){
            fxTime=fxTime>dt?fxTime-dt:0;
            // Never shorten the killing blow or the transition to rewards.
            if(battle_result(&bt)){if(!fxTime)after_battle();return;}
            if(fxTime&&fxTime<=FX_TAIL&&!pending_strikes(&bt))fade_card_fx();
        }
    }
    if((aiming||cardReady)&&sel>=bt.handN)aiming=cardReady=false;
    if(orb_busy()){
        if(bt.orbPhase!=ORB_START&&bt.orbPhase!=ORB_END)buffer_input(k,tp);
        if(orbWait&&--orbWait)return;
        if(pulse_next(&bt)){
            orbWait=duration(bt.orbEvoke||bt.orbKind==O_LIGHTNING?23:19);
            return;
        }
        int phase=bt.orbPhase;
        finish_orbs(&bt);
        if(battle_result(&bt)){enemyPhase=PLAYER;after_battle();return;}
        if(phase==ORB_START){sel=bt.handN/2;fix_target(1);flash=12;}
        return;
    }
    if(splashTime)splashTime--;
    if(pending_strikes(&bt)){
        buffer_input(k,tp);
        if(waveTimer>0&&--waveTimer){
            if(waveAge&&bt.waves&&waveTimer<=duration(10)&&card_def(bt.waveCard)->type==T_ATTACK)pulse=duration(20);
            return;
        }
        int hp[MAX_ENEMIES+1];remember(hp);
        int id=bt.waitingReplay&&bt.queueN?bt.queue[bt.queueN-1].card:bt.waveCard;
        int orbBefore=bt.orbSerial,chBefore=bt.channelSerial;
        bool bounced=bt.waves&&BASE(bt.waveCard)==G_BOUNCING_FLASK;
        if(bounced)splashTarget=bt.flaskTo;
        // Channel pulses recycle the hit buffer. Preserve the preceding strike
        // so Meteor Strike can land while its first plasma sphere appears.
        if(!waveAge&&bt.waves&&bt.waveTarget==WAVE_CHANNEL&&fxTime&&bt.hitCount)
            fade_card_fx();
        advance_strike(&bt);
        if(bounced){splashTime=duration(22);sound(S_DEBUFF);}
        effects(hp);
        if(BASE(played)!=BASE(id)){played=id;playedCost=card_cost(&bt,id);}
        waveAge++;
        fxSpan=54;fxTime=40;fxStep=0;
        for(int j=0;j<bt.hitCount;j++)damage[bt.hitTarget[j]+1]=0;
        bool orbWave=bt.orbSerial!=orbBefore||bt.channelSerial!=chBefore;
        if(!orbWave&&!bounced){sound(slot5_card(id)?hermit_cue(BASE(id),waveAge):style(BASE(id))==CRUSH?S_IMPACT:S_CUT);pulse=card_def(id)->type==T_ATTACK?duration(20):0;}else pulse=0;
        waveTimer=duration(pending_strikes(&bt)?(orbWave?23:27):14);
        if(bt.waves&&BASE(bt.waveCard)==G_BOUNCING_FLASK)
            waveTimer=flaskSpan=duration(bt.flaskFrom<0?32:25);
        fix_target(1);
        if(sel>=bt.handN)sel=bt.handN?bt.handN-1:0;
        return;
    }
    if(waveAge&&fxTime>25){buffer_input(k,tp);return;}
    if(bt.pick){intentN=0;cardReady=aiming=false;update_pick(k,tp);return;}
    if(enemyPhase){advance_turn();return;}
    if(bt.ending||bt.timeStop){if(!play_busy())finish_turn();return;}
    if(intentN&&!play_busy()&&!cardReady&&!aiming&&!mode&&!endWarning&&!k){
        dispatch_card();return;
    }
    player_input(k,tp);
    if(!fxTime&&battle_result(&bt))after_battle();
}
static void intent(const Enemy*,int,int,bool);
static int intent_icon(const Enemy*);
static int attack_modifier(const Enemy*);
static float notice_pulse(int actor,int icon);
#include "status.inc"
#include "notices.inc"
#include "poses.h"
#include "extra_motion.h"
#ifndef UI_TEST
#include "rig.h"
static bool bonesOn=true,rigFallback;
static float rig_idle(int id){
    int n=extraTicks[id-45][0];return (tick%n)/(float)n;
}
#endif
#include "contacts.h"
#include "orbit.inc"
_Static_assert(sizeof sole==DIALOG_FONT-POSE0_0_0,"One contact offset per baked pose");
// Contact at t=0. Wind up briefly, accelerate, then settle back on the floor.
static float ease01(float f){
    f=clamp(f,0,1);return f*f*(3-2*f);
}
static float thrust(float t){
    if(t<0)return 1.12f*ease01((t+8)/8)-.12f*ease01((t+14)/6);
    return 1-ease01(t/18);
}
static float hero_thrust(void){
    if(!pulse||!fxTime||st!=ST_BATTLE)return 0;
    if(waveAge&&bt.waves&&waveTimer<=duration(10))return thrust(-10.f*waveTimer/duration(10));
    return thrust(fxSpan-fxTime-14);
}
// A repeat starts at contact. Finish that swing, pass through idle and
// wind up to the next contact, using the same clock as enemy_step.
static float foe_action_phase(float contact){
    float q=clamp(1-phaseTime/(float)phaseLength,0,1);
    if(enemyPhase==WINDUP)return contact*q;
    if(enemyPhase==RECOVER)return contact+(1-contact)*q;
    float cycle=contact+q;
    return cycle>=1?cycle-1:cycle;
}
static float foe_thrust(void){
    float remaining=phaseTime/(float)phaseLength;
    float a=enemyPhase==RECOVER?0:thrust(-remaining*(enemyPhase==WINDUP?38:24));
    if(enemyPhase!=WINDUP)a+=thrust((1-remaining)*(enemyPhase==RECOVER?38:18));
    return a;
}
#include "metrics.h"
#include "ground.inc"
#include "wing_particles.inc"
static void draw_pose(int actorId,int key,float phase,int index,float x,float y,int w,int h,float alpha,bool flying,int kind){
    bool mirror=st==ST_BATTLE&&surrounded()&&!index&&!bt.facing;
    if(!index&&slot5_run(&run)){
#ifndef UI_TEST
        // Keep the tested 3DS scale. The Hermit is taller than the Ironclad.
        float size=h*1.07f;
        // In the idle rig the boots sit 28 source units to the right of
        // the mesh midpoint. Align those boots with the Silent's anchor.
        x-=(mirror?-1.f:1.f)*size*(28.f/258.f);
        int clip=key==1?(ruggedImpact?2:1):0;
        if(bonesOn&&rig_draw(RIG_HERMIT,clip,(tick%100)/100.f,phase,x,y,mirror?-size:size,size,alpha)){
            // Downfall uses the bone of the eye slot. Sample the already
            // blended pose so impact motion and the mirrored eye stay aligned.
            float ex,ey;
            if(!softFx&&rig_socket(RIG_HERMIT,0,&ex,&ey)){
                float glow=.5f+.5f*sinf(tick*.094f),d=size*(.074f+.028f*glow);
                paint(FX_shine2,ex-d/2,ey-d/2,d,d,tick*.015f,0xff6741,alpha*(.42f+.4f*glow));
            }
            return;
        }
        rigFallback=true;
#endif
        paint(HM_BUTTON,x-h*.48f,y-h,h,h,0,WHITE,alpha);
        return;
    }
    if(!index&&run.silent){
        // The staff shifts the rig bounds 37 units right of the planted foot.
        // Move only the pose, keeping the shadow and effects on the actor anchor.
#ifndef UI_TEST
        float poseX=x;
        if(run.silent==3){
            w=roundf(h*(464.f/277.f));
            poseX+=(mirror?-1.f:1.f)*h*(37.f/277.f);
        }
        int rig=run.silent==3?RIG_WATCHER:run.silent==2?RIG_DEFECT:RIG_SILENT;
        // Keep the loop continuous through attacks and hit reactions.
        float idle=rig_idle(rig);
        if(rig==RIG_DEFECT)idle=(tick%300)/300.f;
        if(bonesOn&&rig_draw(rig,key==1?1:0,idle,phase,poseX,y,mirror?-w:w,h,alpha))return;
        if(bonesOn)rigFallback=true;
#endif
        if(run.silent==2){
            float bob=2.4f*sinf(tick*.063f);
            h+=roundf(bob-4*hero_thrust());
            w=roundf(h*(124.f/116.f));
        }
        if(run.silent==3){
            // The cropped fallback has different margins (104 x 80, foot x=44).
            w=roundf(h*104.f/80.f);x+=(mirror?-1.f:1.f)*h*.10f;
        }
        sprite_fade(run.silent==3?WATCH_IDLE:run.silent==2?DEFECT_IDLE:SILENT_IDLE,x,y,mirror?-w:w,h,alpha);
        return;
    }
    if(kind>=WALKER){
        int id=kind-1;
#ifndef UI_TEST
        bool first=kind==AWAKENED&&index>0&&st==ST_BATTLE&&bt.e[index-1].phase<2;
        int n=extraTicks[id-45][key==3||first?3:0];if(n<1)n=extraTicks[id-45][0];
        float idle=((tick+index*49u)%n)/(float)n;
        if(kind==AWAKENED&&index>0&&st==ST_BATTLE&&!first&&motion[index-1].change){
            key=RIG_RISE;
            phase=clamp(1-motion[index-1].change/(float)duration(27),0,1);
        }
        RigLayer layer=kind==AWAKENED&&key!=3&&!first&&wingAge>0?wing_particles:NULL;
        if(bonesOn&&rig_layered(id,first?key|RIG_BASE_FIRST:key,idle,phase,x,y+(flying?-5.f:rig_landing(kind,first?3:key,w,h)),w,h,alpha,layer))return;
        if(bonesOn)rigFallback=true;
#endif
        sprite_fade(IDLE_45+id-45,x,y-(flying?5:0),w,h,alpha);
        return;
    }
    const Motion *row=poses[actorId];
#ifndef UI_TEST
    if(bonesOn){
        const Motion *loop=&row[key==3?3:0];
        if(!loop->ticks)loop=row;
        float idle=((tick+index*49u)%loop->ticks)/(float)loop->ticks;
        if(rig_draw(actorId,key,idle,phase,x,y+(flying?(kind==BYRD?-6.f:-13.f):index?rig_landing(kind,key,w,h):0),mirror?-w:w,h,alpha))return;
        rigFallback=true;
    }
#endif
    const Motion *clip=&row[key];
    if(!clip->n)clip=row;
    int k=phase<0?((tick+index*49u)%clip->ticks)*clip->n/clip->ticks:(int)clamp(phase*clip->n,0,clip->n-1);
    // The Ironclad's prerendered frames include the full blade and a
    // different amount of padding. Match his visible idle height to the rig.
    float scale=fminf((index?w:w*1.08f)/clip->w,h/clip->h);
    if(index&&(kind==6||kind==7)){
        // Opaque body heights in the 126px fallback cells.
        scale=h/(kind==6?98.f:67.f);
        x+=h*(kind==6?-.02f:.026f);
    }
    if(!index){
        // The feet are 16.5 px right of the midpoint in all 107 idle frames.
        x+=(mirror?-1.f:1.f)*(.22f*w-16.5f*scale);
    }
    int id=clip->start+k;
    // The lowest opaque pixel, not the edge of the animation canvas, touches the floor.
    float dy=flying||kind==COLLECTOR?clip->dy:sole[id-POSE0_0_0];
    if(flying)dy-=kind==BYRD?6:13;
    float bottom=y+dy*scale;
    sprite_fade(id,x+(mirror?-1:1)*clip->dx*scale,bottom,(mirror?-126:126)*scale,126*scale,alpha);
    warm_clip(clip->start,clip->n,k);
}
static void old_orbit(int kind,int x,int y,int w,int h,int index){
    if(kind==BRONZE_ORB){
        art(BRONZE_ART,x-w*.5f,y-h+2*sinf(tick*.052f+index),w,h);return;
    }
    if(kind==HEXA){
        float k=fminf(h/106.f,w/130.f);
        sprite(GHOST_shadow,x,y+7*k,w,28*k);
        for(int j=0;j<3;j++)paint(GHOST_plasma1+j,x-51*k,y-104*k,102*k,102*k,tick*.004f*(j-1),0xc1ff91,.83f);
        sprite(GHOST_core,x,y-22*k,61*k,61*k);
        for(int j=0;j<6;j++){
            float a=j*1.0472f+tick*.003f;
            paint(FIRE0+(tick/9+j)%6,x+(cosf(a)*54-10)*k,y+(-65+sinf(a)*47)*k,20*k,27*k,0,0x93ff80,.95f);
        }
        return;
    }
}
// The field scale is anchored to the Ironclad's 95 px idle rig (231 units).
// Silent and Defect use the same scale. The upright Watcher has a much
// taller rig (277 units), so compress the height difference on the 240p field.
static const int fieldHeight[4]={95,91,84,100};
static void actor(int kind,float x,float y,int w,int h,int index){
    // The sword occupies much of the Ironclad bounding box. Keep his feet anchored.
    if(!index){
        int ref=run.silent?72:73;
        int size=fieldHeight[run.silent];
        w=(w*size+ref/2)/ref;h=(h*size+ref/2)/ref;
        if(!run.silent&&!slot5_run(&run)&&st!=ST_BATTLE)x+=5;
    }
    bool flying=kind==DAGGER||kind==HEART_BOSS||kind==WALKER||kind==BRONZE_ORB||kind==SPHERE||kind==HEXA||kind==8||
        (kind==BYRD&&index&&bt.e[index-1].wings);
    if(kind==BYRD&&!flying)kind=BYRD_DOWN;
    FoeMotion *m=index&&st==ST_BATTLE?motion+index-1:NULL;
    float opacity=1;
    bool changingFlight=m&&m->change&&!m->death&&m->from.alive&&
        ((kind==BYRD_DOWN&&m->from.kind==BYRD)||(kind==BYRD&&m->from.kind==BYRD_DOWN));
    float shadowY=y+(kind==BYRD?BYRD_LIFT:0);
    bool curling=m&&m->change&&!m->death&&m->from.alive&&m->from.kind==kind&&
        (kind==GREEN_LOUSE||kind==1)&&m->from.key!=form_key(bt.e+index-1);
    if(m&&m->death){
        float t=1-m->death/(float)duration(44);
        opacity=clamp((1-t)*1.56f,0,1);
        float falling=ease01(t);
        if(!softFx)for(int j=0;j<3;j++){
            float age=clamp((t-.08f*j)*1.3f,0,1);
            float span=fminf(w,h)*(.29f+.49f*age);
            float cx=x+(j-1)*w*(.13f+.16f*age),cy=y-h*(.21f+.45f*age+.09f*j);
            paint(FX_env_death1+(kind+j)%6,cx-span*.5f,cy-span*.5f,span,span,
                  (j-1)*age*.5f,0xd6c3ad,.64f*sinf(age*3.14159f));
        }
        if(flying)y+=10*falling;
        h=roundf(h*(1-.25f*falling*falling));
        if(!softFx)for(int j=0;j<6;j++){
            float a=clamp(t*1.4f-j*.07f,0,1);
            paint(FX_glowSpark,x+w*(j*.155f-.4f),y-h*(.21f+.7f*a),4,9,0,0xffd795,.6f*sinf(a*3.14f));
        }
        if(kind==HEXA||kind==BRONZE_ORB){w=fmaxf(1,w*opacity);h=fmaxf(1,h*opacity);}
    }else if(changingFlight){
        // Both forms occupy one slot. Switch meshes at ground contact so
        // a knockdown never submits two overlapping skeletons per bird.
        float t=clamp(1-m->change/(float)duration(27),0,1);
        float fall=flying?1-t:t;
        float descent=clamp(fall/.62f,0,1);
        if(fall<.62f?kind==BYRD_DOWN:kind==BYRD){
            kind=m->from.kind;w=m->from.w;h=m->from.h;
        }
        flying=kind==BYRD;
        if(flying)y=shadowY-BYRD_LIFT+(BYRD_LIFT+6)*descent*descent;
        else y=shadowY-3*sinf((fall-.62f)*3.14159265f/.38f);
        float fold=clamp(1-fabsf(fall-.62f)*4,0,1);
        w=roundf(w*(1-.16f*fold));h=roundf(h*(1-.24f*fold));
    }else if(curling){
        // Curl Up can trigger on every louse at once. Fold a single grounded
        // mesh through the pose swap instead of drawing both forms per enemy.
        float t=clamp(1-m->change/(float)duration(27),0,1);
        float fold=sinf(t*3.14159265f);
        h=roundf(h*(1-.24f*fold));
        w=roundf(w*(1-.11f*fold));
    }else if(m&&m->change&&kind!=AWAKENED){
        float t=1-m->change/(float)duration(m->split?34:27),q=ease01(t);
        FoePose f=m->from;
        if(f.alive&&(!m->split||m->parent)){
            float squash=sinf(t*3.14159f);
            draw_pose(f.kind,f.key,-1,index,m->split?f.x:x,y,f.w*(1+.09f*squash),
                      f.h*(1-.20f*squash),1-q,f.kind==BYRD,f.kind);
        }
        opacity=q;
        h=roundf(h*(1-(m->split?.46f:.21f)*(1-q)));
        if(m->split)w=roundf(w*(.60f+.40f*q));
    }
    if(index&&(kind==6||kind==7)){
        // Center the torso on the target. Allow the whip and net outside
        // the body box, even when the encounter has three narrow lanes.
        w=ceilf(h*(kind==6?259.f/205.f:371.f/202.f));
        x-=h*(kind==6?.20f:.012f);
    }
    if(index)foe_shadow(kind,index-1,x,kind==BYRD||kind==BYRD_DOWN?shadowY:y,w,h,opacity,flying);
    else{
        bool hermit=slot5_run(&run);
        float footprint=hermit?h*.64f:w*(run.silent?.65f:.72f);
        float anchor=x+(run.silent||hermit?0:w*(st==ST_BATTLE&&surrounded()&&!bt.facing?-.22f:.22f));
        if(!run.silent&&!hermit)for(int side=-1;side<=1;side+=2)
            paint(GLOW,anchor+(side*.20f-.15f)*w,y-5,w*.30f,9,0,0x050309,.89f);
        paint(GLOW,anchor-footprint*.76f,y-8,footprint*1.52f,19,0,0x060309,.86f);
        paint(GLOW,anchor-footprint*.53f,y-4,footprint*1.06f,10,0,0x080305,.85f);
    }
    if(kind==DAGGER)paint(GLOW,x-38,y-54,76,60,0,0xa9f740,.34f+(softFx?0:.08f*sinf(tick*.06f+index)));
    if(kind==BRONZE_ORB||kind==HEXA){
        if(kind==BRONZE_ORB)w=roundf(h*39.f/128);
#ifndef UI_TEST
        if(bonesOn||kind==HEXA)
#endif
        {
            float action=-1;
            if(st==ST_BATTLE&&enemyIndex==index-1&&enemyPhase>=WINDUP&&enemyPhase<=RECOVER){
                action=foe_action_phase(.5f);
            }
            orbit_draw(kind,x,y,w,h,index,action);return;
        }
        old_orbit(kind,x,y,w,h,index);return;
    }
    int actorId=index?kind:24,key=0;
    const Motion *row=kind>=WALKER?NULL:poses[actorId];
    float phase=-1,alpha=1;
    int since=1000;
    if(st==ST_BATTLE){
        if(index)key=form_key(bt.e+index-1);
        if(index&&enemyIndex==index-1&&enemyPhase>=WINDUP&&enemyPhase<=RECOVER){
            int type=ENEMIES[bt.e[index-1].kind].moves[actionMove].type;
            int clip=type==M_ATTACK?2:type==M_DRAIN||type==M_BUFF?4:0;
            if(kind==2&&!actionMove)clip=2;
            if(kind==AWAKENED)clip=actionMove==0?2:actionMove==3||actionMove==4?4:0;
            if(kind==DARKLING&&actionMove!=1)clip=0;
            if(kind==CHAMP&&actionMove==6)clip=2;
            if((kind==STAB_BOOK||kind==SNECKO)&&actionMove==1)clip=4;
            if(clip&&(row?row[clip].n:extraTicks[kind-WALKER][clip])){
                key=clip;
                phase=foe_action_phase(.53f);
            }
        }
        if(impact&&damage[index]>0)since=32-impact;
        for(int j=0;index&&fxTime&&j<bt.hitCount;j++)if(bt.hitTarget[j]==index-1&&bt.hitDamage[j]>0){
            int age=fxSpan-fxTime-j*fxStep-14;
            if(age>=0&&age<since)since=age;
        }
        // Reflected damage still flashes, but cannot pin a swinging enemy in hit-stun.
        if(phase<0){
            if(since<23&&(row?row[1].n:extraTicks[kind-WALKER][1])){key=1;phase=since/23.f;}
            else if(since<16&&shake&&kind!=COLLECTOR)x+=(index?1:-1)*(int)(4*sinf(since*.24f)*expf(-since*.095f));
        }
        if(changingFlight){key=0;phase=-1;}
        if(curling){
            key=m->change*2>duration(27)?m->from.key:form_key(bt.e+index-1);
            phase=-1;
        }
        if(index)alpha=opacity;
    }
    draw_pose(actorId,key,phase,index,x,y,w,h,alpha,flying,kind);

}
static void reticle(int x,int y,int w,int h,unsigned color){
    float pad=4+sinf(tick*.12f)*1.6f;
    for(int j=0;j<4;j++){
        int a=j==0||j==3?-1:1,b=j<2?-1:1;
        int xx=x+a*(w*.5f+pad),yy=y+b*(h*.5f+pad);
        paint(GLOW,xx-13,yy-13,26,26,0,color,.8f);
        paint(RETICLECORNER,xx-7,yy-7,15,15,j*1.5707963f,0xffffff,.97f);
    }
}
static int intent_icon(const Enemy*e){
    if(e->hStunned)return HM_POW_stun;
    Move m=enemy_intent(e);
    if(awakening(e))return 0;
    if(m.type==M_ATTACK)return SWORD;
    if(m.type==M_BLOCK)return SHIELD;
    if(e->kind==SNECKO&&e->move==0)return DEBUFF;
    if(m.type==M_BUFF||m.type==M_WAKE)return BUFF;
    if(m.type==M_SLEEP||m.type==M_CHARGE||m.type==M_ESCAPE||m.type==M_SPLIT)return 0;
    return DEBUFF;
}
static int attack_modifier(const Enemy*e){
    int k=e->kind,a=e->move;
    if((k==5&&a==2)||(k==SPHERE&&a==3))return SHIELD;
    if((k==AWAKENED&&a==4)||(k==3&&a==2)||(k==7&&a==2)||(k==6&&a==1)||k==15||k==TASKMASTER||
       (k==CHOSEN&&a==2)||(k==SPHERE&&a==1)||(k==TIME_EATER&&a==1)||
       (k==HEXA&&(a==2||a==4||a==7||a==8))||(k==12&&a==2)||(k==13&&a==2)||
       ((k==19||k==SPIKE_L||k==WALKER||k==DAGGER||k==DECA)&&!a))return DEBUFF;
    return 0;
}
static void intent(const Enemy *e,int x,int y,bool detail){
    if(has_relic(&run,I_RunicDome))return;
    Move m=enemy_intent(e);
    int icon=intent_icon(e);
    if(icon==HM_POW_stun){art(icon,x-9,y,19,19);return;}
    if(icon==SWORD){
        int dam=intent_damage(&bt,e,m.val);
        if((e->kind==SPIRE_SHIELD||e->kind==SPIRE_SPEAR)&&surrounded()&&e!=bt.e+bt.facing&&bt.e[bt.facing].alive)dam=dam*3/2;
        int secondary=attack_modifier(e);
        int size=bt.eN>3&&!detail?13:17;
        char value[24];ui_print(value,sizeof value,m.hits>1?"%dx%d":"%d",dam,m.hits);
        int left=x-(21+measure(value,size,false))/2;
        art(SWORD,left,y,21,21);
        if(secondary)art(secondary,left-3,y+11,12,12);
        lines(left+21,y+2,size,WHITE,0,value,true);
    }else if(icon){
        art(icon,x-11,y,22,22);
        if(e->kind==DARKLING&&e->move==2&&e->difficulty>=17)art(BUFF,x+3,y+9,14,14);
    }
    else center(x,y+1,19,AMBER,awakening(e)?"???":"?");
}
static void spirit_fire(float x,float y,int phase,float size){
    float f=tick*.082f+phase,pulse=.93f+.07f*sinf(f);
    paint(GLOW,x-21*size,y-29*size,42*size,45*size,0,0x22ffab,.54f*pulse);
    for(int j=0;j<3;j++){
        float h=(j==1?26:16)*size*(.94f+.13f*sinf(f+j*2.8f));
        float w=(j==1?17:10)*size,drift=(j-1)*size*4;
        paint(FIRE0+((tick/6+phase+2*j)%6),x+drift-w/2,y-h+2,w,h,
              .14f*sinf(f+j),j==1?0x6effc5:0x1fff82,.83f);
        if(!softFx){
            float t=fmodf(tick/41.f+phase*.39f+j*.33f,1);
            paint(FX_glowSpark,x+drift+sinf(f+j)*3*size-2,y-(8+23*t)*size,4,6,0,0x88ffd9,.92f*sinf(t*3.14f));
        }
    }
    paint(GLOW,x-5*size,y-10*size,10*size,14*size,0,0xe3ffc3,.95f);
}
static void eye_fire(float x,float y,int seed,u32 color){
    float pulse=.84f+.15f*sinf(tick*.09f+seed);
    paint(GLOW,x-6,y-5,12,10,0,color,pulse*.87f);
    paint(GLOW,x-2,y-1.7f,4,3.4f,0,0xe6ffcd,1);
    if(!softFx)for(int j=0;j<2;j++){
        float q=fmodf(tick*.038f+seed*.28f+j*.5f,1);
        paint(FX_glowSpark,x-1.6f+q*sinf(5*q+seed)*2,y-4-10*q,3.2f,6,0,color,(1-q)*pulse);
    }
}
static void enemy_size(const Enemy*e,int*w,int*h){
    int k=e->kind;
    if(k==AWAKENED){*w=roundf(wingWidth);*h=roundf(.47f*wingWidth);return;}
    if(k==2&&awakened_room()){*w=64;*h=74;return;}
    if(k==6||k==7){*w=46;*h=71;return;}
    if(k==HEXA){*w=144;*h=146;return;}
    if(k==BRONZE_ORB){*w=15;*h=49;return;}
    if(k==AUTOMATON){*w=78;*h=128;return;}
    if(k==DAGGER){*w=46;*h=38;return;}
    if(k==REPTOMANCER){*w=62;*h=91;return;}
    if(k==HEART_BOSS){*w=136;*h=166;return;}
    if(k==BYRD&&!e->wings)k=BYRD_DOWN;
    int model=k>=WALKER?k-1:k;
    float width=naturalSize[model][0],height=naturalSize[model][1];
    float cap=bt.eN==5?53:bt.eN==4?68:bt.eN==3?93:bt.eN==2?124:192;
    if(k==COLLECTOR)cap=115;
    if(k==BYRD)cap=fminf(cap,106);
    // Very small enemies still need a visible silhouette above the health bar.
    float scale=fminf(fminf(cap/width,(k==COLLECTOR?118:141)/height),fmaxf(1.34f,31/height));
    *w=roundf(width*scale);*h=roundf(height*scale);
}
static float effect_height(int t){
    int w,h;enemy_size(bt.e+t,&w,&h);
    return foe_bottom(t)-h*.53f;
}
#include "orb_ui.inc"
static void torch_light(int x,int seed){
    if(softFx){
        paint(FIRE0+(tick/9+seed*3)%6,x-9,64,18,25,0,0xffdc83,.98f);
        return;
    }
    float t=tick*.079f+seed*4;
    float pulse=(sinf(t)+.45f*sinf(2.43f*t)+.23f*cosf(4.6f*t))*(softFx?.18f:.58f);
    float h=25+3*pulse;
    paint(GLOW,x-84,2,168,154,0,0xff771b,.27f+.048f*pulse);
    paint(GLOW,x-34,31,68,93,0,0xff9b27,.38f+.08f*pulse);
    paint(GLOW,x-9,82,18,12,0,0xff7f21,.76f);
    paint(FIRE0+(tick/8+seed*3)%6,x-9,89-h,18,h,0,0xffda78,.99f);
    paint(GLOW,x-9,67,18,23,0,0xffef9c,.78f);
    if(!softFx)for(int j=0;j<2;j++){
        float u=((tick+47*j+seed*12)%97)/97.f;
        float px=x+sinf(u*7+j)*u*15,py=79-u*54;
        float alpha=sinf(u*3.14159f);
        paint(GLOW,px-4,py-5,8,10,0,0xff962b,alpha*.48f);
        paint(GLOW,px-1.5f,py-2,3,4,0,0xffdf89,alpha);
    }
}
#include "enemy_lines.h"
// Pick once from the acting move. Dialogue never consumes combat RNG.
static int battle_line(int kind,int move,int turn){
    switch(kind){
    case 2:if(!move)return run.floor%2?SayCultist0:SayCultist1;break;
    case 3:if(!move)return SayGremlinNob0;break;
    case 4:if(move==4)return SayTheGuardian1;
        if(move==3)return SayTheGuardian2;
        if(move==0)return turn==1?SayTheGuardian0:SayTheGuardian3;
        break;
    case 9:if(move==3&&turn>=1&&turn<=3)return SayLagavulin1+turn-1;break;
    case 11:if(turn==1)return SayLooter0;
        if(move==2)return SayLooter2;
        if(move==4)return SayLooter3;
        break;
    case WIZARD:if(move==1)return SayGremlinWizard2;
        if(turn==1)return SayGremlinWizard1;
        break;
    case SLIME_BOSS:if(move==1)return SaySlimeBoss0;break;
    case BYRD:if(move==1&&enemyIndex==0)return SayByrd0;break;
    case CHOSEN:if(move==1)return SayChosen0;break;
    case SPHERE:if(!move)return SaySphericGuardian0;break;
    case MUGGER:if(turn==1)return SayMugger0;
        if(move==4)return SayMugger1;
        break;
    case GREMLIN_LEADER:if(move==2)return SayGremlinLeader2;
        if(move==1)return turn%2?SayGremlinLeader1:SayGremlinLeader0;
        break;
    case CHAMP:if(move==4)return SayChamp0+(turn/4)%4;
        if(move==5)return SayChamp4;
        if(move==6)return turn%2?SayChamp6:SayChamp7;
        break;
    case COLLECTOR:if(move==3)return SayTheCollector0;break;
    case ROMEO:if(turn==1)return SayBanditLeader0;break;
    case WALKER:if(turn==1)return SayOrbWalker0;break;
    case MAW:if(turn==1)return SayMaw0;break;
    case GIANT:if(turn==1)return SayGiantHead2;
        if(turn==4)return SayGiantHead0;
        if(turn==5)return SayGiantHead1;
        if(turn==8)return SayGiantHead3;
        break;
    case TIME_EATER:if(move==3)return SayTimeEater1;
        if(turn==1)return run.silent==1?SayTimeEater2:SayTimeEater0;
        break;
    }
    return -1;
}
// Both panels sample the same travelling marks. Distances are relative to the hinge.
static float drag_y(void){return fmaxf(50,lastTouch.py);}
static float aim_seam(void){return aiming?40+drag_x():200;}
static void aim_mark(float x,float y,float angle,float h,u32 color,float opacity){
    float w=h*.9f;
    paint(HUD_reticleArrow,x-w/2-1,y-h/2,w+2,h+2,angle,0x260e20,opacity*.82f);
    paint(HUD_reticleArrow,x-w/2,y-h/2,w,h,angle,color,opacity);
}
static float arrow_phase(void){
    return softFx?8.f:((tick-aimSince)%24)*(16.f/24);
}
static float arrow_fade(void){return softFx?1:ease01((tick-aimSince+1)/7.f);}
static void aim_upper(int heroX,bool self){
    int w=88,h=run.silent==3?92:82;
    if(!self)enemy_size(bt.e+target,&w,&h);
    float x0=aim_seam(),cx=self?heroX:foe_x(target);
    float side=x0<cx?-1.f:1.f;
    if(cx+side*(w*.5f+24)<9||cx+side*(w*.5f+24)>391)side=-side;
    float endX=cx+side*(w*.5f+13),endY=self?146:effect_height(target);
    float control=endX+side*clamp(fabsf(x0-endX)*.75f,24,84);
    float prevX=x0,prevY=240,next=arrow_phase(),fade=arrow_fade();
    u32 color=self?0x84eaff:0xff485b;
    // Sample by length, so short arcs do not pack the marks together.
    for(int i=1;i<=16;i++){
        float t=i/16.f,u=1-t;
        float x=u*u*x0+2*u*t*control+t*t*endX,y=endY+(240-endY)*u*u;
        float dx=x-prevX,dy=y-prevY,len=sqrtf(dx*dx+dy*dy);
        while(next<len){
            float px=prevX+dx*next/len,py=prevY+dy*next/len;
            float gap=hypotf(px-endX,py-endY);
            if(gap>14)aim_mark(px,py,atan2f(dx,-dy),6+4*t,color,fade*ease01((gap-14)/13));
            next+=16;
        }
        next-=len;prevX=x;prevY=y;
    }
    aim_mark(endX,endY,-side*1.5707963f,17,color,fade);
}
static void aim_lower(bool self){
    float from=drag_y()-37,fade=arrow_fade();
    for(float y=16-arrow_phase();y<from;y+=16)
        aim_mark(aim_seam()-40,y,0,6.5f,self?0x84eaff:0xff485b,fade*ease01((from-y)/14));
}
static void battle_draw_top(void){
    room_rear(throne_room());
    scene_depth(3.15f);
    if(run.act>=2){
        for(int j=0;j<6;j++){
            float t=((tick+j*43)%281)/281.f;
            paint(GLOW,((j*113)%390)+6*sinf(t*6),160-t*128,7,10,0,0x96e5ef,.5f*sinf(t*3.14159f));
        }
    }else {torch_light(132,0);torch_light(319,1);}
    // The sword extends to the left. Aim at the torso, keeping the HP bar
    // stationary when the hero turns to face the other side.
    int direction=surrounded()&&!bt.facing?-1:1;
    bool swordsman=!run.silent&&!slot5_run(&run);
    int heroX=surrounded()?200:!swordsman?(bt.eN>=4?58:bt.eN==3?65:80):
              (bt.eN>=4?79:bt.eN==3?83:99);
    if(awakened_room()&&swordsman)heroX-=4;
    if(wideBattle&&!surrounded()){
        int minX=!swordsman?52:bt.eN>=4?77:82;
        heroX-=(int)clamp(heroX-minX,0,swordsman?12:16);
    }
    int pivot=swordsman?22:0;
    int origin=heroX-direction*pivot;
    if(swordsman&&!surrounded())origin+=bt.eN>=4?9:5;
    scene_depth(1.45f);
    stance_light(heroX);
    actor(6,origin+direction*20.f*hero_thrust(),186,run.silent?75:96,run.silent?72:73,0);
    typedef struct {int x,bottom,w,h;float dx;} FoeLayout;
    FoeLayout layout[MAX_ENEMIES]={0};
    for(int i=0;i<bt.eN;i++){
        const Enemy *e=bt.e+i;
        FoeMotion *m=motion+i;
        if(!e->alive&&!m->death&&!regrowing(e))continue;
        int x=foe_x(i),w,h;
        if(m->split&&m->change)x=roundf(m->from.x+(x-m->from.x)*ease01(1-m->change/(float)duration(34)));
        enemy_size(e,&w,&h);
        bool acting=enemyPhase&&enemyIndex==i;
        float dx=0;
        bool seated=e->kind==COLLECTOR;
        if(acting&&!seated&&enemyPhase>=WINDUP&&enemyPhase<=RECOVER&&
           ENEMIES[e->kind].moves[actionMove].type==M_ATTACK){
            enum EnemyEffect fx=attack_style(e->kind,actionMove);
            if(e->kind==AWAKENED)dx=actionMove==5?-17.f*foe_thrust():0;
            else if(fx!=RAY_HIT&&fx!=FIRE_HIT&&fx!=BLOOD_HIT&&fx!=VICE_HIT)
                dx=(x<heroX?16.f:-16.f)*foe_thrust();
        }
        int bottom=foe_bottom(i);
        actor(e->kind,x+dx,bottom,w,h,i+1);
        if(e->alive&&(seated||e->kind==TORCH||e->kind==NEMESIS||(e->kind==AWAKENED&&e->phase==2))){
            int count=seated||e->kind==NEMESIS?3:1;
            for(int j=0;j<count;j++){
                float px=x+dx,py=bottom;
                if(seated){px+=w*((float[]){-.29f,.044f,.123f})[j];py-=h*(j?.793f:.754f);}
                else if(e->kind==TORCH){px+=w*.066f;py-=h*.717f;}
                else if(e->kind==NEMESIS){px-=w*(.011f+.024f*j);py-=h*(.782f-.048f*j);}
                else{px-=w*.412f;py-=h*.676f;}
#ifndef UI_TEST
                if(bonesOn)rig_socket(e->kind>=WALKER?e->kind-1:e->kind,j,&px,&py);
#endif
                if(e->kind==AWAKENED){
                    float glint=softFx?0.6f:.87f+.11f*sinf(tick*.19f);
                    paint(FX_shine2,px-44,py-5,88,10,0,0x66fafa,glint);
                    paint(FX_shine2,px-3,py-17,6,34,0,0x9cffff,glint);
                    paint(GLOW,px-22,py-14,44,28,0,0x46eaff,glint);
                    paint(GLOW,px-46,py-3,82,6,0,0x88ffff,glint);
                    paint(GLOW,px-25,py-1,50,2,0,0xd9ffff,glint);
                    paint(FX_glowSpark2,px-8,py-8,16,16,0,0xffffff,glint);
                    paint(GLOW,px-4,py-4,8,8,0,0xffffff,1);
                }else if(!j&&(seated||e->kind==TORCH))spirit_fire(px,py,seated?5:i*13,seated?.93f:1.05f);
                else eye_fire(px,py,3+j,seated?0x60ffc2:e->kind==NEMESIS?0x76ff94:0x55deff);
            }
        }
        layout[i]=(FoeLayout){x,bottom,w,h,dx};
    }
    room_front();
    header();
    life(heroX,193,bt.eN>=4&&swordsman?68:bt.eN==3&&swordsman?74:bt.eN>=3?82:96,&bt.p,NULL);
    const CardDef *focus=bt.handN?card_def(bt.hand[sel]):NULL;
    bool all=focus&&focus->all;
    bool self=focus&&!focus->targeted&&!all;
    if(!intro&&!outro&&((mode==1&&inspectIndex<0)||(self&&cardReady&&!mode&&!enemyPhase))){
        int height=slot5_run(&run)?102:fieldHeight[run.silent];
        reticle(heroX,186-height/2,run.silent==1?96:88,height,ICE);
    }
    for(int i=0;i<bt.eN;i++){
        const Enemy *e=bt.e+i;
        const FoeLayout *pos=layout+i;
        if(!pos->h)continue;
        if(regrowing(e)){
            // Keep the same idle skeleton. A linked target has no HP bar.
            int y=pos->bottom-pos->h-25;
            bool waiting=enemyPhase&&enemyIndex==i&&actionMove==3;
            if(waiting)center(pos->x,y,12,ICE,"Восстановление...");
            else if(!has_relic(&run,I_RunicDome)){
                if(e->move==3)center(pos->x,y,19,AMBER,"?");
                else art(BUFF,pos->x-11,y,22,22);
            }
            continue;
        }
        int x=pos->x,bottom=pos->bottom,w=pos->w,h=pos->h;
        float dx=pos->dx;
        bool acting=enemyPhase&&enemyIndex==i,seated=e->kind==COLLECTOR;
        bool takingHit=false;
        for(int j=0;cardTail.left&&j<cardTail.count;j++){
            if(cardTail.targets[j]!=i)continue;
            int age=cardTail.span-cardTail.left-j*cardTail.step;
            if((cardTail.loss[j]>0&&age<53)||style(cardTail.cards[j])==VENOM)takingHit=true;
        }
        for(int j=0;fxTime&&j<bt.hitCount;j++)if(bt.hitTarget[j]==i&&bt.hitDamage[j]>0){
            int age=fxSpan-fxTime-j*fxStep;
            if(age>=14&&age<53)takingHit=true;
        }
        if(fxTime&&style(BASE(played))==VENOM&&(card_def(played)->all||i==target))takingHit=true;
        if(motion[i].guard&&e->alive){
            float rise=1-motion[i].guard/(float)duration(59);
            center(x,fmaxf(47,bottom-h-15)-9*rise,13,AMBER,e->move<4?"До смены формы   %d":"Смена формы",bt.shift);
        }
        if(!intro&&!outro&&!motion[i].guard&&!motion[i].change&&!takingHit&&e->alive&&(!enemyPhase||enemyIndex<i||(acting&&enemyPhase!=RECOVER)))
            intent(e,x,(seated?28:e->kind==HEART_BOSS?50:fmaxf(26,bottom-30-h))+2*sinf(tick*.05f+i),false);
        if(!intro&&!outro&&(!awakening(e)||mode==1)&&(acting||(mode==2&&target_potion()&&target==i)||(mode==1&&i==inspectIndex)||(!mode&&!enemyPhase&&!self&&(cardReady||drag_live())&&(all||i==target))))
            reticle(x+dx,bottom-2-h/2,e->kind==AWAKENED?w-20:w,h,acting?0xff855b:mode?ICE:0xffd461);
        int barW=awakened_room()?(i==2?137+(w-162)*3/4:55):e->kind==HEART_BOSS?146:e->kind==AUTOMATON?91:e->kind==REPTOMANCER?79:
            e->kind==DAGGER?56:e->kind==BRONZE_ORB?62:seated?95:bt.eN==5?47:bt.eN==4?58:bt.eN==3?66:84;
        int barY=awakened_room()?bottom+6:e->kind==DAGGER?bottom-2:e->kind==BRONZE_ORB?bottom+1:193;
        if(!awakening(e)&&(!motion[i].split||motion[i].change<=duration(16)))life(x,barY,barW,&e->f,e);
    }
    if(surrounded()&&bt.e[0].alive&&bt.e[1].alive)center(200,69,13,AMBER,bt.facing?"Спина к Щиту":"Спина к Копью");
    if(bt.slots)draw_slots(heroX);
    card_fx(heroX);
    combat_overlay(heroX);
    draw_fire_hits();
    draw_notices(heroX);
    if(fail&&*bt.error&&!intro&&!outro){
        dialog_bubble(heroX-5,41,!strcmp(bt.error,"Мало энергии")?"Недостаточно энергии.":bt.error,clamp(fail/10.f,0,1),THOUGHT_CLOUD);
    }else if(awakened_room()&&motion[2].cry){
        float t=motion[2].cry/(float)duration(69);
        speech(foe_x(2)-71,47,enemyLines[uiLang][SayAwakenedOne0],ease01(fminf(t,1-t)*6));
    }else if(enemyIndex>=0&&enemyIndex<bt.eN&&enemyPhase>=WINDUP&&enemyPhase<=RECOVER){
        int id=battle_line(bt.e[enemyIndex].kind,actionMove,bt.turn);
        if(id>=0){
            float q=phaseTime/(float)phaseLength;
            float alpha=enemyPhase==WINDUP?1-q:enemyPhase==RECOVER?q:1;
            float bob=softFx?0:1.4f*sinf(tick*.09f);
            speech(foe_x(enemyIndex)-71,46+bob,enemyLines[uiLang][id],ease01(alpha*5));
        }
    }
    scene_depth(-.7f);
    show_cards();
    scene_depth(0);
    show_card_hurt(heroX);
    if(intro||outro){
        float q=1-(intro?intro/(float)duration(96):outro/(float)duration(90));
        float opacity=clamp(fminf(q*7,(1-q)*6),0,1);
        if(intro&&has_relic(&run,I_CultistMask))speech(123,54,enemyLines[uiLang][SayCultist0],1);
        if(intro){
            float d=1-clamp(q*3.3f,0,1),exit=clamp((q-.63f)*3.1f,0,1);
            float cx=200-294*exit*exit;
            box(0,100,400,31,0x050913,.72f*opacity);
            for(int j=-1;j<=1;j+=2)
                paint(FX_combat_battleStartSword,cx-10+j*193*d*d,72,20,86,j*(.873f+.8f*d),0xffffff,opacity);
            if(q>.26f&&q<.47f)paint(GLOW,cx-41,74,82,82,0,0xffea94,.85f*sinf((q-.26f)*14.96f));
            if(q>.22f&&cx>-85)center(cx,103,21,AMBER,"Начало боя");
        }else if(bt.p.hp<=0||bt.escaped){
            box(0,92,400,44,0x050913,.79f*opacity);
            if(opacity>.22f)center(200,102,22,AMBER,bt.p.hp<=0?"Поражение":"Побег");
        }else if(healShown>0&&q>.18f&&q<.95f){
            float t=(q-.18f)/.77f;
            for(int i=0;i<11;i++){
                float u=fmodf(t+i*.231f,1);
                paint(GLOW,heroX-42+i*7,175-80*u,14,22,0,0x83fc50,sinf(u*3.14159f)*opacity);
            }
            center(heroX,138-54*t,22,0x8aff64,"%d",healShown);
        }
    }
    if(bt.handN&&(drag_live()||(cardReady&&!self&&!all)))aim_upper(heroX,self);
}

static const char *relic_lore(int id){
    if(id>=I_OldLocket)return hermitRelicText[!!uiLang][id-I_OldLocket][2];
    static const char *const story[]={"В другом мире богатство измеряется пройденным путём.",
        "Стоило взглянуть на мир иначе, как он обрёл новую глубину.",
        "Пока один мир спит, другой набирается сил."};
    if(id>=I_DimensionalCoin&&id<=I_DimensionalRest)return story[id-I_DimensionalCoin];
#ifdef HAVE_RELIC_LORE
    if((unsigned)id<I_DimensionalCoin&&(unsigned)uiLang<LANG_COUNT)
        return relicStories[uiLang*I_DimensionalCoin+id];
#endif
    return "";
}
// Never shrink or cut off a gameplay effect to make room for flavor text.
static bool relic_info(int id,int x,int y,tl_box area){
    const char *effect=relic_desc(id);
    tl_result a=fit_text(effect,NULL,0,x,y,area,WHITE,true);
    int skip=a.height+6;
    const char *lore=relic_lore(id);
    if(!*lore||a.consumed!=strlen(tr(effect))||area.height-skip<10)return false;
    tl_box quote={area.width,area.height-skip,10,13,1,4,area.align};
    tl_result b=fit_text(lore,NULL,0,x,y+skip,quote,ICE,false);
    if(!b.lines||b.consumed!=strlen(tr(lore))||b.height>quote.height)return false;
    fit_text(lore,NULL,0,x,y+skip,quote,0xa7c9d4,true);
    return true;
}
static void details(void){
    if(mode==4){orb_details();return;}
    if(mode==1){
        const Enemy *e=inspectIndex<0?NULL:&bt.e[inspectIndex];
        const Fighter *f=e?&e->f:&bt.p;
        art(PAD_LB,25,6,19,19);art(PAD_RB,276,6,19,19);center(160,5,18,AMBER,"%s",e?ENEMIES[e->kind].name:slot5_run(&run)?(S5_TXT_NAME):run.silent==3?"Созерцательница":run.silent==2?"Дефект":run.silent?"Безмолвная":"Латоносец");
        center(160,29,14,WHITE,"ОЗ  %d / %d       Блок  %d",f->hp,f->maxhp,f->block);
        panel(7,49,306,144);
        condition_details(e);
        if(!e&&bt.slots){
            char label[96];ui_print(label,sizeof label,"X  %s","Сферы");button(11,159,141,33,label,true);
            if(effectPages==1)center(251,166,13,ICE,"%d / %d",bt.orbN,bt.slots);
        }
    }else if(mode==2){
        inventory_rows();
        bool relic=item<run.relicN;
        panel(7,83,306,relic?110:67);
        const char *name,*desc=NULL;
        if(relic){
            name=relic_name(run.relics[item]);
        }else{
            int p=(*potion_slot(item-run.relicN));
            name=p?hm_potion_name(p):"Пустой слот";
            desc=p?hm_potion_desc(p):"Зелья можно найти после боя.";
        }
        fit_text(name,NULL,0,20,88,(tl_box){280,18,10,16,1,1,TL_LEFT},AMBER,true);
        if(relic)relic_info(run.relics[item],20,107,(tl_box){280,78,9,14,1,6,TL_LEFT});
        else fit_text(desc,NULL,0,20,107,(tl_box){280,37,9,14,1,3,TL_LEFT},WHITE,true);
        if(can_use())button(80,151,160,42,"A   Использовать",true);
        if(item>=run.relicN&&*potion_slot(item-run.relicN)){
            button(241,151,76,42,"X  Сброс",false);
            if(st==ST_BATTLE&&bt.eN>1&&target_potion()){art(PAD_LB,12,161,18,18);art(PAD_RB,34,161,18,18);center(33,179,11,ICE,"Цель");}
        }
    }else{
        card_info(&bt,bt.hand[sel],target);
    }
    button(55,199,210,39,st==ST_MAP?"B    К маршруту":st!=ST_BATTLE?"B   Назад":"B    Вернуться к картам",true);
}
static void draw_energy(float shift){
    const bool empty=bt.energy<=0;
    float pulse=energyPulse/28.f;
    float d=(run.silent==2?76:run.silent==3?66:62)+4*sinf(pulse*3.14159f);
    float x=36+shift,y=35;
    int base=slot5_run(&run)?(empty?HM_EMPTY1:HM_ENERGY1):run.silent==3?ORB_W0:run.silent==2?(empty?SPENT_blue1:ORB_BLUE1):empty?(run.silent?SPENT_green1:SPENT_red1):(run.silent?ORB_GREEN1:ORB1);
    u32 color=fail?0xff3535:slot5_run(&run)?0xffc652:run.silent==3?0xca72ff:run.silent==2?0x65dbff:run.silent?0x67ff9c:0xff9324;
    paint(GLOW,x-42,y-42,84,84,0,color,empty?.14f:.59f+.31f*pulse);
    const float rad=3.14159265f/(180.f*60.f);
    float fast=energyAngle[0]*rad,slow=energyAngle[1]*rad;
    float angle[5]={run.silent==0?energyAngle[2]*rad:0,fast,-fast,slow,-slow};
    int count=5;
    if(run.silent==1){
        // The green orb has a separate draw order, with layer 1 in front.
        angle[0]=slow;angle[1]=empty?fast:0;angle[2]=0;angle[3]=-fast;angle[4]=0;
    }else if(run.silent==3){
        // Purple has no spent textures. Only the muted base and frame remain.
        count=empty?1:4;
    }
    for(int j=0;j<count;j++){
        int i=run.silent==1?(j+1)%5:j;
        // Leave a visible moving ring around the digits on the small LCD.
        float side=run.silent==3&&i?d*1.12f:d;
        paint(base+i,x-side/2,y-side/2,side,side,angle[i],run.silent==3&&empty?0x808080:0xffffff,1);
    }
    float glass=run.silent==1?d*1.75f:d;
    paint(slot5_run(&run)?HM_ENERGY6:run.silent==3?ORB_W4:run.silent==2?BLUE_GLASS:run.silent?ORB_GREEN6:RED_GLASS,x-glass/2,y-glass/2,glass,glass,0,0xffffff,1);
    if(pulse>0&&!softFx){
        float s=57+30*(1-pulse);
        if(slot5_run(&run)){
            s*=1.84f;
            paint(HM_PULSE,x-s/2,y-s/2,s,s,pulse,WHITE,.8f*pulse);
        }else paint(FX_combat_orbFlareOuter,x-s/2,y-s/2,s,s,pulse,color,.76f*pulse);
    }
    int size=bt.energy>9||bt.maxEnergy>9?19:run.silent==3?21:24;
    if(run.silent==2){
        if(bt.energy>99)size=16;
        center(x,y-size/2+1,size,0x041224,"%d/%d",bt.energy,bt.maxEnergy);
        center(x,y-size/2-1,size,empty?0xbacdda:bt.energy>bt.maxEnergy?0xffeb93:0xffffff,"%d/%d",bt.energy,bt.maxEnergy);
    }else center(x,y-size/2.f-1,size,empty?0xe6ddd7:WHITE,"%d/%d",bt.energy,bt.maxEnergy);
}
static void battle_content(void){
    if(outro||intro>duration(50)){
        center(160,92,20,AMBER,intro?"Ход 1":bt.p.hp<=0?"Конец забега":bt.escaped?"Отступление":"Бой завершён");
        if(intro)center(160,125,15,ICE,"Первая рука     %d карт",bt.handN);
        if(intro)button(87,191,146,38,"A   Пропустить",false);
        return;
    }
    if(bt.orbPhase==ORB_START||bt.orbPhase==ORB_END){
        center(160,38,19,AMBER,"Сферы");
        int active=bt.orbSerial&&orbWait?bt.orbSlot:-1;
        for(int i=0;i<bt.slots;i++){
            int step=bt.slots>6?280/bt.slots:45;
            int x=160+(bt.slots-1-2*i)*step/2,d=i==active?step+10:step-3;
            int k=i<bt.orbN?bt.orbs[i].kind:0;
            if(i==active)paint(GLOW,x-d,101-d,2*d,2*d,0,orbColors[k],.82f);
            orb_icon(k,x,101,d,1);
            if(k)center(x,121,13,WHITE,"%d",orb_value(&bt,bt.orbs[i],k==O_DARK));

        }
        if(active>=0){
            if(bt.orbKind==O_LIGHTNING){
                int loss=0;
                for(int i=0;i<bt.eN;i++)if(bt.orbTargets&(1u<<i))loss+=bt.orbLoss[i];
                center(160,158,16,ICE,"Урон молнией   %d",loss);
            }else{
                static const char *const action[]={"","","Блок","Заряд","Энергия"};
                center(160,158,16,ICE,"%s   +%d",action[bt.orbKind],bt.orbValue);
            }
            if(bt.orbKind==O_DARK)center(160,181,14,WHITE,"Накоплено   %d",bt.orbs[active].charge);
            else if(bt.orbKind==O_FROST)center(160,181,14,WHITE,"Всего блока   %d",bt.p.block);
            else if(bt.orbKind==O_PLASMA)center(160,181,14,WHITE,"Всего энергии   %d",bt.energy);
        }
        return;
    }
    if(bt.pick){draw_pick();return;}
    if(show_end_harm()){
        center(160,9,19,AMBER,"Ход противников");
        int poison=0;
        for(int i=0;i<bt.eN;i++)poison+=bt.e[i].tickLoss;
        if(poison)center(160,190,14,0xb4ff58,"Урон от яда    %d",poison);
        center(160,211,14,ICE,"ОЗ   %d / %d        Блок   %d",bt.p.hp,bt.p.maxhp,bt.p.block);
        return;
    }
    if(enemyPhase&&enemyPhase!=ROUND_START){
        center(160,29,19,AMBER,"Ход противников");
        if(enemyIndex>=0){
            const Enemy *e=bt.e+enemyIndex;
            paint(GLOW,99,34,122,112,0,blocked&&impact?0x62ccff:0xe57643,.5f);
            actor(e->kind,160,128,110,72,enemyIndex+1);
        }else{
            int alive=0,j=0;
            for(int i=0;i<bt.eN;i++)if(bt.e[i].alive)alive++;
            for(int i=0;i<bt.eN;i++)if(bt.e[i].alive){
                int x=160+(2*j++-alive+1)*(alive>3?29:43);
                if(bt.eN>3){
                    // The upper screen already draws all actors. Avoid a second
                    // set of meshes and a sprite-page fallback during round changes.
                    if(has_relic(&run,I_RunicDome))center(x,83,20,ICE,"?");
                    else intent(&bt.e[i],x,82,false);
                }else actor(bt.e[i].kind,x,128,82,68,i+1);
            }
        }
        panel(12,139,296,43);
        float size=15;
        while(size>10&&measure(eventLine,size,false)>276)size--;
        int loss=0;
        if(enemyIndex<0)for(int i=0;i<bt.eN;i++)loss+=bt.e[i].tickLoss;
        if(loss)center(160,152,16,0xb4ff58,"Урон от яда    %d",loss);
        else center(160,152,size,WHITE,"%s",enemyIndex<0?"Подготовка к атаке":eventLine);
        center(160,197,14,ICE,"ОЗ   %d / %d        Блок   %d",bt.p.hp,bt.p.maxhp,bt.p.block);
        return;
    }
    if(mode){details();return;}
    float shift=fail>71&&shake?3*sinf(fail*1.6f):0;
    draw_energy(shift);
    int n=bt.handN;
    const CardDef *c=n?card_def(bt.hand[sel]):NULL;
    CardText d={"Завершите ход кнопкой X.",{{0}},0};
    bool hermitText=c&&slot5_card(bt.hand[sel]);
    tl_box area=hermitText?(tl_box){204,51,13,15,1,3,TL_LEFT}:(tl_box){191,49,12,15,2,3,TL_LEFT};
    tl_result fit=c?prepare_text(&d,&bt,bt.hand[sel],target,area):(tl_result){.height=15};
    int descriptionY=31;
    float required=descriptionY+5+fit.height;
    panelH=ease(panelH,required);
    if(!drag_live()){
        tooltip(72,5,hermitText?225:210,fmaxf(panelH,required));
        char name[96]="Рука пуста";
        if(c){
            card_title(bt.hand[sel],name,sizeof name);
        }
        fit_text(fail?bt.error:name,NULL,0,84,9,(tl_box){hermitText?187:172,19,10,16,2,1,TL_LEFT},
                 fail?0xff9372:c&&LEVEL(bt.hand[sel])?0xadff74:AMBER,true);
        if(c)art(swapXY?PAD_X:PAD_Y,hermitText?274:260,10,16,16);
        fit_text(d.s,d.span,d.count,84,descriptionY,area,WHITE,true);
    }
    for(int i=0;i<2;i++){
        int x=15+30*i,nCards=i?bt.discN:bt.drawN;
        art(i?DISCARD:DRAW,x-11,67,22,22);
        center(x,72,nCards>99?11:14,WHITE,"%d",nCards);
    }
    // Smoky rim and dark central disc. The touch target stays available at zero.
    float haze=softFx?.65f:.69f+.09f*sinf(tick*.066f);
    paint(GLOW,281,55,44,44,0,0xd07aff,haze);
    paint(THOUGHT_DOT,290,65,24,24,0,0x78418d,.94f);
    paint(THOUGHT_DOT,292,67,20,20,0,0x140d20,1);
    center(302,70,bt.burntN>99?10:14,0xf1c5ff,"%d",bt.burntN);
    // Reservation changes the highlight, never the position in the fan.
    float step=n>1?fminf(55,238.f/(n-1)):0;
    for(int i=0;i<n;i++){
        if(!deals[i].span&&intro>duration(50-3*i))continue;
        bool raised=i==sel||queued_at(i);
        float diff=(i-(n-1)*.5f)*step;
        float x=160+diff,tilt=raised?0:diff*.00125f;
        float y=132+diff*diff*.00076f-(raised?15:0)+fmaxf(0,panelH-52)*.57f;
        // Keep an exposed edge above neighbours without covering the piles.
        if(x<96||x>251)y=fmaxf(y,raised?141:149);
        y=fminf(fmaxf(y,panelH+55),151);
        float scale=raised?1.045f:.965f;
        if(deal_pose(i,x,y,tilt,scale))continue;
        float rate=intentN?.24f:.10f;
        handX[i]+=(x-handX[i])*rate;
        handY[i]+=(y-handY[i])*rate;
        handTilt[i]+=(tilt-handTilt[i])*.2f;
        handScale[i]+=(scale-handScale[i])*(intentN?.28f:.125f);
    }
    for(int layer=0;layer<n;layer++){
        int i=fan_slot(layer);
        int order=queued_at(i);
        float x=handX[i],y=handY[i];
        if(deals[i].span&&deals[i].age<=0)continue;
        if(i==sel&&drag_live()){
            x=drag_x();
            y=fmaxf(50,lastTouch.py);
        }
        bool focus=i==sel&&!deals[i].span;
        float a=handTilt[i],scale=handScale[i];
        int price=card_cost(&bt,bt.hand[i]);
        if(order)focus_light(x,y,66*scale,92*scale,a,AMBER,.96f);
        else if(focus){
            float pulse=.85f+.11f*sinf(tick*.095f);
            focus_light(x,y,66*scale,92*scale,a,price==-2||price>bt.energy?0xff7666:ICE,pulse);
        }
        card_face(&bt,bt.hand[i],x-33*scale,y-46*scale,66*scale,92*scale,a);
        if(order){
            // Keep the number on the exposed portion, clear of cost and title.
            float side=i<sel?-1:i>sel&&n>6?1:0;
            int bx=roundf(x+side*clamp(34-step*.5f,10,21)*scale),by=roundf(y+21*scale);
            paint(THOUGHT_DOT,bx-10,by-10,20,20,0,0xffd665,1);
            paint(THOUGHT_DOT,bx-8,by-8,16,16,0,0x24172b,1);
            center(bx,by-8,15,WHITE,"%d",order);
        }
    }
    if(cardMotion&&flight){
        float t=1-clamp(flight/(float)duration(13),0,1),q=t*t;
        float x=flyX+(156-flyX)*t,y=flyY-(flyY+48)*q;
        float w=66-10*t,h=92-15*t;
        focus_light(x,y,w,h,.08f*sinf(t*3.14159f),ICE,.62f);
        draw_face(played,playedCost,x-w/2,y-h/2,w,h,.08f*sinf(t*3.14159f),1);
    }
    if(drag_live()&&c)aim_lower(!c->targeted&&!c->all);
    if(endWarning){
        box(0,0,320,240,0x060814,.69f);
        panel(6,49,308,151);
        int idx=first_playable(&bt);
        if(!bt.energy&&idx>=0){
            char name[96];card_title(bt.hand[idx],name,sizeof name);
            card_face(&bt,bt.hand[idx],35,58,39,55,0);
            fit_text(name,NULL,0,85,68,(tl_box){205,39,11,17,2,2,TL_CENTER},AMBER,true);
        }else{
            center(160,66,18,AMBER,"У вас ещё есть энергия");
            if(slot5_run(&run))art(HM_ORB,135,89,24,24);
            else{
                int orb=run.silent==3?ORB_W0:run.silent==2?ORB_BLUE1:run.silent?ORB_GREEN1:ORB1;
                for(int j=0;j<(run.silent==3?4:5);j++)art(orb+(run.silent==3?j:run.silent?(j+1)%5:j),135,89,24,24);
                if(run.silent==1)art(ORB_GREEN6,126,80,42,42);
                else art(run.silent==3?ORB_W4:run.silent==2?BLUE_GLASS:RED_GLASS,135,89,24,24);
            }
            center(169,92,17,WHITE,"%d",bt.energy);
        }
        center(160,118,15,WHITE,"Всё равно завершить ход?");
        button(12,140,144,50,"B  Вернуться",false);
        button(164,140,144,50,"A  Завершить",true);
        return;
    }
    if(!cardReady&&!intentN&&(orb_busy()||pending_strikes(&bt))){
        center(160,211,15,AMBER,orb_busy()||(bt.waves&&bt.waveTarget<=WAVE_EVOKE)?"Срабатывание сфер":"Серия ударов");return;
    }
    if(cardReady){
        button(1,201,86,38,"B  Назад",false);
        if(c&&c->targeted){
            art(reverseLR?PAD_RB:PAD_LB,96,212,17,16);
            art(reverseLR?PAD_LB:PAD_RB,178,212,17,16);
            center(146,212,13,ICE,"Цель");
        }else center(146,212,13,ICE,c&&c->all?"Все враги":"На себя");
        button(205,201,114,38,"A  Играть",true);
        return;
    }
    if(intentN)button(0,201,104,38,"B  Назад",true);
    else{
        art(PAD_UP,2,214,14,14);fit_text("Осмотр",NULL,0,16,214,(tl_box){42,17,9,12,1,1,TL_CENTER},WHITE,true);
        art(PAD_DOWN,60,214,14,14);fit_text("Предметы",NULL,0,75,214,(tl_box){54,17,9,12,1,1,TL_CENTER},WHITE,true);
    }
    if(n>intentN){
        art(PAD_A,136,213,16,16);fit_text("Выбрать",NULL,0,154,214,(tl_box){50,17,9,12,1,1,TL_CENTER},WHITE,true);
    }
    bool locked=turn_locked()||intro||outro||aiming;
    turn_button(!locked&&first_playable(&bt)<0,locked);
    if(flash&&!softFx)box(0,0,320,240,0x78f6fc,.013f*flash);
}

static void battle_draw_bot(void){
    battle_content();
    if(!mode&&!deckOpen){
        show_discards();
        if(show_end_harm())end_harm_list();
    }
}

static const char *tier_name(int rarity){
    return ((const char*[]){"Обычная","Необычная","Редкая","Начальная","Особая","Магазинная","Боссовая"})[rarity];
}
static u32 tier_color(int rarity){
    return ((u32[]){WHITE,ICE,AMBER,WHITE,ICE,0x94f3b0,0xffb979})[rarity];
}
static bool sapphire_available(void){return keys_enabled()&&!(run.seenEvents&SAPPHIRE)&&chestRelic>=0;}
static void chest_update(u32 k,touchPosition tp){
    if(chestTime<0){
        if((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,53,37,214,185))){
            chestTime=0;sound(S_CHEST);
            // Independent of rand(): the base chest, keys and Matryoshka are unchanged.
            if(chestRelic>=0&&run.relicN+1+(has_relic(&run,I_Matryoshka)&&run.count[I_Matryoshka]<2)<MAX_RELICS&&
               (!has_relic(&run,I_NlothsMask)||run.count[I_NlothsMask])&&
               dim_offer(&run,mix(run.seed^run.route^(run.floor*0x495fb77u)^0x381a7c15u)))dim_checkpoint();
            if(has_relic(&run,I_CursedKey)){
                int id=K_INJURY+rand()%(K_NORMALITY-K_INJURY+1),before=run.deckN;
                acquire_card(&run,id);
                if(run.deckN>before)obtain_fx(id);
            }
        }else if(k&KEY_B)enter_map();
        return;
    }
    if(chestTime<42){
        chestTime++;
        if(chestTime==42&&has_relic(&run,I_NlothsMask)&&!run.count[I_NlothsMask]){
            run.count[I_NlothsMask]=1;chestRelic=-1;chestGold=0;enter_map();
        }
        return;
    }
    if(sapphire_available()&&((k&KEY_X)||((k&KEY_TOUCH)&&in(tp,26,180,268,39)))){
        run.seenEvents|=SAPPHIRE;chestRelic=-1;
        chest_loot();
        return;
    }
    if((k&KEY_A)||((k&KEY_TOUCH)&&in(tp,26,(sapphire_available())?141:169,268,(sapphire_available())?39:49))){
        chest_loot();
    }
}
static void chest_draw(bool top){
    int id=chestSize==0?BOX_smallChest:chestSize==1?CHEST0:BOX_largeChest;
    int open=chestTime>=16;
    int shake=chestTime>=0&&!open?4*sinf(chestTime*1.1f):0;
    if(top){
        room_rear(false);
        center(200,53,19,AMBER,"Сокровищница");
        if(open)paint(GLOW,78,8,244,220,0,0xffc44c,1);
        art(id+open,131+shake,111,138,98);
        room_front();header();
        if(open&&chestRelic>=0)art(relic_art(chestRelic),167,108-fminf(39,(chestTime-16)*1.5f),66,66);
    }else if(chestTime<16){
        center(160,14,17,WHITE,"Коснитесь замка");
        art(id,87+shake,43,146,105);
        button(58,160,204,45,"A    Открыть",true);
        key_hint(160,212,290,13,WHITE,"B    Оставить закрытым");
    }else{
        panel(12,5,296,114);
        if(chestRelic>=0){
            const RelicDef *r=RELICS+chestRelic;
            center(160,12,18,AMBER,"%s",relic_name(chestRelic));
            center(160,34,13,tier_color(r->rarity),"%s реликвия",tier_name(r->rarity));
            relic_info(chestRelic,24,52,(tl_box){272,60,10,14,1,4,TL_CENTER});
        }
        if(chestGold)center(160,120,15,AMBER,"+%d золота",chestGold);
        if(sapphire_available()){
            button(26,141,268,39,"A   Реликвия",chestTime>=42);
            button(26,180,268,39,"X   Синий ключ",false);
            art(relic_art(chestRelic),42,145,31,31);
            art(BLUE_FRAGMENT,42,184,31,31);
            art(KEY_LINK,249,162,24,36);
            center(160,218,12,ICE,"Ключ заменит реликвию");
        }else button(55,169,210,49,"A    К наградам",chestTime>=42);
    }
}

static bool eventPending;
static void event_damage(int amount){
    if(amount<=0)return;
    run.hp-=amount-has_relic(&run,I_TungstenRod);
    if(run.hp>0)return;
    run.hp=0;
    if(has_relic(&run,I_MarkOfBloom))return;
    for(int i=0;i<slots(&run);i++)if(*slot(&run,i)==P_FairyPotion){
        *slot(&run,i)=0;
        heal_run(&run,run.maxhp*(has_relic(&run,I_SacredBark)?6:3)/10);
        break;
    }
    if(!run.hp&&has_relic(&run,I_LizardTail)&&!run.count[I_LizardTail]){
        run.count[I_LizardTail]=1;
        heal_run(&run,run.maxhp/2);
    }
}
static int pickedCard;
static void exit_choice(void);
static void glossary_draw(int id);
#include "commerce.inc"
static bool room_select(int index);
static void room_paid(void);
static void room_cancel(void);
#include "history.inc"
#include "spire.inc"
#include "browser.inc"
#include "events.inc"
static int highest_ascension(void){return hero_level(hero_id(&run));}
#include "menu.inc"
#ifndef UI_TEST
// The APT handler never touches the SD or mutates a room in progress.
// Suspend and sleep can overlap. A wake alone must not resume a suspended app.
static volatile unsigned pausedBy;
static volatile bool wakePending;
#include "dim_hardware.inc"
static void app_lifecycle(APT_HookType event,void *unused){
    (void)unused;
    unsigned before=pausedBy;
    switch(event){
        case APTHOOK_ONSUSPEND:restArmed=restAsleep=restWake=false;pausedBy|=1;break;
        case APTHOOK_ONSLEEP:restAsleep=restArmed&&!before;pausedBy|=2;break;
        case APTHOOK_ONRESTORE:pausedBy&=~1u;break;
        case APTHOOK_ONWAKEUP:restWake=restAsleep&&before==2;restAsleep=false;pausedBy&=~2u;break;
        default:return;
    }
    if(!before&&pausedBy)sounds_pause(true);
    if(before&&!pausedBy)wakePending=true;
}
static void resume_input(void){
    if(aiming){aiming=false;target=dragTarget;fix_target(1);}
    dragging=moved=gridDrag=thumbDrag=penDown=false;
    pressNode=-1;sliderDrag=0;speed=0;
}
static void note_collection(void){
    if(st==ST_TITLE||st==ST_OVER)return;
    bool dirty=false;
    for(int id=I_DimensionalCoin;id<=I_DimensionalRest;id++)if(has_relic(&run,id))
        dirty|=discover(journal.seenRelics,id);
    if(dirty)archiveCache=-1;
    if(run.variant){if(dirty)write_history();return;}
    dirty|=note_owned(&run);
    if(st==ST_REWARD&&page==CARDS_PICK)
        for(int i=0;i<pickN;i++)dirty|=discover_card(reward[i]);
    if(st==ST_REWARD&&page==STORE)
        for(int i=0;i<7;i++)if(merchant.stock[i].type==GOODS_CARD&&!merchant.stock[i].sold)
            dirty|=discover_card(merchant.stock[i].id);
    if(st==ST_BATTLE)for(int i=0;i<bt.handN;i++)dirty|=discover_card(bt.hand[i]);
    if(dirty)write_history();
}
#endif


/* ================= main ================= */
#ifndef UI_TEST
#include "rig_lab.inc"
#ifdef STEREO_CHECK
#ifdef SLOT5_PROBE
#include "slot5_probe.inc"
#else
#include "stereo_check.inc"
#endif
#endif
#ifdef FIELD_CHECK
#include "field_check.inc"
#elif defined(HERO_CHECK)
#include "hero_check.inc"
#elif defined(WATCH_CHECK)
#include "watch_check.inc"
#elif defined(ASC_CHECK)
#include "asc_check.inc"
#elif defined(RUN_CHECK)
#include "run_check.inc"
#endif
#ifdef SCENE_CAPTURE
#include "scene_capture.inc"
#endif
int main(void) {
    u64 bootTime=osGetTime();
#ifdef OLD_BENCH
    FILE *logFile=fopen("sdmc:/oldbench.txt","w");
    if(logFile){fprintf(logFile,"boot\n");fclose(logFile);}
    unsigned benchFrame=0;u64 benchStart=0;
#endif
    osSetSpeedupEnable(true);
    gfxInitDefault();
    C3D_Init(2*C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(6144);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C3D_RenderTarget *right=NULL;
    bool stereoOn=false,monoFallback=false,primeTexture=true;
    C2D_SetTintMode(C2D_TintMult);
    srand(osGetTime());
    if(R_FAILED(romfsInit()) || !images_load()){
        consoleInit(GFX_BOTTOM,NULL);
        printf("RomFS error: art.bin");
        while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
        gfxExit(); return 1;
    }
    // Load once at boot. An absent, short or oversized file leaves the roster unchanged.
#ifdef UPDATE_ONLY
    // One data-only NCCH, content index zero. Do not probe the separate 3DSX profile.
    Result dlcMount=romfsMountFromTitle(0x0004008c0f53d100ULL,MEDIATYPE_SD,"hermit");
    bool dlcLoaded=R_SUCCEEDED(dlcMount)&&images_load_hermit("hermit:/hermit.pack");
    if(dlcLoaded||images_load_hermit(RUN_DIR "/hermit.pack"))slot5_install();
    char dlcStatus[100];
    snprintf(dlcStatus,sizeof dlcStatus,"StS3D Hermit mount=%08lx DLC=%d active=%d",(unsigned long)dlcMount,dlcLoaded,slot5_present());
    svcOutputDebugString(dlcStatus,strlen(dlcStatus));
#else
    if(images_load_hermit("sdmc:/3ds/StS3D-Hermit/hermit.pack"))slot5_install();
#endif
    read_history();load_options();slot5_language(uiLang!=0);dim_model();
#ifdef OPEN_TEST
    for(int h=0;h<4;h++){
        journal.points[h]=5550;journal.level[h]=MAX_ASCENSION;
    }
    journal.blessings=31;
    hermit=(HermitProgress){.tag=HERM_HISTORY,.points=5550,.level=20};
    memset(hermit.cards,255,sizeof hermit.cards);memset(hermit.items,255,sizeof hermit.items);memset(hermit.potions,255,sizeof hermit.potions);
    memset(journal.seenCards,255,sizeof journal.seenCards);
    memset(journal.seenRelics,255,sizeof journal.seenRelics);
    memset(journal.seenPotions,255,sizeof journal.seenPotions);
    journal.badges=(1u<<BADGE_COUNT)-1;
    seenHints=ALL_HINTS;
#endif
    sounds_init();sound_level(volume);
    aptHookCookie life={0};aptHook(&life,app_lifecycle,NULL);
    resume=load_checkpoint(&run,&pendingRewards);
    if(resume&&!run.variant&&!run.unlocks[3])progress_snapshot(&run);
    st=ST_TITLE;
#ifdef UPDATE_ONLY
    const char *bootStatus=resume?"StS3D 1.0.4 update ready, run loaded":"StS3D 1.0.4 update ready, no run";
    svcOutputDebugString(bootStatus,strlen(bootStatus));
#endif
#ifdef SCENE_CAPTURE
    unsigned captureFrame=0;
#endif
#if defined(OLD_BENCH) || defined(SCENE_CAPTURE) || defined(RUN_CHECK)
    bool isNew=false;
    APT_CheckNew3DS(&isNew);
#endif

    u64 window=osGetTime(),previousFrame=window;
    unsigned frames=0,fps=0,worst=0,peak=0;
    bool stats=false;
    unsigned lastReads=0,lastFails=0,reads=0,fails=0;
    bool ignoreHeld=false;
    while (aptMainLoop()) {
        u64 frameStart=osGetTime();
        if(wakePending&&!pausedBy){
            dim_stop_motion();wakePending=false;ignoreHeld=true;primeTexture=true;resume_input();sounds_pause(false);
            previousFrame=window=frameStart;frames=worst=peak=0;
        }
        // The portal checks 800 seconds of active play, excluding sleep and menus.
        if(st!=ST_TITLE&&st!=ST_OVER&&st!=ST_SPIRE&&!overlay&&run.playMs<0xfffff000u&&frameStart-previousFrame<1000)
            run.playMs+=(unsigned)(frameStart-previousFrame);
        previousFrame=frameStart;
        hidScanInput();
        circlePosition stick;
        hidCircleRead(&stick);
        u32 k=directions(hidKeysDown())|circle_press(stick.dx,stick.dy);
        if(ignoreHeld){k=0;if(!hidKeysHeld())ignoreHeld=false;}

        touchPosition tp; hidTouchRead(&tp);

        if(st==ST_BATTLE&&!overlay&&!deckOpen&&(hidKeysHeld()&(KEY_L|KEY_R))==(KEY_L|KEY_R)&&(k&KEY_SELECT)){
            stats=!stats;
            k=0;
        }
#ifdef OLD_BENCH
        if(benchFrame%150==0){
            int scene=benchFrame/150;
            srand(23);run_defect(&run);run.hints=0;start_battle(ROOM_NORMAL);intro=0;
            add_slots(&bt,7);bt.focus=2;
            for(int i=1;i<10;i++)channel(&bt,1+i%4);
            sel=0;bt.hand[0]=D_RAINBOW;
            bt.eN=scene==0?1:5;
            for(int j=0;j<bt.eN;j++)init_enemy(&bt,bt.e+j,scene==0?GREEN_LOUSE:j==1?REPTOMANCER:DAGGER,0);
            stats=true;
            if(!scene){
                logFile=fopen("sdmc:/oldbench.txt","a");
                if(logFile){fprintf(logFile,"isNew=%d boot_ms=%llu\n",isNew,frameStart-bootTime);fclose(logFile);}
            }
        }
#ifdef CHURN
        // Rotate through 20 distinct actors in the warmup, then restore
        // the benchmark encounter. Do not release either cache between runs.
        static unsigned warmReads,warmFails;
        if(benchFrame%150<30&&benchFrame%5==0){
            static const int actors[]={GREEN_LOUSE,SPIKE_L,WIZARD,BYRD,CHOSEN,SPHERE,MUGGER,PARASITE,
                CENTURION,MYSTIC,SNAKE_PLANT,SNECKO,STAB_BOOK,GREMLIN_LEADER,TASKMASTER,CHAMP,
                AUTOMATON,COLLECTOR,TORCH,BEAR,POINTY,ROMEO,WALKER,SPIKER,EXPLODER};
            bt.eN=5;
            for(int j=0;j<5;j++)init_enemy(&bt,bt.e+j,actors[(benchFrame+j)%25],0);
        }
        if(benchFrame%150==30){
            bt.eN=benchFrame<150?1:5;
            for(int j=0;j<bt.eN;j++)init_enemy(&bt,bt.e+j,bt.eN==1?GREEN_LOUSE:j==1?REPTOMANCER:DAGGER,0);
            warmReads=images_reads();warmFails=rig_failures();rigFallback=false;
        }
#endif
        if(benchFrame%150==30){
            int scene=benchFrame/150;
            if(scene==2){
                run.act=2;bt.eN=3;
                init_enemy(&bt,bt.e,COLLECTOR,282);
                for(int j=1;j<3;j++)init_enemy(&bt,bt.e+j,TORCH,40);
            }else if(scene==4){
                run.act=4;bt.eN=1;init_enemy(&bt,bt.e,HEART_BOSS,750);
            }
            char path[64];snprintf(path,sizeof path,"sdmc:/scene%u.start",benchFrame/150);
            logFile=fopen(path,"w");if(logFile){fputs("start",logFile);fclose(logFile);}
            if(benchFrame>=450)finish_turn();
            benchStart=osGetTime();
        }
        k=benchFrame<450&&(benchFrame%150==32||benchFrame%150==46)?KEY_A:0;
#ifdef TURN_CAPTURE
        // Keep a fixed hand for two full pulses, surrounded by playable frames.
        // Only the first two scenes of this diagnostic build change.
        if(benchFrame<300){
            k=0;stats=false;softFx=false;
            bt.handN=2;bt.hand[0]=D_RAINBOW;bt.hand[1]=C_WOUND;
            bt.energy=benchFrame>=54&&benchFrame<198?1:3;
        }
#endif
#endif
        if(frameStart-window>=1000){
            reads=images_reads()-lastReads;lastReads=images_reads();
            fails=rig_failures()-lastFails;lastFails=rig_failures();
            fps=frames*1000/(frameStart-window);frames=0;window=frameStart;peak=worst;worst=0;

        }
        rig_begin();
        if(!overlay&&!deckOpen&&st==ST_TITLE&&openingFrame>=INTRO_DONE&&(k&KEY_Y)){
            lab=true;labReset();labAction=-1;k=0;
        }
        if(lab){
            if(stereoOn){gfxSet3D(false);stereoOn=false;}
            lab_frame(top,bot,k,tp);
            continue;
        }
        int prevSel=sel,prevTarget=target,prevMap=mapSel,prevItem=item,prevMode=mode;
#ifdef SCENE_CAPTURE
        preview_room(captureFrame,&k);
#endif
#ifdef RUN_CHECK
        rcPrepare(&k);
#endif
#ifdef STEREO_CHECK
        depth_prepare(&k);
#endif
        State prev=st;
        GainBefore before;gain_before(&before);
        coin_poll(false);
        if(coinBusy)k=0;
        if(k&KEY_START)coinConfirm=false;
        menuClock++;
        if(!tutorial){start_tutorial();if(tutorial)k=0;}
        if(tutorial){
            hint_update(k,tp);
        }else if(actTime&&!overlay&&st!=ST_TITLE){
            tick++;
            if((k&(KEY_A|KEY_TOUCH|KEY_START))&&actTime<actLength-10)actTime=0;
            else actTime--;
            if(!actTime&&st==ST_EVENT&&eventId==NEOW)neow_speak(NEOW_HELLO);
        }else if(overlay||(!deckOpen&&st==ST_TITLE)||((k&KEY_START)&&st!=ST_TITLE)){
            if(st==ST_BATTLE&&aiming){aiming=false;target=dragTarget;fix_target(1);}
            menu_update(k,tp);
            if(quitGame)break;
        }else{
            tick++;
            if(pulse)pulse--;
            if(fail)fail--;
            if(flash)flash--;
            if(impact)impact--;
            if(deckOpen){
                browser_update(k,tp);
                if(!deckOpen&&st==ST_TITLE&&parent==CATALOG)change_menu(CATALOG);
                if(!deckOpen&&st==ST_TITLE&&parent==HERO_PICK){parent=MODES;change_menu(HERO_PICK);}
            }
            else if((st==ST_MAP&&!mode&&!dragging&&!stamp&&(k&KEY_Y))||(st==ST_BATTLE&&!intro&&!outro&&!cardReady&&!endWarning&&!pending_strikes(&bt)&&!orb_busy()&&!enemyPhase&&!mode&&!aiming&&!bt.pick&&(k&KEY_SELECT)))open_browser(MASTER);
            else switch (st) {
        case ST_TITLE:break;
        case ST_DRAFT: draft_input(k,tp);break;
        case ST_EVENT: event_update(k,tp);break;
        case ST_CAMP:   camp_update(k,tp); break;
        case ST_MAP:    map_update(k, tp); break;
        case ST_BATTLE: battle_update(k, tp); break;
        case ST_CHEST: chest_update(k,tp); break;
        case ST_MERCHANT: merchant_update(k,tp);break;
        case ST_REWARD: reward_update(k, tp); break;
        case ST_SPIRE: spire_update(k,tp);break;
        case ST_OVER: result_input(k,tp);break;
            }
        }


        dim_update((unsigned)frameStart);
        if(dimPulse)dimPulse--;
        note_collection();
        gainPaused=overlay||deckOpen||tutorial||actTime;
        gain_after(&before,prev);
        check_item_gains(&before,prev);
        if(prev!=ST_OVER&&prev!=ST_TITLE&&st==ST_OVER)begin_result(prev);
        int track=overlay==ABOUT_GAME?12:st==ST_TITLE?(openingFrame<INTRO_LOGO?13:0):st==ST_MERCHANT||shop?10:
            st==ST_BATTLE&&room==ROOM_BOSS?4+run.act:
            st==ST_BATTLE&&room==ROOM_ELITE?9:st==ST_EVENT&&eventId!=NEOW?11:run.act;
        music_update(track,track==13?volume:musicVolume,overlay==PAUSED||st==ST_SPIRE||(st==ST_OVER&&overlay!=ABOUT_GAME));
        if(prev!=st&&st==ST_MAP&&!actTime)sound(S_MAP_OPEN);
        else if(prevMap!=mapSel&&st==ST_MAP)sound(S_MAP_HOVER);
        else if((prev!=st&&prev!=ST_MAP)||prevMode!=mode)sound(S_CLICK);
        else if(prevSel!=sel||prevTarget!=target||prevMap!=mapSel||prevItem!=item)sound(S_HOVER);
        float slider=clamp(osGet3DSliderState(),0,1);
#ifdef STEREO_CHECK
        slider=depth_slider();
#endif
        if(slider<=.02f){slider=0;monoFallback=false;}
        if(deckOpen||(st==ST_TITLE&&overlay&&!subpage()&&overlay!=HERO_PICK)||
           (st==ST_BATTLE&&mode==3&&bt.handN)||(st==ST_OVER&&!won))slider=0;
        if(slider&&!right&&!monoFallback){
            right=C2D_CreateScreenTarget(GFX_TOP,GFX_RIGHT);
            if(!right)monoFallback=true;
        }
        if(monoFallback)slider=0;
        if(stereoOn!=(slider>0)){stereoOn=slider>0;gfxSet3D(stereoOn);}
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
#ifdef STEREO_CHECK
        depth_capture(stereoOn);
#endif
#ifdef RUN_CHECK
        rcCapture();
#endif
#ifdef SCENE_CAPTURE
        bool captureDone=preview_capture(captureFrame++,isNew);
#endif
#ifdef TURN_CAPTURE
        // Sample the completed backbuffer, rotated BGR8 as exposed by libctru.
        // Logical x=160..319, y=160..239, 30 fps, two-frame display lag.
        if(benchFrame>=32&&benchFrame<224&&!(benchFrame&1)){
            const u8 *fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
            GSPGPU_InvalidateDataCache(fb,320*240*3);
            static u8 sample[160*80*3];
            for(int x=0;x<160;x++)memcpy(sample+x*80*3,fb+(160+x)*240*3,80*3);
            FILE *capture=fopen("sdmc:/turn-check.bgr",benchFrame==32?"wb":"ab");
            if(capture){fwrite(sample,1,sizeof sample,capture);fclose(capture);}
        }
#endif
        C2D_TargetClear(top, hex(0x1A1A24));
        C2D_TargetClear(bot, hex(0x14141C));

        if(stereoOn)C2D_TargetClear(right,hex(0x1A1A24));
        C2D_SceneBegin(top);
        // A solid quad as the first draw can leave Citro2D's tint lookup
        // inactive for the entire session. Prime a textured batch beneath
        // the opaque first scene, before recording either eye.
        if(primeTexture){art(SLATE,0,0,1,1);C2D_Flush();primeTexture=false;}
        stereo_begin(slider);
        if(pauseMap)map_layer(true);
        else if(overlay==PAUSED&&run.modifiers)art(SLATE,0,0,400,240);
        else if(deckOpen&&browserN&&browserKind==LIBRARY&&library_hidden(browserIds[deckIndex]))unknown_card(browserIds[deckIndex]);
        else if(deckOpen&&browserN&&glossaryOpen)glossary_draw(browserIds[deckIndex]);
        else if(deckOpen&&browserN)compare_draw(browserIds[deckIndex]);
        else if(deckOpen){art(SLATE,0,0,400,240);center(200,110,20,ICE,"Пусто");}
        else if(st==ST_BATTLE&&mode==3&&bt.handN)glossary_draw(bt.hand[sel]);
        else switch (st) {
        case ST_DRAFT: draft_draw(true);break;
        case ST_EVENT: event_draw(true);break;
        case ST_CAMP:   camp_draw(true);break;
        case ST_TITLE:title_draw();break;
        case ST_MAP:    map_layer(true); break;
        case ST_BATTLE: battle_draw_top(); break;
        case ST_CHEST: chest_draw(true); break;
        case ST_MERCHANT: merchant_draw(true);break;
        case ST_REWARD: reward_draw_top(); break;
        case ST_SPIRE: spire_draw(true);break;
        case ST_OVER: if(overlay==ABOUT_GAME)credits_draw(true);else result_draw(true);break;
        }

        if((st==ST_MAP||st==ST_CHEST)&&!deckOpen&&!overlay)draw_obtained();
        if(!overlay&&!deckOpen&&!tutorial&&!actTime){draw_gains();draw_upgrade();}
        if(tutorial==ITEM_TUTORIAL)mark_tutorial_slot();
        if(overlay&&!pauseMap&&overlay!=ABOUT_GAME&&st!=ST_TITLE)pause_draw_top();
        if(actTime&&st!=ST_TITLE&&!overlay)act_banner(true);
        static int fade;
        if(prev!=st&&!overlay)fade=duration(21);
        float veil=clamp(fade/(float)duration(21),0,1);
        if(fade)box(0,0,400,240,0x070e17,.72f*veil*veil);
        if(stereoOn){
            if(stereo_ready()){
                C2D_SceneBegin(right);
                stereo_right();
            }else{
                // Never present a partially replayed eye. Retry after cycling the slider.
                monoFallback=true;stereoOn=false;gfxSet3D(false);
            }
        }
        C2D_SceneBegin(bot);
        art(SLATE,0,0,320,240);
        if(overlay)menu_draw();else if(deckOpen)deck_draw();else switch (st) {
        case ST_DRAFT: draft_draw(false);break;
        case ST_EVENT: event_draw(false);break;
        case ST_CAMP:   camp_draw(false);break;
        case ST_TITLE:menu_draw();break;
        case ST_MAP:    if(mode==2)details();else map_layer(false); break;
        case ST_BATTLE: battle_draw_bot(); break;
        case ST_CHEST: chest_draw(false); break;
        case ST_MERCHANT: merchant_draw(false);break;
        case ST_REWARD: reward_draw_bot(); break;
        case ST_SPIRE: spire_draw(false);break;
        case ST_OVER: result_draw(false);break;
        }
        if(actTime&&st!=ST_TITLE)act_banner(false);
        if(tutorial)hint_draw();
        if(fade){box(0,0,320,240,0x070e17,.72f*veil*veil);if(!overlay)fade--;}
        if(stats&&st==ST_BATTLE&&!overlay&&!deckOpen&&!tutorial){
            box(0,89,117,31,0x040912,.94f);
            text(3,90,.42f,WHITE,0,"%u FPS  %u ms %s",fps,peak,"FULL");
            text(3,104,.38f,WHITE,0,"IO %u  RIG! %u",reads,fails);
        }
        C3D_FrameEnd(0);
#ifdef SCENE_CAPTURE
        if(captureDone)break;
#endif
        ++frames;
        unsigned elapsed=(unsigned)(osGetTime()-frameStart);
        if(elapsed>worst)worst=elapsed;
        if(bootTime){
            startupMs=(unsigned)(osGetTime()-bootTime);
            bootTime=0;
        }
        images_next_frame();
#ifdef STEREO_CHECK
        if(depth_done())break;
#endif
#ifdef RUN_CHECK
        if(rcFrame(elapsed,isNew))break;
#endif
#ifdef OLD_BENCH
        if(++benchFrame%150==0){
            u64 delta=osGetTime()-benchStart;
            logFile=fopen("sdmc:/oldbench.txt","a");
#ifdef CHURN
            if(logFile)fprintf(logFile,"reads=%u failures=%u total_failures=%u ",images_reads()-warmReads,rig_failures()-warmFails,rig_failures());
#endif
            if(logFile){fprintf(logFile,"enemies=%d FULL orbs=%d triggers=%d fallback=%d 120frames_ms=%llu\n",bt.eN,bt.orbN,bt.orbSerial,rigFallback,delta);fclose(logFile);}
            char path[64];snprintf(path,sizeof path,"sdmc:/scene%u.end",benchFrame/150-1);
            logFile=fopen(path,"w");if(logFile){fputs("end",logFile);fclose(logFile);}
            if(benchFrame==750)break;
        }
#endif
    }

    coin_poll(true);dim_stop_motion();aptUnhook(&life);
    rig_free();sounds_free();images_free();
#ifdef UPDATE_ONLY
    if(R_SUCCEEDED(dlcMount))romfsUnmount("hermit");
#endif
    romfsExit();
    
    C2D_Fini(); C3D_Fini(); gfxExit();
    return 0;
}
#endif
