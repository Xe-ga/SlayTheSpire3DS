// Appended to the test stream after the turn-button capture.
{
#define SCENE(v) do{if(!(v))return 26000+__LINE__;}while(0)
#define BOTH(draw) do{draw(true);screen();art(SLATE,0,0,320,240);draw(false);screen();}while(0)
    uiLang=0;tempo=1;cardMotion=true;gainPaused=false;actTime=0;tick=3200;
    upgradeFx.n=0;hpFlash=0;overlay=NO_MENU;deckOpen=false;returnPage=0;
    run_new(&run);run.floor=4;campSpent=campReward=false;
    st=ST_TITLE;resume=false;menuSel=0;title_draw();screen();menu_draw();screen();
    menu_update(KEY_TOUCH,(touchPosition){91,120});SCENE(overlay==HISTORY);
    menu_update(KEY_B,p);SCENE(overlay==NO_MENU);
    resume=true;menuSel=3;title_draw();screen();menu_draw();screen();
    menu_update(KEY_TOUCH,(touchPosition){91,139});SCENE(overlay==HISTORY);
    menu_update(KEY_B,p);resume=false;
    run_new(&run);returnVisit=false;begin_event(true);gifts[0]=NW_HP;gifts[2]=NW_CHANGE;neowPrice=NW_NONE;tick+=32;BOTH(event_draw);
    event_update(KEY_A,p);tick+=42;BOTH(event_draw);
    eventSel=2;event_update(KEY_A,p);SCENE(deckOpen);
    browser_update(KEY_B,p);SCENE(!deckOpen&&neowPhase==NEOW_GIFTS);
    eventSel=0;event_update(KEY_A,p);tick+=34;BOTH(event_draw);
    SCENE(neowPhase==NEOW_GRANTED&&run.maxhp==88);
    event_update(KEY_A,p);SCENE(st==ST_MAP);
    run.act=2;run.floor=2;run.gold=999;
    run.potions[0]=P_EnergyPotion;run.potions[1]=P_Elixir;run.thirdPotion=P_EssenceOfSteel;
    take_node(N_SHOP);tick+=40;BOTH(merchant_draw);
    merchant_update(KEY_A,p);SCENE(st==ST_REWARD&&shop);
    cursor=0;accept_offer(-1);tick+=63;SCENE(buyLine==0);
    reward_draw_top();screen();reward_draw_bot();screen();
    cursor=1;accept_offer(-1);tick+=75;SCENE(buyLine==1);
    reward_draw_top();screen();reward_draw_bot();screen();
    reward_update(KEY_B,p);merchant_update(KEY_B,p);merchant_update(KEY_A,p);SCENE(st==ST_MAP);
    reset_page(BOSS_ITEMS,"Реликвия босса");
    bossItems[0]=I_TinyHouse;bossItems[1]=I_Astrolabe;bossItems[2]=I_EmptyCage;
    reward_draw_top();screen();reward_draw_bot();screen();
    run_new(&run);run.act=2;run.floor=4;take_node(N_REST);BOTH(camp_draw);
    campSel=1;camp_update(KEY_A,p);SCENE(deckOpen);
    GainBefore beforeSmith;gain_before(&beforeSmith);browser_update(KEY_A,p);gain_after(&beforeSmith,ST_CAMP);
    SCENE(st==ST_CAMP&&upgradeFx.n==1&&campSpent);
    for(int i=1;i<=128;i++){
        tick++;GainBefore snapshot;gain_before(&snapshot);gain_after(&snapshot,ST_CAMP);
        if(i==27||i==46||i==65||i==128){camp_draw(true);draw_upgrade();screen();camp_draw(false);screen();}
        if(i==64){camp_update(KEY_A,p);SCENE(st==ST_CAMP);}
    }
    camp_update(KEY_TOUCH,(touchPosition){160,198});SCENE(st==ST_MAP);
    run_silent(&run);run.act=3;run.floor=5;run.hp=15;take_node(N_REST);BOTH(camp_draw);
    camp_update(KEY_A,p);int afterRest=run.hp;camp_update(KEY_A,p);
    SCENE(afterRest==run.hp&&afterRest>15&&campSpent);tick+=65;camp_update(KEY_A,p);SCENE(st==ST_MAP);
    run_defect(&run);run.act=4;run.floor=1;take_node(N_REST);BOTH(camp_draw);
    run_new(&run);run.act=2;run.floor=16;run.boss=CHAMP;start_battle(ROOM_BOSS);intro=0;
    bt.p.hp=0;st=ST_OVER;won=false;begin_result(ST_BATTLE);
    SCENE(defeat_input(KEY_A,p)&&defeatIntro);tick+=144;BOTH(result_draw);
    SCENE(defeat_input(KEY_A,p)&&!defeatIntro);BOTH(result_draw);
    for(int hero=1;hero<=2;hero++){
        run.silent=hero;begin_result(ST_EVENT);tick+=170;
        SCENE(!defeatBattle);BOTH(result_draw);
    }
    run_new(&run);run.act=2;run.floor=3;start_battle(ROOM_NORMAL);intro=0;
    bt.eN=3;for(int j=0;j<3;j++){bt.e[j]=bt.e[0];bt.e[j].kind=BYRD;bt.e[j].wings=3;bt.e[j].move=0;}
    battle_draw_top();screen();battle_draw_bot();screen();
    for(int lang=0;lang<LANG_COUNT;lang++){
        uiLang=lang;SCENE(load_strings(lang));
        for(int j=0;j<52;j++)SCENE(*scene_line(j)&&strncmp(scene_line(j),"!scene",6)&&(lang==0||scene_line(j)!=sceneRu[j]));
    }
    uiLang=0;
    for(int j=0;j<2;j++){
        run_new(&run);run.floor=4;take_relic(&run,j?I_Shovel:I_DreamCatcher);take_node(N_REST);
        campSel=j?2:0;camp_update(KEY_A,p);SCENE(campReward&&st==ST_REWARD);
        reward_update(KEY_B,p);SCENE(campSpent&&!campReward&&st==ST_CAMP);
        tick+=66;camp_update(KEY_A,p);SCENE(st==ST_MAP);
    }
    run_new(&run);begin_event(true);gifts[2]=NW_CHANGE;neowPrice=NW_NONE;
    event_update(KEY_A,p);eventSel=2;event_update(KEY_A,p);
    SCENE(deckOpen);browser_update(KEY_A,p);
    SCENE(!deckOpen&&neowPhase==NEOW_GRANTED&&run.deckN==10);
    event_update(KEY_A,p);SCENE(st==ST_MAP);
    run_new(&run);begin_event(true);gifts[1]=NW_LAMENT;event_update(KEY_A,p);
    eventSel=1;event_update(KEY_A,p);SCENE(neowPhase==NEOW_GRANTED);
    event_update(KEY_A,p);SCENE(st==ST_MAP);
    run_new(&run);run.floor=3;take_relic(&run,I_CoffeeDripper);take_relic(&run,I_FusionHammer);
    take_node(N_REST);camp_update(0,p);SCENE(campSpent&&campSel<0);
    tick+=66;camp_update(KEY_A,p);SCENE(st==ST_MAP);
    run_new(&run);run.floor=4;take_relic(&run,I_PeacePipe);take_node(N_REST);
    campSel=2;camp_update(KEY_A,p);SCENE(deckOpen);
    browser_update(KEY_B,p);SCENE(!deckOpen&&!campSpent);
    camp_update(KEY_A,p);browser_update(KEY_A,p);SCENE(campSpent&&run.deckN==9);
    tick+=66;camp_update(KEY_A,p);SCENE(st==ST_MAP);
    run_new(&run);run.floor=4;take_relic(&run,I_Girya);take_node(N_REST);
    campSel=2;camp_update(KEY_A,p);camp_update(KEY_A,p);
    SCENE(campSpent&&run.count[I_Girya]==1);
    tick+=66;camp_update(KEY_A,p);SCENE(st==ST_MAP);
    run_new(&run);run.gold=0;begin_shop();accept_offer(-1);SCENE(buyLine<0);
    run.gold=999;cursor=13;accept_offer(-1);SCENE(deckOpen);
    browser_update(KEY_A,p);SCENE(!deckOpen&&buyLine==0);
    // Acquisitions with a full belt, replacement, nested rewards and animation delays.
    {
        GainBefore snap;
        memset(gains,0,sizeof gains);upgradeFx.n=0;obtainedId=-1;
        run_new(&run);run.floor=3;seenHints=3;run.hints=0;tutorial=pendingHintN=0;
        gainPaused=false;cardMotion=true;stamp=0;mode=0;
        take_relic(&run,I_PotionBelt);
        SCENE(slots(&run)==5);
        for(int j=0;j<5;j++)*potion_slot(j)=1;
        reset_page(LIST,"Победа");give(GOODS_POTION,P_FirePotion);give(GOODS_RELIC,I_Anchor);
        gain_before(&snap);reward_update(KEY_A,p);SCENE(page==SWAP);
        reward_update(KEY_B,p);check_item_gains(&snap,ST_REWARD);SCENE(!pendingHintN);
        reward_update(KEY_A,p);swapIndex=4;reward_update(KEY_A,p);
        gain_after(&snap,ST_REWARD);check_item_gains(&snap,ST_REWARD);start_tutorial();
        SCENE(!tutorial&&pendingHintN==1&&pendingHints[0].id==P_FirePotion);
        gain_before(&snap);reward_update(KEY_A,p);gain_after(&snap,ST_REWARD);check_item_gains(&snap,ST_REWARD);
        SCENE(pendingHintN==2&&pendingHints[1].id==I_Anchor&&!item_hint_ready());
        gain_before(&snap);
        for(int j=0;j<100;j++){tick++;gain_after(&snap,ST_REWARD);}
        deckOpen=true;start_tutorial();SCENE(!tutorial);deckOpen=false;
        for(int j=0;j<2;j++){
            start_tutorial();SCENE(tutorial==ITEM_TUTORIAL);
            reward_draw_top();mark_tutorial_slot();screen();SCENE(hint_draw());screen();
            for(int lang=0;lang<LANG_COUNT;lang++){
                uiLang=lang;SCENE(load_strings(lang));
                volatile Cmd *mark=out;
                SCENE(hint_draw());out=mark;
            }
            uiLang=0;
            hint_update(KEY_TOUCH,(touchPosition){4,10});SCENE(tutorial==ITEM_TUTORIAL);
            hint_update(j?KEY_TOUCH:KEY_A,(touchPosition){162,216});
            SCENE(!tutorial&&pendingHintN==1-j&&seenHints==(j?15:7));
        }
        check_item_gains(&snap,ST_REWARD);SCENE(!pendingHintN);
        seenHints=3;cardMotion=false;run_new(&run);gain_before(&snap);
        take_relic(&run,I_BlackBlood);
        check_item_gains(&snap,ST_TITLE);SCENE(!pendingHintN);
        run.variant=1;check_item_gains(&snap,ST_EVENT);SCENE(!pendingHintN);
        run.variant=0;check_item_gains(&snap,ST_EVENT);
        SCENE(pendingHintN==1&&pendingHints[0].id==I_BlackBlood);
        start_tutorial();SCENE(tutorial==ITEM_TUTORIAL);hint_update(KEY_B,p);
        SCENE(seenHints==11&&!pendingHintN);
        seenHints=3;run_new(&run);run.floor=4;gain_before(&snap);
        reset_page(LIST,"Победа");give(GOODS_RELIC,I_Cauldron);
        reward_update(KEY_A,p);check_item_gains(&snap,ST_REWARD);
        SCENE(returnPage==BACK_LIST&&lootN==5&&pendingHintN==1&&!item_hint_ready());
        gain_before(&snap);reward_update(KEY_A,p);check_item_gains(&snap,ST_REWARD);
        SCENE(pendingHintN==2&&!item_hint_ready());reward_update(KEY_B,p);
        SCENE(!returnPage&&item_hint_ready());
        start_tutorial();SCENE(pendingHints[0].flag==HINT_RELIC);
        hint_update(KEY_A,p);start_tutorial();SCENE(pendingHints[0].flag==HINT_POTION);
        hint_update(KEY_A,p);SCENE(!pendingHintN&&seenHints==ALL_HINTS);
        // Exhaustively measure the two item fields, including legacy localization names.
        for(int lang=0;lang<LANG_COUNT;lang++){
            uiLang=lang;SCENE(load_strings(lang));
            for(int j=1-P_END;j<RELIC_COUNT;j++){
                const char *name=j<0?POTIONS[-j].name:RELICS[j].name;
                const char *desc=j<0?POTIONS[-j].desc:RELICS[j].desc;
                if(fit_text(name,NULL,0,0,0,(tl_box){227,22,10,17,1,1,TL_LEFT},AMBER,false).consumed!=strlen(tr(name)))
                    return 40000+1000*lang+100+j;
                if(fit_text(desc,NULL,0,0,0,(tl_box){227,60,9,14,1,6,TL_LEFT},WHITE,false).consumed!=strlen(tr(desc)))
                    return 70000+1000*lang+100+j;
            }
        }
        uiLang=0;
        // Neow replaces slot zero. The prompt must wait for dialogue and any forced choices.
        for(int sample=0;sample<36;sample++){
            srand(123+sample);seenHints=3;
            if(sample%3==0)run_new(&run);else if(sample%3==1)run_silent(&run);else run_defect(&run);
            int starter=run.relics[0];
            begin_event(true);event_update(KEY_A,p);SCENE(optionCount==4);
            eventSel=3;gain_before(&snap);event_update(KEY_A,p);
            check_item_gains(&snap,ST_EVENT);
            SCENE(run.relicN==1&&run.relics[0]!=starter&&pendingHintN==1);
            SCENE(pendingHints[0].id==run.relics[0]&&!item_hint_ready());
            for(int j=0;j<3&&deckOpen;j++)browser_update(KEY_A,p);
            if(st==ST_REWARD)reward_update(KEY_B,p);
            SCENE(st==ST_EVENT&&neowPhase==NEOW_GRANTED&&!deckOpen&&!item_hint_ready());
            event_update(KEY_A,p);start_tutorial();SCENE(tutorial==ITEM_TUTORIAL&&st==ST_MAP);
            hint_update(KEY_A,p);SCENE(!tutorial&&!pendingHintN&&seenHints==11);
        }
        // N'loth may take a belt, a bottle or nothing. A shifted inventory is not a gain.
        for(int j=0;j<3;j++){
            seenHints=3;run_new(&run);enter_city(&run);run.floor=6;
            take_relic(&run,I_PotionBelt);take_relic(&run,I_BottledFlame);
            run.bottled[0]=1;run.extra[1]=P_FirePotion;
            begin_event(false);eventId=NLOTH;eventPending=false;prepare_extra();
            SCENE(faces[0]!=faces[1]);faces[0]=1;faces[1]=2;event_options();
            gain_before(&snap);eventSel=j;event_update(KEY_A,p);
            check_item_gains(&snap,ST_EVENT);
            SCENE(resultPage&&run.relicN==3&&!item_hint_ready());
            SCENE((j==0)==(!run.extra[1]&&slots(&run)==3));
            SCENE((j==1)==!run.bottled[0]);
            SCENE(has_relic(&run,I_NlothsGift)==(j!=2)&&pendingHintN==(j!=2));
            if(j!=2){
                SCENE(pendingHints[0].id==I_NlothsGift);
                event_update(KEY_A,p);start_tutorial();SCENE(tutorial==ITEM_TUTORIAL);
                hint_update(KEY_A,p);
            }
        }
        cardMotion=true;
    }
#include "ascension_checks.inc"
    uiLang=0;st=ST_TITLE;resume=false;selectedSilent=0;
    change_menu(MODES);menu_update(KEY_DRIGHT,p);menu_update(KEY_A,p);
    menuClock+=80;title_draw();screen();menu_draw();screen();
    DailyScore*preview=day_score(selectedDay,true);
    preview->attempts=2;preview->ranked=746;preview->practice=1140;
    menu_update(KEY_R,p);title_draw();screen();menu_draw();screen();
    change_menu(MODES);menu_update(KEY_DLEFT,p);menu_update(KEY_A,p);
    ruleIndex=MOD_DIVERSE;customRules=RULE_BIT(MOD_DRAW)|RULE_BIT(MOD_DIVERSE)|RULE_BIT(DAILY_BINARY);
    title_draw();screen();menu_draw();screen();
    memset(&journal,0,sizeof journal);
    run_new(&run);run.floor=8;run.playMs=406000;run.foesKilled=9;run.eliteWins=1;
    log_result(&run,false);run_silent(&run);run.floor=12;run.foesKilled=10;
    log_result(&run,false);run_new(&run);run.floor=15;run.playMs=1336000;
    run.foesKilled=18;run.bossWins=1;run.eliteWins=3;log_result(&run,false);
    run_watcher(&run);run.floor=14;run.foesKilled=14;run.playMs=780000;
    run.variant=2;run.modifiers=customRules;log_result(&run,false);
    historyIndex=0;change_menu(HISTORY);
    title_draw();screen();menu_draw();screen();
    menu_update(KEY_X,p);title_draw();screen();menu_draw();screen();
    menu_update(KEY_R,p);title_draw();screen();menu_draw();screen();
    menu_update(KEY_R,p);badgeIndex=4;title_draw();screen();menu_draw();screen();
    change_menu(NO_MENU);resume=false;
    openingFrame=54;title_draw();screen();menu_draw();screen();
    openingFrame=163;title_draw();screen();menu_draw();screen();
    openingFrame=INTRO_TEAM+49;title_draw();screen();menu_draw();screen();
    openingFrame=INTRO_DONE;change_menu(ABOUT_GAME);roll.pos=118;
    title_draw();screen();menu_draw();screen();
    heldKeys=0;
    menu_update(KEY_A,p);SCENE(roll.paused);
    menu_update(KEY_TOUCH,(touchPosition){160,168});SCENE(roll.pos==roll.end*.5f);
    heldKeys=KEY_TOUCH;menu_update(0,(touchPosition){294,168});heldKeys=0;
    SCENE(roll.pos==roll.end);
    menu_update(KEY_A,p);SCENE(!roll.paused&&roll.pos==0);
    menu_update(KEY_R,p);SCENE(roll.pos==5);
    menu_update(KEY_L,p);SCENE(!roll.pos);
    menu_update(KEY_B,p);SCENE(overlay==PREFERENCES&&menuSel==2);
    menu_update(KEY_A,p);SCENE(overlay==ABOUT_GAME&&roll.pos==0);
    for(int language=0;language<LANG_COUNT;language++){
        uiLang=language;SCENE(load_strings(uiLang));credits_begin();
        SCENE(roll.count>200&&roll.count<320&&roll.end>0&&!creditLines[uiLang][roll.count]);
        SCENE(*creditLines[uiLang][roll.count-2]=='H');
        SCENE(strstr(creditLines[uiLang][roll.count-1],"PamfiT")!=NULL);
        for(int row=0;row<roll.count;row++)SCENE(measure(creditLines[uiLang][row]+1,10,false)<=378);
        SCENE(!strcmp(tr("A  Пауза")+3,tr("Пауза")));
    }
    uiLang=0;load_strings(0);change_menu(NO_MENU);openingFrame=0;
    for(int frame=0;frame<INTRO_DONE;frame++)menu_update(0,p);
    SCENE(openingFrame==INTRO_DONE&&!overlay);
    openingFrame=23;menu_update(KEY_TOUCH,p);SCENE(openingFrame==INTRO_DONE&&!overlay);
    uiLang=23;title_draw();screen();menu_draw();screen();
    change_menu(ABOUT_GAME);roll.pos=114;title_draw();screen();menu_draw();screen();
    uiLang=0;change_menu(NO_MENU);run.act=3;
    st=ST_OVER;won=true;defeatIntro=false;newBadges=unlockedPack=unlockedLevel=unlockedHero=0;
    BOTH(result_draw);
    result_input(KEY_X,p);SCENE(overlay==ABOUT_GAME);
    menu_update(KEY_B,p);SCENE(!overlay&&st==ST_OVER&&won);
    result_input(KEY_TOUCH,(touchPosition){236,156});SCENE(overlay==ABOUT_GAME);
    menu_update(KEY_START,p);SCENE(!overlay&&st==ST_OVER&&won);
    st=ST_TITLE;deckOpen=resume=false;heldKeys=0;uiLang=0;load_strings(0);
    openingFrame=INTRO_DONE;variant=0;useSeed=customEditor=false;menuClock+=60;
    memset(&journal,0,sizeof journal);change_menu(OPTIONS);
    bool wasSoft=softFx,wasSwap=swapXY;
    int wasTempo=tempo;
    menu_update(KEY_TOUCH,(touchPosition){70,94});SCENE(menuSel==2&&softFx==wasSoft);
    menu_update(KEY_TOUCH,(touchPosition){270,94});SCENE(softFx!=wasSoft);
    softFx=wasSoft;title_draw();screen();menu_draw();screen();
    menu_update(KEY_TOUCH,(touchPosition){192,47});SCENE(menuSel==0&&tempo==wasTempo);
    menu_update(KEY_TOUCH,(touchPosition){289,47});SCENE(tempo==(wasTempo+1)%3);
    menu_update(KEY_TOUCH,(touchPosition){165,47});SCENE(tempo==wasTempo);
    menu_update(KEY_TOUCH,(touchPosition){56,166});SCENE(menuSel==5&&uiLang==0);
    menu_update(KEY_R,p);SCENE(overlay==CONTROLS);
    menu_update(KEY_TOUCH,(touchPosition){45,55});SCENE(menuSel==0&&swapXY==wasSwap);
    menu_update(KEY_TOUCH,(touchPosition){270,55});SCENE(swapXY!=wasSwap);
    swapXY=wasSwap;title_draw();screen();menu_draw();screen();
    selectedSilent=3;change_menu(HERO_PICK);int ids31[4];
    SCENE(roster(ids31)==1&&!selectedSilent);
    menu_update(KEY_DRIGHT,p);menu_update(KEY_TOUCH,(touchPosition){265,60});
    menu_update(KEY_X,p);SCENE(!selectedSilent&&!chosenLevel);
    menuClock+=60;title_draw();screen();menu_draw();screen();
    variant=2;useSeed=true;selectedSilent=2;change_menu(HERO_PICK);
    menu_update(KEY_L,p);SCENE(!selectedSilent);
    variant=0;useSeed=false;journal.plays[0]=journal.plays[1]=1;journal.level[0]=20;
    SCENE(roster(ids31)==4);
    menu_update(KEY_DUP,p);SCENE(!chosenLevel&&levelPreview==2);
    menu_update(KEY_TOUCH,(touchPosition){33,119});SCENE(chosenLevel==2);
    menu_update(KEY_X,p);SCENE(!chosenLevel&&levelPreview==2);
    menu_update(KEY_X,p);SCENE(chosenLevel==2);
    menuClock+=60;title_draw();screen();menu_draw();screen();
    menu_update(KEY_R,p);SCENE(!chosenLevel&&selectedSilent==1);
    change_menu(NO_MENU);run_new(&run);open_browser(LIBRARY);library_page(0);
    glossary_draw(browserIds[0]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    deckIndex=2;SCENE(library_hidden(browserIds[deckIndex])&&glossaryOpen);
    browser_update(KEY_Y,p);SCENE(glossaryOpen);
    browser_update(KEY_TOUCH,(touchPosition){287,11});SCENE(libraryHero==1);
    browser_update(KEY_L,p);SCENE(!libraryHero);deckOpen=false;
    change_menu(COLLECTION);archivePotions=false;archiveGroup=1;archiveIndex=5;
    menuClock+=60;BOTH(archive_draw);
    archivePotions=true;archiveGroup=0;archiveIndex=0;BOTH(archive_draw);
    change_menu(ABOUT_GAME);roll.pos=roll.end;title_draw();screen();menu_draw();screen();
    change_menu(NO_MENU);menuClock+=60;SCENE(title_opacity()==1);
    change_menu(SEED_ENTRY);customEditor=true;menuClock+=8;
    float alpha31=title_opacity();SCENE(alpha31>0&&alpha31<1);
    change_menu(NO_MENU);SCENE(title_opacity()==alpha31);
    menuClock+=4;SCENE(title_opacity()>alpha31);
    change_menu(SEED_ENTRY);menuClock+=30;SCENE(title_opacity()==0);
    title_draw();screen();menu_draw();screen();
    customEditor=false;change_menu(NO_MENU);
    open_browser(LIBRARY);library_page(0);deckIndex=C_SHOCKWAVE;discover(journal.seenCards,C_SHOCKWAVE);
    glossary_draw(C_SHOCKWAVE);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    deckIndex=C_WILD_STRIKE;discover(journal.seenCards,C_WILD_STRIKE);
    glossary_draw(C_WILD_STRIKE);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    deckOpen=false;customEditor=true;change_menu(RULES);
    ruleIndex=MOD_CURSED;customRules=RULE_BIT(MOD_CHIMERA)|RULE_BIT(MOD_CURSED)|RULE_BIT(MOD_VINTAGE);
    title_draw();screen();menu_draw();screen();
    run_new(&run);run.variant=2;run.modifiers=customRules;st=ST_MAP;
    change_menu(PAUSED);pausedRule=MOD_CHIMERA;menu_update(KEY_R,p);
    SCENE(pausedRule==MOD_VINTAGE);
    art(SLATE,0,0,400,240);pause_draw_top();screen();art(SLATE,0,0,320,240);menu_draw();screen();
#undef BOTH
#undef SCENE
}
