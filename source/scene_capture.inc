// Optional GPU regression capture for Azahar. No playthrough or profile writes.
static void preview_room(unsigned frame,u32 *keys){
    *keys=0;
    if(!frame){
        resume=false;overlay=NO_MENU;menuSel=0;
        uiLang=0;tempo=1;cardMotion=true;softFx=false;
        srand(37);run_new(&run);run.hints=0;
    }
    if(frame==35)begin_event(true);
    if(frame==76||frame==118)*keys=KEY_A;
    if(frame==165){
        run.act=2;run.floor=4;run.gold=599;
        run.potions[0]=P_EnergyPotion;run.potions[1]=P_Elixir;run.thirdPotion=P_EssenceOfSteel;
        take_node(N_SHOP);
    }
    if(frame==215)*keys=KEY_A;
    if(frame==221||frame==290){cursor=frame==221?0:1;*keys=KEY_A;}
    if(frame==360){
        reset_page(BOSS_ITEMS,"Реликвия босса");
        bossItems[0]=I_TinyHouse;bossItems[1]=I_Astrolabe;bossItems[2]=I_EmptyCage;
    }
    if(frame==395){take_node(N_REST);campSel=1;}
    if(frame==436||frame==460)*keys=KEY_A;
    if(frame==607){
        run.act=2;run.floor=3;start_battle(ROOM_NORMAL);intro=0;
        bt.eN=3;for(int j=0;j<3;j++)init_enemy(&bt,bt.e+j,BYRD,31);
    }
    if(frame==655){
        run.boss=CHAMP;run.floor=16;start_battle(ROOM_BOSS);intro=0;
        st=ST_OVER;run.hp=0;won=false;defeatIntro=defeatBattle=true;
        defeatTick=tick;defeatSeed=4;sound(S_DEFEAT);
    }
}
static bool preview_capture(unsigned frame,bool isNew){
    static const unsigned times[]={31,72,113,156,206,283,352,390,427,495,512,530,590,646,680,727,836};
    for(unsigned i=0;i<sizeof times/sizeof *times;i++)if(frame==times[i]){
        FILE *f=fopen("sdmc:/scenes-c.bgr",i?"ab":"wb");
        if(!f)return true;
        for(int j=0;j<2;j++){
            const u8 *fb=gfxGetFramebuffer(j?GFX_BOTTOM:GFX_TOP,GFX_LEFT,NULL,NULL);
            size_t size=(j?320:400)*240*3;
            GSPGPU_InvalidateDataCache(fb,size);
            // Do not hand a non-contiguous emulator mapping to the FS service.
            static u8 sample[400*240*3];
            for(size_t j=0;j<size;j++)sample[j]=((const volatile u8 *)fb)[j];
            fwrite(sample,1,size,f);
        }
        fclose(f);
    }
    // At 60 ticks/s, every third upper screen represents 50 ms of game time.
    if((frame>=444&&frame<606&&frame%3==0)||(frame>=657&&frame<864&&frame%3==0)){
        const u8 *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
        static u8 image[400*240*3];
        GSPGPU_InvalidateDataCache(fb,sizeof image);
        for(size_t k=0;k<sizeof image;k++)image[k]=((const volatile u8 *)fb)[k];
        FILE *f=fopen("sdmc:/motion-c.bgr",frame==444?"wb":"ab");
        if(f){fwrite(image,1,sizeof image,f);fclose(f);}
    }
    if(frame!=866)return false;
    FILE *done=fopen("sdmc:/scenes-c.end","w");
    if(done){fprintf(done,"isNew=%d frames=%u rigFailures=%u",isNew,frame,rig_failures());fclose(done);}
    return true;
}
