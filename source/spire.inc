#include "gate_rects.h"
#include "heart_lines.h"

// Only standard victories advance the per-character Ascension cap. Keep the
// permanent sigil distinct from the three items gathered in a single run.
static unsigned spire_mask(void){
    unsigned bits=0;
    for(int j=0;j<3;j++)if(journal.level[j])bits|=1u<<j;
    return bits;
}
static bool keys_enabled(void){return spire_mask()==7;}
static const char *spire_line(int i){
    if(!uiLang)return heartRu[i];
    char key[20];snprintf(key,sizeof key,"!spire%d",i);
    const char *s=tr(key);
    return s==key?heartRu[i]:s;
}
enum {HEART_MEET,HEART_READY,HEART_HIT,HEART_DAZE,HEART_DOOR,HEART_OPEN,HEART_FALL};
static struct {int phase,age,score;bool passage;} spire;
static const u32 keyColors[]={0xff5047,0x49ff87,0x42b4ff};
static const char *hero_label(int id);
static unsigned spireNewKey;
static int keyTime;
static void spire_start(void){
    st=ST_SPIRE;won=false;outro=intro=actTime=mode=0;shop=deckOpen=false;
    spire.phase=HEART_MEET;spire.age=0;
    spire.passage=(run.seenEvents&ALL_KEYS)==ALL_KEYS;
    int scores[6];
    spire.score=run_scores(&run,true,scores);
    if(spire.score<0)spire.score=0;
    sound(S_PULSE);
}
static bool spire_can_advance(void){
    switch(spire.phase){
        case HEART_HIT:case HEART_DOOR:return spire.age>=56;
        case HEART_FALL:case HEART_OPEN:return false;
        default:return spire.age>=14;
    }
}
static void spire_update(u32 k,touchPosition p){
    int t=++spire.age;
    if(spire.phase==HEART_FALL){
        if(t>=85){clear_run();won=true;st=ST_OVER;}
        return;
    }
    if(spire.phase==HEART_OPEN){
        if(t==18||t==44||t==70)sound(S_KEY_IN);
        if(t==96)sound(S_GATE_OPEN);
        if(t>=164){
            enter_act(&run,4);
            strcpy(msg,"Акт IV    /    Финал");
            enter_map();act_begin();
        }
        return;
    }
    if(spire.phase==HEART_HIT&&t==19)sound(slot5_run(&run)?S_HM_GUN2:run.silent==2?S_THUNDER:S_CUT);
    if(spire.phase<HEART_DOOR&&t%96==0)sound(S_PULSE);
    if(!spire_can_advance()||!((k&KEY_A)||((k&KEY_TOUCH)&&in(p,30,189,260,42))))return;
    if(spire.phase==HEART_DAZE&&!spire.passage)spire.phase=HEART_FALL;
    else spire.phase++;
    spire.age=0;
    sound(spire.phase==HEART_DAZE||spire.phase==HEART_FALL?S_PULSE:S_CLICK);
}
static void gate_layer(int i,float dx,float alpha){
    const short *r=gateRects[i];
    if(alpha>0)paint(GATE_door_left+i,r[0]+dx,r[1],r[2],r[3],0,0xffffff,alpha);
}
static void spire_gate(void){
    float a=spire.phase==HEART_DOOR?ease01((spire.age-7)/43.f):1;
    int t=spire.phase==HEART_OPEN?spire.age:0;
    float slide=ease01((t-96)/66.f);
    if(slide>0)box(0,0,400,240,0xbbeeff,slide);
    for(int i=0;i<4;i++)gate_layer(i,(i&1?1:-1)*slide*206,a);
    for(int i=0;i<3;i++){
        float filled=ease01((t-26*i-2)/16.f);
        gate_layer(i+4,0,a*(1-ease01((t-86)/13.f)));
        gate_layer(i+7,0,filled*(1-ease01((t-86)/16.f)));
        if(filled>0&&t<104){
            const short *r=gateRects[i+7];
            paint(GLOW,r[0]+r[2]*.5f-64,r[1]+r[3]*.5f-64,128,128,0,keyColors[i],
                filled*(1-ease01((t-86)/18.f))*(.32f+.52f*(1-ease01((t-26*i-18)/14.f))));
        }
    }
    if(t>95)box(0,0,400,240,0xd5f5ff,ease01((t-122)/42.f));
}
static void spire_stage(void){
    int t=spire.age;
    bool door=spire.phase==HEART_DOOR,hit=spire.phase==HEART_HIT,fall=spire.phase==HEART_FALL;
    float rise=door?ease01(t/48.f):0;
    float pulseGlow=.5f+.5f*sinf(tick*.075f);
    backdrop(ENDING_BG);scene_depth(0);
    box(0,0,400,240,0x090718,.26f);
    if(spire.phase==HEART_OPEN)spire_gate();
    if(spire.phase!=HEART_OPEN){
        float x=run.silent?82:67;
        float y=166-rise*205;
        int d=t-20;
        paint(GLOW,159,y-187,247,223,0,0xc42158,.18f+.13f*pulseGlow);
        actor(HEART_BOSS,282+(hit&&d>=0&&d<15?4*sinf(d*1.4f):0),y,135,161,1);
        if(fall&&t>=26)paint(slot5_run(&run)?HM_FALLEN:run.silent==3?FALLEN3:FALLEN0+run.silent,x-41-(slot5_run(&run)?27:0),157-(slot5_run(&run)?117:0),slot5_run(&run)?152:96,slot5_run(&run)?152:32,0,0xffffff,1);
        else if(rise<1)actor(6,x+(hit?49*thrust(d):0),185,run.silent?75:96,run.silent?72:73,0);
        if(hit&&d>=0&&d<70){
            float alpha=1-ease01(d/20.f);
            paint(GLOW,178,-3,210,205,0,0xff9376,alpha);
            if(slot5_run(&run))paint(FX_attack_blunt_light,228,43,108,108,0,WHITE,alpha);
            else paint(FX_attack_slash_heavy,207,38,142,121,0,0xffffff,alpha);
            if(d<49)center(282,89-31*ease01(d/49.f),26,0xff685d,"%d",spire.score);
        }
        if(fall)box(0,0,400,240,0x08060e,.88f*ease01(t/26.f)*(1-ease01((t-26)/22.f))+.32f*ease01(t/42.f));
        if(door)spire_gate();
    }
    header();
}
static void spire_draw(bool top){
    if(top){spire_stage();return;}
    art(SLATE,0,0,320,240);
    paint(GLOW,24,-84,272,240,0,spire.phase==HEART_OPEN?0x59e9da:0xb83a61,.24f);
    center(160,16,18,AMBER,"%s",spire_line(0));
    int line=1,action=10;
    switch(spire.phase){
        case HEART_READY:line=2+run.silent;action=11;break;
        case HEART_HIT:line=spire.age<20?2+run.silent:6;break;
        case HEART_DAZE:case HEART_FALL:line=spire.passage?8:7;action=spire.passage?10:12;break;
        case HEART_DOOR:case HEART_OPEN:line=9;action=13;break;
    }
    const char *body=spire_line(line);
    char attack[1024];
    const char *n=strstr(body,"{score}");
    if(n){
        snprintf(attack,sizeof attack,"%.*s%d%s",(int)(n-body),body,spire.score,n+7);
        body=attack;
    }
    tl_box bounds={284,130,10,16,2,10,TL_CENTER};
    tl_result layout=fit_text(body,NULL,0,0,0,bounds,WHITE,false);
    fit_text(body,NULL,0,18,110-layout.height/2,bounds,WHITE,true);
    if(spire_can_advance()){
        char label[192];snprintf(label,sizeof label,"A  %s",spire_line(action));
        button(30,189,260,42,label,true);
    }
}
static void spire_key_draw(bool top){
    unsigned mask=spire_mask();
    int j=spireNewKey==1?0:spireNewKey==2?1:2;
    float a=ease01((keyTime-10)/36.f),glint=1-ease01((keyTime-46)/43.f);
    if(!top){
        art(SLATE,0,0,320,240);
        int pieces=(mask&1)+((mask>>1)&1)+(mask>>2);
        center(160,40,20,AMBER,"%s",spire_line(14));
        center(160,83,17,keyColors[j],"%s",tr(hero_label(j)));
        if(keyTime>=46)paint(GLOW,68,82,184,100,0,keyColors[j],glint*.26f);
        center(160,124,16,WHITE,"%s    %d / 3",tr("Открыто"),pieces-(keyTime<46));
        if(keyTime>68){
            char label[192];snprintf(label,sizeof label,"A  %s",spire_line(10));
            button(30,189,260,42,label,true);
        }
        return;
    }
    backdrop(ENDING_BG);scene_depth(0);
    box(0,0,400,240,0x060714,.81f);
    paint(GLOW,55,-25,290,290,0,keyColors[j],.11f+a*glint*.34f);
    if(mask==7&&keyTime>=48)paint(GLOW,78,-2,244,244,0,0xffcd78,.42f*sinf((keyTime-48)*.037f));
    art(SIGIL_slots,136,56,128,128);
    for(int i=0;i<3;i++)if((mask&~spireNewKey)&(1u<<i))art(SIGIL_red+i,136,56,128,128);
    float dx=j==0?-1:j==2?1:0,dy=j==1?-1:.66f;
    float size=128+30*(1-a);
    float cx=200+dx*92*(1-a),cy=120+dy*79*(1-a);
    paint(SIGIL_red+j,cx-size/2,cy-size/2,size,size,0,0xffffff,ease01(keyTime/16.f));
    if(keyTime>=46){
        float x=200+dx*30,y=120+dy*34;
        paint(GLOW,x-58,y-58,116,116,0,keyColors[j],glint);
        for(int i=0;i<12;i++){
            float ang=2.4f*i,r=(1-glint)*(48+5*(i%5)),w=4+8*glint;
            paint(GLOW,x+cosf(ang)*r-w/2,y+sinf(ang)*r-w/2,w,w,0,0xffefd9,glint);
        }
    }
    if(keyTime>110)box(0,0,400,240,0x060714,ease01((keyTime-110)/24.f));
}
static void spire_key_input(u32 k,touchPosition p){
    ++keyTime;
    if(keyTime==46)sound(S_KEY_IN);
    if(keyTime>=134||(keyTime>68&&((k&KEY_A)||((k&KEY_TOUCH)&&in(p,30,189,260,42)))))spireNewKey=0;
}
