// Diagnostic build only. Boot with a real SD file in a new Azahar profile.
#define AZAHAR_PROBE
#include "../build/AzaharProbe.h"
static int fr;
static float peak;
static float depth_slider(void){return fr>=195?1:0;}
static void s5_log(void){
    FILE *f=fopen("sdmc:/slot5.log","a");
    if(f){
        fprintf(f,"f=%d pack=%d selected=%d addon=%d map=%d battle=%d hand=%d played=%d hp=%d,%d,%d energy=%d aim=%d block=%d peak=%d rig=%u\n",
            fr,slot5_present(),selectedSilent,slot5_run(&run),st==ST_MAP,st==ST_BATTLE,bt.handN,
            bt.cardsThisTurn,bt.e[0].f.hp,bt.e[1].f.hp,bt.e[2].f.hp,bt.energy,bt.aim,bt.p.block,(int)(1000*peak),rig_failures());
        fclose(f);
    }
}
static void depth_prepare(u32 *k){
    *k=0;
    if(fr==0){
        openingFrame=INTRO_DONE;seenHints=ALL_HINTS;pendingHintN=tutorial=0;
        uiLang=0;load_strings(0);st=ST_TITLE;variant=0;useSeed=false;
        journal.plays[0]=journal.plays[1]=1;journal.level[0]=1;
        change_menu(HERO_PICK);choose_hero(0);
    }
    if(fr==5)*k=KEY_DLEFT;
    if(fr==62)*k=KEY_A;
    if(fr==63)actTime=0;
    if(fr==78)*k=KEY_A;
    if(fr==92){
        FILE *check=fopen("sdmc:/slot5.log","a");
        if(check){fprintf(check,"neow=%d gifts=%d practice=%d\n",st==ST_EVENT&&eventId==NEOW&&neowPhase==NEOW_GIFTS,giftCount,run.variant);fclose(check);}
        enter_map();actTime=0;
        bool saved5=save_run(&run);Run copy={0};bool loaded5=load_saved_run(&copy);
        FILE *f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"saved=%d loaded=%d same=%d\n",saved5,loaded5,
            loaded5&&slot5_run(&copy)&&copy.deckN==10&&DECK_OF(&copy)[8]==H_Snapshot&&copy.seed==run.seed);fclose(f);}
        deck_release(&copy);
    }
    if(fr==108){
        start_battle(ROOM_NORMAL);intro=0;bt.eN=3;
        for(int i=0;i<bt.eN;i++){init_enemy(&bt,bt.e+i,0,0);bt.e[i].f.hp=bt.e[i].f.maxhp=42;}
        int hand[5]={H_Feint,H_Defend_Hermit,H_Snapshot,H_PistolWhip,H_Covet};
        bt.handN=5;memcpy(bt.hand,hand,sizeof hand);sel=2;target=0;
    }
    if(fr==170||fr==179)*k=KEY_A;
    if(fr==252){uiLang=1;load_strings(1);sel=0;}
    if(fr==265||fr==272)*k=KEY_A;
    if(fr==308){
        // Check both eyes against ordinary relics, including a wide DLC sprite.
        take_relic(&run,I_BurningBlood);take_relic(&run,I_FrozenEye);
        take_relic(&run,I_BlackPowder);take_relic(&run,I_Omamori);
    }
    if(fr==334){mode=1;inspectIndex=-1;effectPage=0;}
    if(fr==360){mode=0;begin_shop();st=ST_REWARD;page=STORE;shop=true;item=0;}
    if(fr==405){change_menu(HERO_PICK);st=ST_TITLE;choose_hero(4);}
    if(fr==461)*k=KEY_Y;
    if(fr==470)deckIndex=2;
    if(fr==473){
        discover_card(H_Dissolve);deckIndex=H_Dissolve-S5_FIRST;glossaryOpen=true;
    }
    if(fr==485){deckIndex=2;glossaryOpen=true;}
    if(fr==541){deckIndex=H_Dissolve-S5_FIRST;glossaryOpen=true;}
    if(fr==512)*k=KEY_Y;
    if(fr==540){uiLang=0;load_strings(0);}
    if(fr==552){deckIndex=H_Shortfuse-S5_FIRST;glossaryOpen=true;}
    if(fr==568)*k=KEY_B;
    if(fr>=580&&fr<780){
        int hero=(fr-580)/40;
        if((fr-580)%40==0){
            useSeed=false;variant=0;selectedSilent=hero;new_run();actTime=0;
            start_battle(ROOM_NORMAL);intro=0;bt.eN=1;
            init_enemy(&bt,bt.e,2,160);sel=target=0;
        }
        tick=66+(fr-580)%40;
    }
    if(fr==780){
        wideBattle=true;bt.eN=5;
        for(int i=0;i<5;i++)init_enemy(&bt,bt.e+i,0,0);
        bt.hand[0]=H_Defend_Hermit;sel=0;target=0;
    }
    if(fr==789)*k=KEY_A;
    if(fr==818){
        start_battle(ROOM_NORMAL);intro=0;wideBattle=false;bt.eN=2;
        for(int i=0;i<2;i++)init_enemy(&bt,bt.e+i,2,80);
        int hand[]={H_Feint,H_Horror,H_PistolWhip,H_Grudge,H_Adapt};
        bt.handN=5;memcpy(bt.hand,hand,sizeof hand);sel=1;target=0;
        bt.aim=bt.ward=bt.hNoon=bt.hBig=1;bt.aimBlock=4;
        bt.energy=card_cost(&bt,H_Horror);
    }
    if(fr==825||fr==832)*k=KEY_A;
    if(fr==868){mode=1;inspectIndex=0;effectPage=0;}
    if(fr==886){mode=1;inspectIndex=-1;}
    if(fr==904){
        mode=0;eventPending=campReward=false;actTime=0;run.floor=1;
        bt.escaped=false;begin_loot(ROOM_NORMAL);
        if(loot[0].type==GOODS_GOLD)accept_offer(-1);
        cursor=lootN-1;accept_offer(-1);rewardSel=1;
    }
    if(fr==940)*k=KEY_R;
    if(fr==974){
        Run copy={0};PendingRewards savedOffers={0};
        int before=run.gold;
        bool ok=load_checkpoint(&copy,&savedOffers)&&savedOffers.cardPage&&savedOffers.selection==1
                &&copy.gold==before&&savedOffers.cards[0][1]==reward[1]&&savedOffers.sold==1;
        FILE*f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"reward_reload=%d pending=%d count=%d gold=%d\n",ok,unclaimed,savedOffers.count,before);fclose(f);}
        if(ok){
            deck_release(&run);run=copy;heldRun=false;pendingRewards=savedOffers;
            memset(loot,0,sizeof loot);memset(reward,0,sizeof reward);
            st=ST_TITLE;continue_run();
        }else deck_release(&copy);
    }
    if(fr==985)*k=KEY_B;
    if(fr==1014){
        FILE*f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"reopened=%d pick=%d gold_taken=%d gold=%d\n",st==ST_REWARD&&page==CARDS_PICK,rewardSel,loot[0].sold,run.gold);fclose(f);}
    }
    if(fr==1022){
        st=ST_CAMP;shop=deckOpen=campReward=campSpent=false;mode=0;campSel=0;campAction=-1;
    }
    if(fr==1050){campSpent=true;campEnd=tick;}
    if(fr==1108){
        st=ST_OVER;won=true;run.act=4;begin_result(ST_BATTLE);
    }
    if(fr==1225)*k=KEY_A;
    if(fr==1240){st=ST_TITLE;resume=false;change_menu(NO_MENU);}
    if(fr==1284){
        st=ST_BATTLE;run.act=0;start_battle(ROOM_NORMAL);intro=0;
        sel=target=0;bt.energy=4;bt.handN=2;bt.hand[0]=H_Grudge;bt.hand[1]=H_Defend_Hermit;
    }
    if(fr==1312||fr==1318)*k=KEY_A;
    if(fr==1360||fr==1395){
        if(fr==1360){
            st=ST_BATTLE;start_battle(ROOM_NORMAL);intro=0;mode=0;bt.eN=1;
            init_enemy(&bt,bt.e,5,0);bt.e[0].f.str=9;bt.ward=1;
        }
        bt.p.block=0;bt.e[0].move=enemyIndex=hitIndex=actionMove=0;
        enemyPhase=WINDUP;phaseTime=1;
    }
    if(fr==1370||fr==1405){
        FILE*f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"hit=%d rugged=%d remaining=%d rig=%u\n",damage[0],ruggedImpact,bt.ward,rig_failures());fclose(f);}
    }
    if(fr==1420){
        slot5_start(&run);run.floor=2;run.gold=500;
        intro=enemyPhase=mode=0;deckOpen=false;previewMap=false;
        begin_shop();st=ST_MERCHANT;shop=false;
    }
    if(fr==1445||fr==1461)*k=KEY_A;
    if(fr==1480||fr==1514)*k=KEY_B;
    if(fr==1548){
        FILE *f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"shop_return=%d sold=%d balance=%d\n",st==ST_REWARD&&shop,merchant.stock[0].sold,run.gold);fclose(f);}
        run.floor=16;run.act=3;hermit.points=299;won=true;st=ST_OVER;shop=false;begin_result(ST_BATTLE);
    }
    if(fr==1610){
        read_history();
        FILE *f=fopen("sdmc:/slot5.log","a");
        if(f){fprintf(f,"history_ok=%d hermit_xp=%u tier=%u rank=%u plays=%u iron_xp=%u\n",!historyError,hermit.points,track_rank(hermit.points),hermit.level,hermit.plays,journal.points[0]);fclose(f);}
        st=ST_TITLE;resume=false;change_menu(HERO_PICK);choose_hero(4);
    }
    if(fr==1652){
        // Isolated screenshot profile, after recording the normal progress test.
        hermit.points=10000;
        for(int k=S5_FIRST;k<S5_END;k++)discover_card(k);
        *k=KEY_Y;
    }
    if(fr==1662){deckIndex=H_Manifest-S5_FIRST;glossaryOpen=true;}
    if(fr==1680)deckIndex=H_HighCaliber-S5_FIRST;
    if(fr==1696)deckIndex=H_Midnight-S5_FIRST;
    if(fr==1712)deckIndex=H_TakeCover-S5_FIRST;
    if(fr==1728)deckIndex=H_Misfire-S5_FIRST;
    if(fr==1744)deckIndex=H_SprayPray-S5_FIRST;
    if(fr==1760)deckIndex=H_Dissolve-S5_FIRST;
    if(fr==1776)browserIds[deckIndex]=H_HighCaliber+UPGRADE;
    if(fr==1||fr==50||fr==96||fr==159||fr==245||fr==329||fr==390||fr==450)s5_log();
}
static void depth_capture(bool stereo){
    if(fr==481||fr==548||fr==1675||fr==1690||fr==1706||fr==1724||fr==1738||fr==1754||fr==1770||fr==1786)probePair(fr);
    if(fr==74||fr==89||fr==1510||fr==1540||fr==1590||fr==1640)probePair(fr);
    if(fr==854||fr==879||fr==899||fr==935||fr==972||fr==1014||fr==1049||fr==1104||fr==1218||fr==1279||fr==1339||fr==1370||fr==1405)probePair(fr);
    if(fr==806){probePair(fr);if(stereo)probeFrame(fr,GFX_TOP,GFX_RIGHT);}
    if(fr>=580&&fr<780&&(fr-580)%40==35)probeFrame(fr,GFX_TOP,GFX_LEFT);
    if(fr==3||fr==352||fr==498||fr==535||fr==549||fr==566||fr==50||fr==154||fr==238||fr==324||fr==391||fr==451){
        probePair(fr);if(stereo)probeFrame(fr,GFX_TOP,GFX_RIGHT);
    }
}
static bool depth_done(void){
    peak=fmaxf(peak,C3D_GetCmdBufUsage());
    if(++fr<1790)return false;
    FILE *f=fopen("sdmc:/slot5.done","w");if(f){fputs("done",f);fclose(f);}return true;
}
