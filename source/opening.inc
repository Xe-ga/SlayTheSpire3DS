#include "credits30.h"
_Static_assert(sizeof creditLines/sizeof *creditLines==LANG_COUNT,"Credits language order");
enum { INTRO_LOGO=101, INTRO_TEAM=219, INTRO_DONE=303 };
#if defined(UI_TEST)||defined(RUN_CHECK)||defined(OLD_BENCH)||defined(SCENE_CAPTURE)
static int openingFrame=INTRO_DONE;
#else
static int openingFrame;
#endif
static float reveal(float t){
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}
static void opening_draw(bool top){
    int team=openingFrame>=INTRO_LOGO;
    int age=team?openingFrame-INTRO_LOGO:openingFrame;
    float opacity=reveal(age/18.f)*reveal(((team?INTRO_TEAM:INTRO_LOGO)-openingFrame)/18.f);
    if(!top){
        box(0,0,320,240,0x040710,1);
        key_hint(160,201,260,13,ICE,"B  Пропустить");
        return;
    }
    box(0,0,400,240,0x03060b,1);
    scene_depth(2.6f);
    paint(GLOW,5,-52,390,344,0,team?0x406990:0x305974,.23f*opacity);
    scene_depth(.7f);
    if(!team){
        float s=180+8*reveal(age/101.f);
        paint(MEGA30,200-s/2,120-s/2,s,s,0,0xffffff,opacity);
    }else{
        if(age==18)warm_clip(TITLE30_SKY,3,2);
        for(int i=0;i<11;i++){
            int a=(age+i*17)%125;
            paint(GLOW,20+(i*101)%351,219-a*1.52f,7,7,0,AMBER,.50f*sinf(a*.025f));
        }
        scene_depth(0);
        fit_text(creditLines[uiLang][0]+1,NULL,0,14,63,(tl_box){372,25,11,18,1,1,TL_CENTER},AMBER,true);
        int span=(int)(76*reveal(age/32.f));
        box(200-span,95,span*2,1,0xffcc80,.56f);
        center(200,109,19,WHITE,"Anthony Giovannetti");
        center(200,137,19,WHITE,"Casey Yano");
        box(0,0,400,240,0x03060b,1-opacity);
    }
    scene_depth(0);
}
// Keep animation continuous even when a dialog is dismissed mid-fade.
static float logoStart=1;
static unsigned logoAt;
static float title_opacity(void){
    float t=reveal((menuClock-logoAt)/17.f);
    return logoStart+((overlay?0.f:1.f)-logoStart)*t;
}
static void title_reveal(void){
    float time=openingFrame-INTRO_TEAM;
    float settle=1-reveal(time/84.f);
    float pad=4*stereo_strength();
    scene_depth(3.8f);
    art(TITLE30_SKY,-pad-5*settle,-6*settle,400+2*pad+10*settle,240+6*settle);
    scene_depth(2.55f);
    art(TITLE30_SPIRE,-pad-19*settle,-23*settle,400+2*pad+38*settle,240+23*settle);
    scene_depth(1.65f);
    art(TITLE30_CLOUDS,-pad-6-24*settle+6*sinf(menuClock*.0023f),-4-32*settle,412+2*pad+48*settle,244+32*settle);
    paint(MENU_CLOUD,-25+22*sinf(menuClock*.0035f)-20*settle,6-14*settle,450,226,0,0xffffff,.42f);
    scene_depth(.55f);
    float introAlpha=reveal((time-13)/49.f), visible=title_opacity();
    float appearing=introAlpha*visible;
    float cy=113+2*sinf(menuClock*.017f)+21*(1-introAlpha)-14*(1-visible);
    if(appearing>0&&uiLang>=23)paint(TITLE30_ZH,48,cy-54,304,108,0,0xffffff,appearing);
    else if(appearing>0)paint(MENU_LOGO,103,cy-85,194,170,0,0xffffff,appearing);
    scene_depth(0);
    for(int i=0;i<18;i++){
        int age=(menuClock+i*37)%207;
        float f=sinf(age*.0151f);
        float x=20+(i*109)%375+12*sinf((age+i*17)*.026f);
        paint(GLOW,x,235-age,9,9,0,0xff9b38,.8f*f);
        box(x+4,239-age,1.6f,2.5f,0xffdf83,.8f*f);
    }
    if(time<32)box(0,0,400,240,0x03060b,1-reveal(time/32.f));
}

