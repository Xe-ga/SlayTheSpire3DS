// Isolated title-screen benchmark. Does not create a run or touch the save file.
static bool lab;
static int labCount=1,labAction=-1,labEnemy=2,labKey;
static const char *const labClip[]={"Ожидание","Попадание","Действие","Защита","Особое"};
static bool labOrbit(void){return labEnemy==HEXA||labEnemy==BRONZE_ORB;}
static int labLength(void){return labOrbit()?90:labEnemy>=WALKER?extraTicks[labEnemy-WALKER][labKey]:poses[labEnemy][labKey].ticks;}
static void lab_select(int dir){
    labEnemy=(labEnemy+dir+MONSTER_COUNT)%MONSTER_COUNT;
    labKey=0;labAction=-1;
}
static u64 labLast,labWindow;
static unsigned labFrames,labWorst,labFps;
static void labReset(void){
    labLast=labWindow=labFrames=labWorst=labFps=0;
    rigFallback=false;
}
static void lab_frame(C3D_RenderTarget *top,C3D_RenderTarget *bot,u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    if((k&KEY_B)||(tap&&in(p,12,188,296,42))){lab=false;return;}
    if((k&KEY_X)||(tap&&in(p,12,139,144,42))){bonesOn=!bonesOn;labReset();}
    if((k&KEY_DLEFT)||(tap&&in(p,12,85,110,45))){
        labCount=labCount==1?5:labCount-2;labReset();
    }else if((k&KEY_DRIGHT)||(tap&&in(p,198,85,110,45))){
        labCount=labCount==5?1:labCount+2;labReset();
    }
    if((k&(KEY_L|KEY_R))||(tap&&in(p,4,32,312,32))){
        lab_select((k&KEY_L)||(tap&&p.px<160)?-1:1);labReset();
    }
    if((k&KEY_A)||(tap&&in(p,164,139,144,42))){
        if(labOrbit())labKey=2;
        else{
            int key=labKey;
            labKey=0;
            for(int n=0;n<4;n++){
                key=key%4+1;
                if(labEnemy>=WALKER?extraTicks[labEnemy-WALKER][key]:poses[labEnemy][key].n){labKey=key;break;}
            }
        }
        labAction=0;
    }
    u64 now=osGetTime();
    if(labLast&&now>=labLast&&now-labLast<1000){
        unsigned dt=now-labLast;
        if(dt>labWorst)labWorst=dt;
        labFrames++;
        if(now-labWindow>=1000){
            labFps=(1000*labFrames+(now-labWindow)/2)/(now-labWindow);
            labWindow=now;labFrames=0;
        }
    }else{labReset();labWindow=now;}
    labLast=now;
    tick++;
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top,hex(0x101820));C2D_TargetClear(bot,hex(0x101820));
    C2D_SceneBegin(top);
    art(DUNGEON,0,0,400,240);
    for(int i=0;i<=labCount;i++){
        int x=!i?75:labCount==1?293:labCount==3?183+(i-1)*86:161+(i-1)*52;
        int w=!i?116:labCount==1?102:labCount==3?79:46;
        int h=i?98:81;
        int length=i?labLength():poses[24][1].ticks;
        bool active=labAction>=0&&labAction<length;
        float phase=active?labAction/(float)length:-1;
        paint(GLOW,x+(i?0:19)-w*.5f,181,w,13,0,0x050407,.88f);
        if(i&&labOrbit()){
            if(labEnemy==BRONZE_ORB)w=roundf(h*39.f/128);
            if(bonesOn)orbit_draw(labEnemy,x,187,w,h,i,phase);
            else old_orbit(labEnemy,x,187,w,h,i);
            continue;
        }
        bool air=i&&(labEnemy==8||labEnemy==BYRD||labEnemy==SPHERE);
        draw_pose(i?labEnemy:24,active?(i?labKey:1):0,phase,i,x,187,w,h,1,air,i?labEnemy:6);
    }
    box(0,0,400,30,0x08131e,.88f);
    center(200,6,16,rigFallback?0xff8877:ICE,rigFallback?"Ошибка сетки   /   Запасные кадры":
           bonesOn?(labOrbit()?"Составная анимация":"Скелетная анимация"):"Исходный режим");
    box(0,206,400,34,0x08131e,.88f);
    center(200,214,15,WHITE,"%u FPS      Макс. кадр  %u мс",labFps,labWorst);
    C2D_SceneBegin(bot);
    art(SLATE,0,0,320,240);
    center(160,10,22,AMBER,"Тест анимации");
    page_keys(160,38,132);center(160,39,14,ICE,"%s",ENEMIES[labEnemy].name);
    center(160,64,13,WHITE,labAction<0?labClip[0]:labKey?labClip[labKey]:"Только ожидание");
    button(12,85,110,45,"<",false);button(198,85,110,45,">",false);
    center(160,94,22,AMBER,"%d",labCount);
    button(12,139,144,42,bonesOn?"X  Кадры":"X  Скелет",true);
    button(164,139,144,42,"A  Действие",true);
    button(12,188,296,42,"B  В меню",false);
    C3D_FrameEnd(0);
    images_next_frame();
    if(labAction>=0&&++labAction>=labLength())labAction=-1;
}