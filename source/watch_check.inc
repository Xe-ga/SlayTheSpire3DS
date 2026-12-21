// Isolated Azahar diagnostic, never linked into a release.
static int step25,fail25;
static bool second25;
#define CHECK25(x) do{if(!(x)&&!fail25)fail25=__LINE__;}while(0)
static void rcPrepare(u32*k){
    *k=0;
    if(!step25){
        FILE *f=fopen("sdmc:/first.done","r");
        second25=f!=NULL;if(f)fclose(f);
        seenHints=ALL_HINTS;uiLang=0;tempo=1;
        if(second25){
            CHECK25(resume&&run.silent==3&&run.unlocks[3]==1);
            CHECK25(discovered(journal.seenRelics,I_PureWater)&&discovered(journal.seenPotions,P_Ambrosia));
            CHECK25(hero_open(3)&&!discovered(journal.seenPotions,P_StancePotion));
            change_menu(COLLECTION);archivePotions=true;archiveGroup=2;
        }else{
            journal.plays[0]=journal.plays[1]=1;journal.level[0]=1;change_menu(HERO_PICK);choose_hero(3);
            CHECK25(hero_open(3));
        }
    }
    if(fail25)return;
    if(step25==65){
        if(second25){
            change_menu(NO_MENU);open_browser(LIBRARY);library_page(3);
        }else{
            new_run();actTime=tutorial=0;run.floor=1;
            run.potions[0]=P_Ambrosia;run.hp=63;CHECK25(save_run(&run));
            start_battle(ROOM_NORMAL);intro=0;
            CHECK25(bt.handN==6&&bt.hand[5]==W_MIRACLE);
            bt.energy=3;bt.eN=1;init_enemy(&bt,bt.e,2,160);
            bt.hand[0]=W_ERUPTION;bt.hand[1]=W_THIRD_EYE;bt.hand[2]=W_TANTRUM;
            bt.hand[3]=W_WORSHIP;bt.hand[4]=W_VIGILANCE;sel=0;target=0;
        }
    }
    if(second25||step25<66)return;
    if(step25==117){try_play();CHECK25(bt.stance==WRATH);}
    if(step25==178){bt.energy=3;sel=0;try_play();CHECK25(bt.pick==PICK_SCRY);}
    if(step25==235){CHECK25(choose_card(&bt,-1));sel=0;try_play();}
    if(step25==338){CHECK25(bt.drawN>0&&!bt.waves&&bt.stance==WRATH);CHECK25(drink(&bt,0,0)&&bt.stance==DIVINITY);}
}
static void rcCapture(void){
    const char *name=NULL;
    if(step25==54)name=second25?"sdmc:/potions.bgr":"sdmc:/watcher.bgr";
    if(step25==111)name=second25?"sdmc:/library.bgr":"sdmc:/hand.bgr";
    if(step25==148)name="sdmc:/wrath.bgr";
    if(step25==224)name="sdmc:/scry.bgr";
    if(step25==374)name="sdmc:/divine.bgr";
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
    if(++step25<(second25?125:388)&&!fail25)return false;
    FILE*f=fopen(second25?"sdmc:/second.done":"sdmc:/first.done","w");
    if(f){fprintf(f,"new=%d boot=%d step=%d hero=%d hp=%d stance=%d error=%d\n",isNew,second25,step25,run.silent,run.hp,bt.stance,fail25);fclose(f);}
    return true;
}
#undef CHECK25
