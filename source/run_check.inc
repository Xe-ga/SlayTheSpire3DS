// Built only with RIG_LAB=1 RUN_CHECK=1. Dedicated SD profile, real input,
// save/load and drawing paths. Scripted room selection, not an AI playthrough.
enum { RC_FRAMES=96, RC_ROOMS=96 };
static unsigned rcFirst,rcInitial,rcSeen,rcTips,rcHold,rcTimer,rcStep,rcError;
static unsigned rcReads,rcSaves,rcReplays,rcPeak,rcCost[RC_FRAMES];
static u64 rcStart;
static bool rcBody;
static const char *const rcNames[]={"solo","shop","event","group","camp","nested","orbs","boss"};
static void rcVerify(bool value,int line){
    if(!value&&!rcError)rcError=line;
}
#define VERIFY(x) rcVerify((x),__LINE__)
static void rcSave(Run *copy){
    enter_map();
    VERIFY(saved);
    bool ok=load_saved_run(copy);
    VERIFY(ok&&memcmp(copy,&run,sizeof run)==0);
    if(ok)rcSaves++;
}
static void rcRoom(unsigned index){
    static Run copy;
    unsigned phase=index%8,act=index%24/8;
    if(index%24==0){
        srand(23);run_defect(&run);run.gold=3000;
    }else if(!phase)enter_act(&run,act+1);
    VERIFY(!deckOpen&&!returnPage&&!tutorial);
    rcSave(&copy);
    switch(phase){
    case 1:take_node(N_SHOP);break;
    case 2:{
        // Require an actual event, then re-enter it from the on-disk checkpoint.
        memset(run.unknown,0,sizeof run.unknown);
        rcSave(&copy);
        take_node(N_EVENT);
        int first=eventId;unsigned seen=run.seenEvents,more=run.moreEvents;
        VERIFY(st==ST_EVENT);
        run=copy;
        enter_map();take_node(N_EVENT);
        VERIFY(st==ST_EVENT&&eventId==first&&run.seenEvents==seen&&run.moreEvents==more);
        rcReplays++;
        break;
    }
    case 4:run.hp-=9;take_node(N_REST);break;
    case 5:
        take_node(N_TREASURE);reset_page(LIST,"Победа");
        give(GOODS_RELIC,act==0?I_Cauldron:act==1?I_EmptyCage:I_Astrolabe);
        break;
    default:
        take_node(phase==7?N_BOSS:N_FIGHT);
        intro=0;
        if(phase!=7){
            bt.eN=!phase?1:phase==3?3:5;
            for(int i=0;i<bt.eN;i++){
                int kind=phase==0?GREEN_LOUSE:phase==6?(i==1?REPTOMANCER:DAGGER):
                    act==0?(i==0?CHOSEN:i==1?MYSTIC:CENTURION):act==1?BYRD:(i==1?COLLECTOR:TORCH);
                init_enemy(&bt,bt.e+i,kind,0);
            }
        }
        if(phase==6){
            add_slots(&bt,7);bt.focus=2;
            for(int i=1;i<10;i++)channel(&bt,1+i%4);
        }
        break;
    }
    rcPeak=0;rcReads=images_reads();rcStart=osGetTime();
}
static void rcPrepare(u32 *k){
    *k=0;
    if(!rcBody){
        if(!rcTimer){
            rcInitial=seenHints;rcFirst=(seenHints&ITEM_HINTS)!=ITEM_HINTS;
            VERIFY(rcInitial==(rcFirst?0:ALL_HINTS));
            if(!rcFirst)VERIFY(resume&&run.floor==3&&has_relic(&run,I_Anchor)&&*potion_slot(0)==P_FirePotion);
            srand(23);run_new(&run);run.floor=3;run.hints=3u&~seenHints;
            enter_map();
        }
        if(rcTimer==2){
            app_lifecycle(APTHOOK_ONSUSPEND,NULL);app_lifecycle(APTHOOK_ONSLEEP,NULL);
            app_lifecycle(APTHOOK_ONWAKEUP,NULL);VERIFY(pausedBy==1&&!wakePending);
            app_lifecycle(APTHOOK_ONRESTORE,NULL);VERIFY(!pausedBy&&wakePending);
        }
        if(rcTimer==3)VERIFY(!wakePending&&!pausedBy);
        if(rcTimer==4&&tutorial==1)*k=KEY_B;
        if(rcTimer==10){
            reset_page(LIST,"Победа");give(GOODS_POTION,P_FirePotion);give(GOODS_RELIC,I_Anchor);
        }
        if(rcTimer==14||rcTimer==20)*k=KEY_A;
        if(tutorial==ITEM_TUTORIAL){
            if(++rcHold==12){
                rcSeen|=pendingHints[0].flag;
                rcTips++;*k=KEY_A;rcHold=0;
            }
        }
        return;
    }
    if(!rcTimer)rcRoom(rcStep);
    switch(rcStep%8){
    case 1:if(rcTimer==8||rcTimer==22)*k=KEY_A;else if(rcTimer==72||rcTimer==85)*k=KEY_B;break;
    case 4:if(rcTimer==6||rcTimer==80)*k=KEY_A;break;
    case 5:
        if(rcTimer==8||rcTimer==23||(deckOpen&&(rcTimer==38||rcTimer==53)))*k=KEY_A;
        if(rcTimer==66&&returnPage&&!deckOpen)*k=KEY_B;
        break;
    case 0:case 3:case 6:case 7:
        if(rcTimer==15||rcTimer==19)*k=KEY_A;
        if(rcTimer==60)*k=KEY_B;
        break;
    }
}
static void rcCapture(void){
    if(rcBody||rcHold!=7||tutorial!=ITEM_TUTORIAL)return;
    FILE*f=fopen(pendingHints[0].flag==HINT_POTION?"sdmc:/perf29-potion.bgr":"sdmc:/perf29-relic.bgr","wb");
    if(!f)return;
    for(int j=0;j<2;j++){
        const u8 *fb=gfxGetFramebuffer(j?GFX_BOTTOM:GFX_TOP,GFX_LEFT,NULL,NULL);
        size_t size=(j?320:400)*240*3;
        GSPGPU_InvalidateDataCache(fb,size);
        static u8 sample[400*240*3];
        for(size_t i=0;i<size;i++)sample[i]=((const volatile u8 *)fb)[i];
        fwrite(sample,1,size,f);
    }
    fclose(f);
}
static bool rcFinish(bool isNew){
    FILE *f=fopen(rcFirst?"sdmc:/perf29-boot.txt":"sdmc:/perf29-resume.txt","w");
    if(f){fprintf(f,"startup_ms=%u linear_free=%u\n",startupMs,(unsigned)linearSpaceFree());fclose(f);}
    f=fopen(rcFirst?"sdmc:/perf29-first.done":"sdmc:/perf29-second.done","w");
    if(f){
        fprintf(f,"new=%d before=%u after=%u prompts=%u types=%u rooms=%u saves=%u events=%u rig_fail=%u error_line=%u\n",
            isNew,rcInitial,seenHints,rcTips,rcSeen,rcStep,rcSaves,rcReplays,rig_failures(),rcError);
        fclose(f);
    }
    return true;
}
static bool rcFrame(unsigned elapsed,bool isNew){
    if(!rcBody){
        if(++rcTimer<135)return false;
        VERIFY(!optionsError&&seenHints==ALL_HINTS&&!pendingHintN&&!tutorial);
        VERIFY(rcFirst?(rcTips==2&&rcSeen==ITEM_HINTS):!rcTips);
        VERIFY(has_relic(&run,I_Anchor)&&*potion_slot(0)==P_FirePotion);
        Run copy;rcSave(&copy);
        if(rcFirst||rcError)return rcFinish(isNew);
        FILE *f=fopen("sdmc:/perf29-rooms.csv","w");
        if(f){
            fputs("room,scene,act,total_ms,cold_max,warm_ms,p95_ms,warm_max,reads,rig_fail,free_linear\n",f);
            fclose(f);
        }
        rcBody=true;rcTimer=0;
        return false;
    }
    rcCost[rcTimer]=elapsed;
    if(++rcTimer<RC_FRAMES)return false;
    unsigned total=(unsigned)(osGetTime()-rcStart),warm=0;
    if(rcStep%8==1||rcStep%8==4)VERIFY(st==ST_MAP);
    if(rcStep%8==5)VERIFY(!deckOpen&&!returnPage&&has_relic(&run,rcStep%24<8?I_Cauldron:rcStep%24<16?I_EmptyCage:I_Astrolabe));
    for(int i=0;i<16;i++)if(rcCost[i]>rcPeak)rcPeak=rcCost[i];
    for(int i=16;i<RC_FRAMES;i++){
        unsigned v=rcCost[i];warm+=v;
        int j=i;while(j>16&&rcCost[j-1]>v){rcCost[j]=rcCost[j-1];j--;}
        rcCost[j]=v;
    }
    FILE*f=fopen("sdmc:/perf29-rooms.csv","a");
    if(f){
        fprintf(f,"%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",rcStep+1,rcNames[rcStep%8],
            rcStep%24/8+1,total,rcPeak,warm,rcCost[91],rcCost[95],images_reads()-rcReads,rig_failures(),(unsigned)linearSpaceFree());
        fclose(f);
    }
    rcTimer=0;
    if(++rcStep==RC_ROOMS||rcError)return rcFinish(isNew);
    return false;
}
#undef VERIFY
