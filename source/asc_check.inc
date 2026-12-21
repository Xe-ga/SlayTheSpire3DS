// Two independent boots in an empty diagnostic SD profile. Use the actual
// battle outro and normal save code. Inject damage and block for a short,
// repeatable transition test, leaving enemy AI and turn boundaries live.
static int step24,fail24,next24;
static bool boot24;
#define CHECK24(x) do {if(!(x)&&!fail24)fail24=__LINE__;} while(0)
static void rcPrepare(u32 *k){
    *k=0;
    if(!step24){
        FILE *old=fopen("sdmc:/first.done","r");
        boot24=old!=NULL;
        if(old)fclose(old);
        seenHints=ALL_HINTS;
        journal.level[0]=journal.level[1]=journal.level[2]=1;
        if(boot24){
            CHECK24(resume&&run.boss==TIME_EATER&&run.secondBoss&&run.hp==36);
            if(resume)continue_run();
            next24=run.secondBoss;
        }else{
            CHECK24(!resume);
            selectedSilent=0;chosenLevel=20;seedValue=724;useSeed=true;variant=2;
            new_run();actTime=0;run.seenEvents|=ALL_KEYS;
            enter_act(&run,3);run.floor=16;run.hp=30;run.boss=TIME_EATER;
            while(mix(run.seed^0xa20b055u)&1u)run.seed++;
            start_battle(ROOM_BOSS);
            intro=0;bt.eN=3;
            for(int i=0;i<3;i++)init_enemy(&bt,bt.e+i,DARKLING,55);
        }
        CHECK24(st==ST_BATTLE&&run.difficulty==20&&run.deckN==11&&slots(&run)==2);
        CHECK24(floor_number(&run)==50+boot24&&run.bossWins==boot24);
    }
    if(fail24)return;
    if(st==ST_SPIRE)*k=KEY_A;
    if(!boot24){
        if(step24==4){raw_enemy(&bt,1,600);CHECK24(regrowing(bt.e+1));}
        if(step24==22||step24==53){enemyIndex=0;set_phase(RECOVER,1);}
        if(step24==105){
            CHECK24(bt.e[1].alive&&bt.e[1].f.hp==27);
            start_battle(ROOM_BOSS);intro=0;
        }
        if(step24==125){damage_all_raw(&bt,1000);CHECK24(battle_result(&bt)==1);after_battle();}
    }else{
        if(step24==125){
            CHECK24(bt.eN==3&&bt.e[2].kind==AWAKENED);
            FoePose prev[3];int hp[MAX_ENEMIES+1];remember(hp);
            for(int i=0;i<3;i++)prev[i]=foe_pose(i);
            damage_all_raw(&bt,1000);damage_all_raw(&bt,1000);fix_target(1);
            observe_foes(prev,3,hp);
            CHECK24(!battle_result(&bt)&&awakening(bt.e+2));
        }
        if(step24==185)finish_turn();
        if(step24==346){
            CHECK24(bt.e[2].phase==2&&bt.e[2].move==3&&bt.e[2].f.hp==320);
            CHECK24(enemyPhase==PLAYER&&bt.handN==5);
            bt.p.block=100;finish_turn();
        }
        if(step24==531){
            CHECK24(bt.e[2].move==4||bt.e[2].move==5);
            CHECK24(bt.p.hp==36);
            damage_all_raw(&bt,1000);CHECK24(battle_result(&bt)==1);after_battle();
        }
    }
}
static void rcCapture(void){
    const char *name=NULL;
    if(step24==120)name=boot24?"sdmc:/second.bgr":"sdmc:/first.bgr";
    else if(boot24){
        if(step24==178)name="sdmc:/down.bgr";
        if(step24==263)name="sdmc:/wake.bgr";
        if(step24==344)name="sdmc:/active.bgr";
        if(step24==414)name="sdmc:/echo.bgr";
    }else{
        if(step24==20)name="sdmc:/link.bgr";
        if(step24==52)name="sdmc:/regrow.bgr";
        if(step24==90)name="sdmc:/heal.bgr";
    }
    if(!name)return;
    FILE*f=fopen(name,"wb");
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

static bool rcFrame(unsigned elapsed,bool isNew){
    (void)elapsed;
    if(++step24<(boot24?1050:250)&&!fail24)return false;
    if(!boot24){
        next24=run.secondBoss;
        CHECK24(st==ST_BATTLE&&run.hp==36&&next24==AWAKENED);
        CHECK24(saved&&floor_number(&run)==51&&run.bossWins==1);
    }else{
        CHECK24(run.act==4&&st==ST_MAP&&run.bossWins==2&&floor_number(&run)==52);
        CHECK24(!run.secondBoss&&saved);
    }
    FILE*f=fopen(boot24?"sdmc:/second.done":"sdmc:/first.done","w");
    if(f){
        fprintf(f,"new=%d restart=%d boss2=%d bosses=%d act=%d floor=%d hp=%d saved=%d error=%d\n",
            isNew,boot24,next24,run.bossWins,run.act,floor_number(&run),run.hp,saved,fail24);
        fclose(f);
    }
    return true;
}
#undef CHECK24
