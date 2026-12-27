// A defeat from a map event must never reuse the last encounter's monsters.
static bool defeatIntro,defeatBattle,hermitEnding;
static unsigned defeatTick,defeatSeed;
static void begin_result(State prev){
    defeatIntro=!won;defeatBattle=prev==ST_BATTLE;
    hermitEnding=won&&run.act==4&&slot5_run(&run);
    if(hermitEnding)sound(S_HM_GUN);
    defeatTick=tick;defeatSeed=run.seed+31u*run.floor+journal.total;
    if(defeatIntro){run.hp=0;sound(S_DEFEAT);}
    unsigned previous=spire_mask();
    log_result(&run,won);
    spireNewKey=won&&hero_id(&run)<3&&!run.variant?spire_mask()&~previous:0;
    keyTime=0;
}
static bool defeat_input(u32 k,touchPosition p){
    if(!defeatIntro)return false;
    if(tick-defeatTick>=(unsigned)duration(62)&&
       ((k&KEY_A)||((k&KEY_TOUCH)&&in(p,57,166,206,51)))){
        defeatIntro=false;sound(S_CLICK);
    }
    return true;
}
static void death_mist(unsigned age,float strength,bool front){
    float s=age*.008f;
    for(int j=front?12:0;j<(front?15:12);j++){
        float d=front?144:214+19*(j%4),r=s*(.36f+j*.026f)+j*2.38f;
        float x=34+j%4*112+53*sinf(r),y=43+j/4%3*73+26*cosf(r*.85f);
        paint(FX_env_death1+j%6,x-d*.5f,y-d*.5f,d,d,r*.4f,
              front?0xd2b0bb:j%3==0?0x944959:j%3==1?0x654763:0x4f4261,
              strength*(front?.11f:.43f));
    }
}
static void defeat_scene(bool top){
    unsigned age=tick-defeatTick;
    float dark=clamp(age/(float)duration(52),0,1);
    float show=clamp(((float)age-duration(34))/duration(34),0,1);
    if(!top){
        art(SLATE,0,0,320,240);
        box(0,0,320,240,0x0b050d,.68f);
        death_mist(age,.62f*dark,false);
        if(age>=(unsigned)duration(62)){
            char label[128];snprintf(label,sizeof label,"A   %s",tr("Продолжить"));
            button(57,166,206,51,label,true);
        }
        return;
    }
    art(scene_bg(),0,0,400,240);
    box(0,0,400,240,0x09050c,.22f+.76f*dark);
    death_mist(age,dark,false);
    paint(GLOW,26,24,345,230,0,0x985268,dark*(.44f+.1f*sinf(age*.035f)));
    paint(GLOW,-74,39,317,225,0,0x655790,dark*.34f);
    bool centerHero=defeatBattle&&surrounded();
    if(defeatBattle){
        for(int i=0;i<bt.eN;i++)if(bt.e[i].alive){
            int w,h;enemy_size(&bt.e[i],&w,&h);
            int x=foe_x(i);
            if(bt.eN==1)x+=11;
            actor(bt.e[i].kind,x,foe_bottom(i)-17,w*9/10,h*9/10,i+1);
        }
    }
    int x=centerHero?200:94;
    if(age<(unsigned)duration(28)){
        actor(6,x-((run.silent||slot5_run(&run))?0:22),170,run.silent?69:86,run.silent?65:66,0);
    }else{
        float settle=clamp(((float)age-duration(28))/duration(13),0,1);
        paint(GLOW,x-71,148,142,36,0,0x010005,.84f);
        paint(slot5_run(&run)?HM_FALLEN:run.silent==3?FALLEN3:FALLEN0+run.silent,x-48-(slot5_run(&run)?27:0),136-7*(1-settle)-(slot5_run(&run)?117:0),slot5_run(&run)?152:96,slot5_run(&run)?152:32,0,0xffffff,1);
    }
    box(0,24,400,216,0x120917,.2f*dark);
    death_mist(age,dark,true);
    if(!defeatIntro)box(0,24,400,216,0x05050b,.59f);
    header();
    if(show>0){
        int y=30-8*(1-show);
        paint(WIDE_RIBBON,85,y,230,49,0,0xcab9a5,show);
        if(show>.55f){
            const char *title=scene_line(29+defeatSeed%8);
            tl_box titleBox={152,20,10,16,1,1,TL_CENTER};
            tl_result r=fit_text(title,NULL,0,0,0,titleBox,WHITE,false);
            fit_text(title,NULL,0,124,y+18-r.height/2,titleBox,WHITE,true);
        }
    }
    if(defeatIntro&&age>(unsigned)duration(102)){
        float opacity=clamp(((float)age-duration(102))/duration(62),0,1);
        const char *line=scene_line(37+(defeatSeed/8)%15);
        float fs=12;
        while(fs>9&&measure(line,fs,false)>210)fs--;
        act_caption(line,74,fs,ICE,opacity);
    }
}
