// Isolated emulator test. No path in the production save directory is used.
static unsigned depthFrame;
static int depthError;
static float maxCmd;
static u64 depthStart,depthTimes[3];
static float depth_slider(void){
    return depthFrame>=342&&depthFrame<402?0:depthFrame>=402&&depthFrame<440?.5f:1;
}
static void depth_prepare(u32 *k){
    *k=0;
    if(depthFrame==8)*k=KEY_A;
    if(depthFrame==10){openingFrame=INTRO_LOGO+12;}
    if(depthFrame==12)openingFrame=INTRO_DONE;
    if(depthFrame==9&&(st!=ST_TITLE||openingFrame!=INTRO_DONE||overlay))depthError=__LINE__;
    if(depthFrame==18)change_menu(ABOUT_GAME);
    if(depthFrame==30)*k=KEY_A;
    if(depthFrame==31&&!roll.paused)depthError=__LINE__;
    if(depthFrame==36){
        roll.paused=false;roll.pos=roll.end-1;
    }
    if(depthFrame==39&&roll.pos!=roll.end)depthError=__LINE__;
    if(depthFrame==40)*k=KEY_B;
    if(depthFrame==41&&(overlay!=PREFERENCES||menuSel!=2))depthError=__LINE__;
    if(depthFrame==42)change_menu(OPTIONS);
    if(depthFrame==44){
        change_menu(NO_MENU);
        srand(23);run_new(&run);run.hints=0;seenHints=ALL_HINTS;
        start_battle(ROOM_NORMAL);intro=0;
        bt.eN=1;init_enemy(&bt,bt.e,GREEN_LOUSE,0);
    }
    if(depthFrame==96){
        cardMotion=true;fxSpan=fxTime=54;fxStep=0;
        played=bt.hand[0];playedCost=1;
        bt.relicGlow[run.relics[0]]=43;
    }
    if(depthFrame==198){
        bt.eN=5;
        for(int i=0;i<5;i++)init_enemy(&bt,bt.e+i,i==1?REPTOMANCER:DAGGER,0);
    }
    if(depthFrame==460){
        st=ST_TITLE;variant=0;openingFrame=INTRO_DONE;
        change_menu(HISTORY);historyTab=1;profileHero=0;
    }
    if(depthFrame==482){change_menu(OPTIONS);menuSel=2;}
    if(depthFrame==500){change_menu(COLLECTION);archivePotions=false;archiveGroup=1;archiveIndex=5;}
    if(depthFrame==518){change_menu(NO_MENU);customEditor=true;customRules=0;seedValue=0x6bdf99d3;}
    if(depthFrame==542)change_menu(SEED_ENTRY);
    if(depthFrame==568){change_menu(NO_MENU);customEditor=false;}
    if(depthFrame==592){
        run_new(&run);open_browser(LIBRARY);library_page(0);
    }
    if(depthFrame==610){
        deckOpen=false;change_menu(MODES);menuSel=1;*k=KEY_A;
    }
    if(depthFrame==628){
        variant=2;customEditor=true;
        customRules=RULE_BIT(MOD_CHIMERA)|RULE_BIT(MOD_VINTAGE)|RULE_BIT(MOD_CURSED);
        change_menu(RULES);ruleIndex=MOD_CURSED;
    }
    if(depthFrame==646){
        selectedSilent=chosenLevel=0;useSeed=true;new_run();actTime=0;
        if(!saved||!daily_has(&run,MOD_VINTAGE))depthError=__LINE__;
        change_menu(PAUSED);pausedRule=MOD_VINTAGE;
    }
    if(depthFrame==662){
        change_menu(NO_MENU);st=ST_TITLE;open_browser(LIBRARY);library_page(1);
        deckIndex=G_DEFEND-G_A_THOUSAND_CUTS;
    }
    if(depthFrame==680){library_page(0);deckIndex=C_SHOCKWAVE;}
    if(depthFrame==698||depthFrame==716){
        deckOpen=false;variant=2;useSeed=true;selectedSilent=1;seedValue=321;
        customRules=RULE_BIT(depthFrame==698?MOD_DRAFT:MOD_SEALED);new_run();
    }
    if(depthFrame==717||depthFrame==719)*k=KEY_A;
    if(depthFrame==718)*k=KEY_DRIGHT;
    if(depthFrame==734){
        st=ST_TITLE;customEditor=true;change_menu(RULES);ruleIndex=MOD_CHAOS;
        customRules=RULE_BIT(MOD_CHAOS)|RULE_BIT(MOD_SEALED);
    }
    if(depthFrame>=752){
        unsigned step=depthFrame>=1152?depthFrame-1152:(depthFrame-752)%100;
        if(!step){
            change_menu(NO_MENU);deckOpen=false;actTime=tutorial=0;softFx=false;
            deck_release(&run);srand(32);
            switch((depthFrame-752)/100){
                case 0:case 4:run_watcher(&run);break;
                case 1:run_new(&run);break;
                case 2:run_silent(&run);break;
                default:run_defect(&run);break;
            }
            start_battle(ROOM_NORMAL);intro=0;
            bt.energy=bt.maxEnergy=3;
        }
        if(step==(depthFrame>=1152?154:52))bt.energy=0;
        if(step==(depthFrame>=1152?190:80))bt.energy=3;
    }
    if(depthFrame==80||depthFrame==222||depthFrame==347)depthStart=osGetTime();
    if(depthFrame==180)depthTimes[0]=osGetTime()-depthStart;
    if(depthFrame==322)depthTimes[1]=osGetTime()-depthStart;
    if(depthFrame==397)depthTimes[2]=osGetTime()-depthStart;
}
// 4 seconds of the native, unscaled bottom-screen energy meter at 30 fps.
// Keep frame capture outside the timed sections of the performance test.
static void energy_capture(void){
    static FILE *out;
    if(depthFrame<1164||depthFrame%2)return;
    if(depthFrame==1164)out=fopen("sdmc:/energy33.bgr","wb");
    if(!out){depthError=__LINE__;return;}
    const u8 *fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
    GSPGPU_InvalidateDataCache(fb,72*240*3);
    static u8 frame[72*66*3];
    for(int x=0;x<72;x++)
        memcpy(frame+x*66*3,fb+(x*240+240-66)*3,66*3);
    if(fwrite(frame,1,sizeof frame,out)!=sizeof frame)depthError=__LINE__;
    if(depthFrame==1402){if(fclose(out))depthError=__LINE__;out=NULL;}
}
static void depth_capture(bool stereo){
    if(depthFrame>=1152){energy_capture();return;}
    bool menu=depthFrame>=460;
    if(depthFrame>=752){
        unsigned step=(depthFrame-752)%100;
        if(step!=10&&step!=26&&step!=48&&step!=58&&step!=76&&step!=94)return;
    }else if(menu){
        if(depthFrame!=480&&depthFrame!=495&&depthFrame!=513&&depthFrame!=540&&
           depthFrame!=551&&depthFrame!=566&&depthFrame!=590&&
           depthFrame!=606&&depthFrame!=624&&depthFrame!=642&&depthFrame!=660&&
           depthFrame!=678&&depthFrame!=696&&depthFrame!=714&&depthFrame!=732&&depthFrame!=750)return;
    }else{
        if(stereo!=(depth_slider()>0&&overlay!=OPTIONS))depthError=__LINE__;
        if(depthFrame!=6&&depthFrame!=15&&depthFrame!=35&&depthFrame!=90&&depthFrame!=122&&
           depthFrame!=335&&depthFrame!=400&&depthFrame!=432&&depthFrame!=454)return;
    }
    for(int i=0;i<=(menu||stereo);i++){
        bool lower=menu&&i;
        char path[64];snprintf(path,sizeof path,"sdmc:/depth%d-%u-%d.bgr",menu?31:30,depthFrame,i);
        FILE *f=fopen(path,"wb");if(!f){depthError=__LINE__;return;}
        const u8 *fb=gfxGetFramebuffer(lower?GFX_BOTTOM:GFX_TOP,(!menu&&i)?GFX_RIGHT:GFX_LEFT,NULL,NULL);
        static u8 sample[400*240*3];
        size_t n=(lower?320:400)*240*3;
        GSPGPU_InvalidateDataCache(fb,n);
        for(size_t j=0;j<n;j++)sample[j]=((const volatile u8 *)fb)[j];
        if(fwrite(sample,1,n,f)!=n)depthError=__LINE__;
        fclose(f);
    }
}
static bool depth_done(void){
    maxCmd=fmaxf(maxCmd,C3D_GetCmdBufUsage());
    if(++depthFrame<1404)return false;
    FILE*f=fopen("sdmc:/depth30.done","w");
    if(f){
        fprintf(f,"error_line=%d rig_failures=%u linear_free=%u cmd_peak_permille=%d stereo_1x100=%llu stereo_5x100=%llu mono_5x50=%llu\n",
            depthError,rig_failures(),(unsigned)linearSpaceFree(),(int)(maxCmd*1000),depthTimes[0],depthTimes[1],depthTimes[2]);
        fclose(f);
    }
    return true;
}