// Measured once on entry. Accelerating, rewinding and seeking all use the
// same scroll position. Stop on the final thank-you until the player exits.
static struct {
    float pos,end;
    int count,offset[320];
    bool paused,seeking;
} roll;
static void credits_begin(void){
    memset(&roll,0,sizeof roll);
    const char *const *rows=creditLines[uiLang];
    int y=153;
    for(int i=0;rows[i]&&i<320;i++){
        bool heading=rows[i][0]=='H';
        if(i&&heading)y+=rows[i+1]&&rows[i+2]?16:110;
        roll.offset[roll.count++]=y;
        y+=heading?26:19;
    }
    roll.end=roll.offset[roll.count-1]-130;
}
static void credits_move(u32 k,touchPosition p){
    u32 held=held_directions()|k;
    if(k&KEY_TOUCH)roll.seeking=in(p,24,144,272,48);
    if(!(held&KEY_TOUCH))roll.seeking=false;
    if(roll.seeking){
        roll.pos=roll.end*clamp((p.px-26)/268.f,0,1);
        return;
    }
    if((k&KEY_A)||((k&KEY_TOUCH)&&in(p,155,195,165,45))){
        if(roll.pos>=roll.end){roll.pos=0;roll.paused=false;}
        else roll.paused=!roll.paused;
        return;
    }
    if((held&KEY_TOUCH)&&in(p,0,144,24,48))held|=KEY_L;
    if((held&KEY_TOUCH)&&in(p,296,144,24,48))held|=KEY_R;
    if(held&(KEY_DUP|KEY_L))roll.pos-=5;
    else if(held&(KEY_DDOWN|KEY_R))roll.pos+=5;
    else if(!roll.paused)roll.pos+=roll.end/(72.f*60);
    roll.pos=clamp(roll.pos,0,roll.end);
}
static void credits_draw(bool top){
    if(top){
        backdrop(TITLE);
        paint(MENU_CLOUD,-25+16*sinf(menuClock*.005f),0,450,235,0,0xb3caf2,.52f);
        scene_depth(0);
        box(0,0,400,240,0x030915,.86f);
        const char *const *rows=creditLines[uiLang];
        for(int i=0;i<roll.count;i++){
            float y=roll.offset[i]-roll.pos;
            if(y<-26)continue;
            if(y>240)break;
            bool heading=*rows[i]=='H';
            const char *name=rows[i]+1;
            float size=heading?17:14;
            float width=measure(name,size,false);
            if(width>377){size*=377/width;width=377;}
            lines(200-width*.5f,y,size,heading?AMBER:WHITE,0,name,true);
        }
        for(int j=0;j<14;j++){
            float a=(14-j)/14.f;
            box(0,j*2,400,2,0x030915,a);
            box(0,238-j*2,400,2,0x030915,a);
        }
        return;
    }
    art(MENU_GROUND,0,0,320,240);
    box(0,0,320,240,0x030918,.72f);
    if(uiLang>=23)paint(CREDITS30_ZH,34,-60,252,252,0,0xffe1a0,1);
    else paint(CREDITS30,80,-14,160,160,0,0xffe1a0,1);
    center(160,124,13,ICE,"Mega Crit");
    float filled=268*roll.pos/roll.end;
    box(26,166,268,4,0x567585,.8f);
    box(26,166,filled,4,AMBER,1);
    paint(GLOW,filled+11,153,30,30,0,AMBER,.8f);
    art(OPT_slider,filled+20,157,12,22);
    art(PAD_LB,6,160,15,15);art(PAD_RB,299,160,15,15);
    button(7,199,112,36,"B  Назад",false);
    button(155,199,158,36,roll.paused||roll.pos>=roll.end?"A  Продолжить":"A  Пауза",true);
}
