// Run the public menu path with the in-memory SD backend.
static int modes28_checks(void){
    touchPosition p={0};
    memset(&journal,0,sizeof journal);
    resume=heldRun=false;st=ST_TITLE;heldKeys=0;
    RuleMask rules=0;unsigned heroes=0;
    for(unsigned day=44000;day<44366;day++){
        unsigned seed=seed_for_day(day);
        rules|=daily_mask(seed);heroes|=1u<<(seed%4);
        CHECK(__builtin_popcountll(daily_mask(seed))==3);
    }
    RuleMask local=RULE_BIT(MOD_RICH)|RULE_BIT(MOD_FAMILY)|RULE_BIT(MOD_DRAW)|RULE_BIT(MOD_BRUTAL)|RULE_BIT(MOD_FRAIL);
    CHECK(rules==(VALID_RULES&~local)&&heroes==15);
    for(int hero=0;hero<4;hero++)for(int i=0;i<DAILY_TRIPLES;i++){
        seedValue=4*i+hero;
        CHECK(daily_rule(seedValue,0)==ruleGroups[0][i%9]);
        CHECK(daily_rule(seedValue,1)!=MOD_RED+hero);
        CHECK(daily_rule(seedValue,2)==ruleGroups[2][i/99]);
        selectedDay=45001;variant=1;useSeed=true;selectedSilent=hero;
        new_run();actTime=0;
        Run copy;
        CHECK(saved&&load_saved_run(&copy)&&!memcmp(&copy,&run,sizeof copy));
        CHECK(run.modifiers==daily_mask(seedValue)&&run.challengeDay==45001);
        copy.draftTurn=0;copy.modifiers=previous_mask(seedValue,2);
        CHECK(validate_run(&copy,sizeof copy));
        copy.modifiers=previous_mask(seedValue,3);
        CHECK(validate_run(&copy,sizeof copy));
        copy.modifiers|=RULE_BIT(RULE_COUNT);
        CHECK(!validate_run(&copy,sizeof copy));
        CHECK(run.gold>=99+250*daily_has(&run,MOD_RICH));
        if(daily_has(&run,MOD_ALLSTAR)){
            for(int j=run.deckN-5;j<run.deckN;j++)CHECK(run.deck[j]>=C_APOTHEOSIS&&run.deck[j]<G_A_THOUSAND_CUTS);
        }
        if(daily_has(&run,MOD_INSANITY))CHECK(run.deckN==50);
        if(daily_has(&run,MOD_CHIMERA))CHECK(run.deckN==10&&run.deck[0]==C_BASH&&run.deck[2]==D_ZAP);
        if(daily_has(&run,MOD_SPECIALIZED))for(int j=1;j<5;j++)CHECK(run.deck[run.deckN-1]==run.deck[run.deckN-1-j]);
        if(daily_has(&run,MOD_CURSED))CHECK(has_relic(&run,I_CursedKey)&&has_relic(&run,I_DarkstonePeriapt)&&has_relic(&run,I_DuVuDoll));
        if(daily_has(&run,MOD_SINGLE_PATH))for(int f=1;f<16;f++)CHECK(count_at(f)==1&&linked(f,0,0));
        if(st==ST_DRAFT){
            CHECK(run.draftTurn==1);
            // Play both opening pickers with every card pool and hero.
            if(i>=99)continue;
            int count=sealed_pick()?30:3;
            for(int x=0;x<count;x++)for(int y=0;y<x;y++)CHECK(draftOffer[x]!=draftOffer[y]);
            int n=sealed_pick()?10:15;
            for(int k=0;k<n;k++){
                if(sealed_pick())deckIndex=k;
                draft_input(KEY_A,p);
                if(k==3){
                    int before[30];memcpy(before,draftOffer,count*sizeof(int));
                    CHECK(load_saved_run(&run));continue_run();CHECK(run.draftTurn==5);
                    CHECK(!memcmp(before,draftOffer,count*sizeof(int)));
                    draft_input(KEY_B,p);CHECK(run.draftTurn==4);
                    if(sealed_pick())deckIndex=k;
                    draft_input(KEY_A,p);CHECK(run.draftTurn==5);
                    CHECK(!memcmp(before,draftOffer,count*sizeof(int)));
                }
            }
            if(n==10)draft_input(KEY_X,p);
            CHECK(st==ST_MAP&&!run.draftTurn);
            CHECK(run.deckN==n*(n==15&&daily_has(&run,MOD_HOARDER)?3:1));
        }
        if(i<99&&daily_has(&run,MOD_HUNTER)){
            int cards[5],n=reward_cards(&run,ROOM_ELITE,cards);
            CHECK(n>0);
            for(int k=0;k<n;k++)CHECK(card_def(cards[k])->rarity==R_RARE);
        }
        if(i<99&&daily_has(&run,MOD_HOARDER)){
            Shop store;shop_open(&run,&store);
            CHECK(store.stock[13].type==GOODS_PURGE&&store.stock[13].sold&&!purchase(&run,&store,13,0));
        }
        int hp=run.maxhp;
        take_node(N_FIGHT);
        CHECK(run.maxhp==hp-daily_has(&run,DAILY_TERMINAL));
        CHECK(bt.plate>=5*daily_has(&run,DAILY_TERMINAL));
        CHECK(bt.p.frail>=2*daily_has(&run,MOD_FRAIL));
        CHECK(bt.e[0].f.str>=3*daily_has(&run,DAILY_LETHALITY)+2*daily_has(&run,MOD_BRUTAL));
        CHECK(bt.drawPerTurn>=5+daily_has(&run,MOD_DRAW));
        if(daily_has(&run,MOD_DIVERSE)||daily_has(&run,MOD_CHIMERA)||daily_has(&run,MOD_BLUE))CHECK(bt.slots>=1);
        if(daily_has(&run,MOD_CHAOS))CHECK(has_relic(&run,I_FrozenEye)&&pile_total(&bt)>=run.deckN+10);
    }
    char date[16];day_date(date,45001);
    CHECK(!strcmp(date,"18.03.2023"));
    change_menu(MODES);menu_update(KEY_DRIGHT,p);menu_update(KEY_A,p);
    selectedDay--;seedValue=0;menu_update(KEY_A,p);
    CHECK(overlay==HERO_PICK&&selectedDay==day_number()&&seedValue==daily_seed());
    for(int lang=0;lang<LANG_COUNT;lang++){
        uiLang=lang;CHECK(load_strings(lang));
        for(int j=0;j<RULE_COUNT;j++){
            const char *title=ruleNames[j];
            tl_result nameSize=fit_text(title,NULL,0,0,0,(tl_box){94,32,9,14,1,3,TL_CENTER},WHITE,false);
            if(nameSize.consumed!=strlen(tr(title)))return 35000+lang*100+j;
            const char*s=ruleTips[j];
            tl_result result=fit_text(s,NULL,0,90,36,(tl_box){301,53,9,14,1,5,TL_LEFT},WHITE,false);
            if(result.consumed!=strlen(tr(s)))return 32000+lang*100+j;
        }
        for(int j=0;j<BADGE_COUNT;j++){
            const char*s=badgeTips[j];
            tl_result result=fit_text(s,NULL,0,36,142,(tl_box){328,58,12,16,2,3,TL_CENTER},WHITE,false);
            if(result.consumed!=strlen(tr(s)))return 32000+lang*100+j;
        }
    }
    uiLang=0;CHECK(load_strings(0));
    Run original;
    for(int j=0;j<2;j++){
        st=ST_TITLE;change_menu(MODES);menu_update(KEY_DRIGHT,p);menu_update(KEY_A,p);
        CHECK(overlay==HERO_PICK&&selectedSilent==daily_seed()%4);
        menu_update(KEY_R,p);CHECK(dayFocus==1);
        menu_update(KEY_TOUCH,(touchPosition){281,78});CHECK(dayFocus==2&&selectedSilent==daily_seed()%4);
        menu_update(KEY_A,p);actTime=0;
        if(!j)original=run;else CHECK(!memcmp(&original,&run,sizeof run));
        run.foesKilled=10+20*j;log_result(&run,false);
        CHECK(!journal.badges&&!journal.stats[run.silent].completed);
    }
    DailyScore*d=day_score(day_number(),false);
    CHECK(d&&d->attempts==2&&d->ranked==journal.details[1].score&&d->practice==journal.details[0].score&&d->practice>d->ranked);
    st=ST_TITLE;change_menu(MODES);menu_update(KEY_DLEFT,p);menu_update(KEY_A,p);
    CHECK(overlay==RULES&&customEditor);
    menu_update(KEY_A,p);menu_update(KEY_Y,p);CHECK(!customRules);
    menu_update(KEY_TOUCH,(touchPosition){70,31});CHECK(!customRules);
    menu_update(KEY_L,p);CHECK(ruleIndex==12);
    menu_update(KEY_TOUCH,(touchPosition){15,60});CHECK(customRules==RULE_BIT(MOD_CHIMERA));
    menu_update(KEY_TOUCH,(touchPosition){175,60});CHECK(customRules==RULE_BIT(MOD_INSANITY));
    menu_update(KEY_Y,p);menu_update(KEY_L,p);CHECK(ruleIndex>=24);
    ruleIndex=DAILY_FLIGHT;menu_update(KEY_A,p);
    ruleIndex=MOD_SINGLE_PATH;menu_update(KEY_A,p);
    CHECK(customRules==RULE_BIT(MOD_SINGLE_PATH));
    ruleIndex=MOD_FAMILY;menu_update(KEY_A,p);
    ruleIndex=MOD_SPECIALIZED;menu_update(KEY_A,p);
    CHECK(customRules==(RULE_BIT(MOD_SINGLE_PATH)|RULE_BIT(MOD_SPECIALIZED)));
    menu_update(KEY_Y,p);menu_update(KEY_L,p);menu_update(KEY_L,p);
    for(int j=0;j<12;j++)menu_update(KEY_TOUCH,(touchPosition){15+157*(j&1),31+28*(j/2)});
    const unsigned firstPage=RULE_BIT(RULE_PAGE)-1u;
    CHECK(customRules==firstPage);
    menu_update(KEY_X,p);CHECK(overlay==SEED_ENTRY);menu_update(KEY_DUP,p);
    unsigned chosen=seedValue;
    menu_update(KEY_A,p);CHECK(overlay==RULES&&customRules==firstPage);
    menu_update(KEY_R,p);menu_update(KEY_DDOWN,p);CHECK(!chosenLevel&&levelPreview==20);
    menu_update(KEY_X,p);CHECK(chosenLevel==20);
    menu_update(KEY_A,p);actTime=0;
    CHECK(saved&&run.variant==2&&run.seed==chosen&&run.modifiers==firstPage);
    CHECK(run.difficulty==20&&run.deck[0]==K_ASCENDERS_BANE);
    CHECK(run.deck[run.deckN-1]==run.deck[run.deckN-4]);
    int lane=mapSel;
    stamp=1;map_update(0,p);CHECK(st==ST_BATTLE);
    original=run;int enemy=bt.e[0].kind,hp=bt.e[0].f.hp;
    CHECK(load_saved_run(&run)&&run.resumeLane==lane+1&&!run.floor);
    st=ST_TITLE;heldRun=false;continue_run();
    CHECK(st==ST_BATTLE&&bt.e[0].kind==enemy&&bt.e[0].f.hp==hp&&!memcmp(&original,&run,sizeof run));
    log_result(&run,true);CHECK(!journal.badges&&!journal.points[run.silent]);
    st=ST_TITLE;historyIndex=0;change_menu(HISTORY);
    menu_update(KEY_X,p);CHECK(detailPage==1);
    menu_update(KEY_A,p);CHECK(overlay==SEED_ENTRY&&seedValue==chosen&&customRules==firstPage);
    menu_update(KEY_A,p);CHECK(chosenLevel==20&&overlay==HERO_PICK);
    menu_update(KEY_A,p);CHECK(run.variant==2&&run.modifiers==firstPage);
    for(int i=0;i<4;i++){
        run_new(&run);run.silent=i;run.act=4;run.difficulty=20;run.foesKilled=8;
        run.bossWins=4;run.perfects=1;run.eliteWins=3;run.goldEarned=1020;
        run.combo=run.overkill=1;run.relicN=20;log_result(&run,true);
        CHECK(journal.stats[i].streak==1&&journal.stats[i].hearts==1);
    }
    CHECK(journal.badges==(1u<<BADGE_COUNT)-1);
    log_result(&run,false);CHECK(journal.stats[3].longest==1&&!journal.stats[3].streak&&!newBadges);
    for(int i=0;i<23;i++){run.seed=i;run.playMs=i*1000;log_result(&run,false);}
    CHECK(recent_count()==20&&journal.details[19].seconds==3&&journal.details[0].seconds==22);
    st=ST_TITLE;change_menu(HISTORY);menu_update(KEY_R,p);CHECK(historyTab==1);
    menu_update(KEY_TOUCH,(touchPosition){283,17});CHECK(historyTab==2);
    menu_update(KEY_TOUCH,(touchPosition){289,180});CHECK(badgeIndex==11);
    // Exercise the live reward, camp, map, combat and chained boss paths.
    change_menu(NO_MENU);run_new(&run);run.variant=2;
    run.modifiers=RULE_BIT(MOD_MIDAS)|RULE_BIT(MOD_VINTAGE)|RULE_BIT(MOD_NIGHT);
    bt.escaped=false;srand(31);
    for(int elite=0;elite<2;elite++){
        begin_loot(elite?ROOM_ELITE:ROOM_NORMAL);
        int relics=0,picks=0;
        for(int j=0;j<lootN;j++){
            relics+=loot[j].type==GOODS_RELIC;picks+=loot[j].type==GOODS_PICK;
        }
        CHECK(relics==1&&picks==elite);
        CHECK(rewardGold%3==0&&rewardGold>=30+45*elite&&rewardGold<=60+45*elite);
    }
    campReward=campSpent=deckOpen=false;campSel=1;st=ST_CAMP;run.hp=17;
    camp_update(KEY_A,p);CHECK(!campSpent&&!deckOpen);
    campSel=0;camp_update(KEY_A,p);CHECK(campSpent&&run.maxhp==75&&run.hp==75);
    campSpent=false;run.hp=1;run.maxhp=4;camp_update(KEY_A,p);
    CHECK(campSpent&&run.maxhp==1&&run.hp==1);
    run_new(&run);run.variant=2;run.modifiers=RULE_BIT(MOD_DILATION);
    run.floor=1;battle_start(&bt,&run,ROOM_NORMAL);bt.eN=1;init_enemy(&bt,bt.e,GREEN_LOUSE,50);
    bt.hand[0]=C_DEFEND;
    CHECK(play_card(&bt,0,0)&&bt.e[0].slow==1);
    CHECK(limit_enemy_damage(&bt,bt.e,10,true)==11&&limit_enemy_damage(&bt,bt.e,10,false)==10);
    end_turn(&bt);CHECK(!bt.e[0].slow);
    run.modifiers=RULE_BIT(MOD_COLORLESS);
    int seenNeutral=0;
    for(int j=0;j<48;j++){
        int out[4];int n=reward_cards(&run,ROOM_BOSS,out);
        for(int k=0;k<n;k++)seenNeutral+=BASE(out[k])>=C_APOTHEOSIS&&BASE(out[k])<G_A_THOUSAND_CUTS;
        n=roll_cards(&run,ROOM_BOSS,out,false);
        for(int k=0;k<n;k++)CHECK(BASE(out[k])<C_WOUND);
    }
    CHECK(seenNeutral>0);
    run.modifiers=RULE_BIT(MOD_SINGLE_PATH);CHECK(count_at(1)==1);
    run.modifiers=RULE_BIT(MOD_DEADLY);CHECK(count_at(1)>1);
    run.floor=4;plan_act(&run);
    CHECK(run.unknown[2]==2&&unknown_roll(99)==N_EVENT&&run.unknown[2]==6);
    CHECK(run.unknownElite==10&&unknown_roll(0)==N_FIGHT);
    run.floor=5;CHECK(unknown_roll(39)==N_ELITE&&run.unknownElite==10);
    CHECK(unknown_roll(20)==N_FIGHT&&run.unknownElite==20);
    take_relic(&run,I_JuzuBracelet);
    CHECK(unknown_roll(40)==N_EVENT&&unknown_roll(0)==N_ELITE);
    take_relic(&run,I_TinyChest);run.count[I_TinyChest]=3;
    CHECK(unknown_roll(0)==N_TREASURE&&!run.count[I_TinyChest]&&run.unknown[2]==2);
    enter_act(&run,2);CHECK(!run.unknownElite&&unknown_roll(99)==N_EVENT&&unknown_roll(0)==N_ELITE);
    st=ST_TITLE;selectedSilent=0;variant=2;useSeed=true;chosenLevel=20;seedValue=12345;
    customRules=RULE_BIT(MOD_CURSED)|RULE_BIT(MOD_CHIMERA);
    new_run();actTime=0;enter_act(&run,2);enter_act(&run,3);run.floor=16;
    start_battle(ROOM_BOSS);hp=run.maxhp;
    for(int j=0;j<2;j++){
        CHECK(bt.slots==1);
        bt.eN=1;init_enemy(&bt,bt.e,GREEN_LOUSE,50);bt.e[0].alive=false;
        settle_battle();
        CHECK(run.secondBoss&&run.maxhp==hp+6*(j+1)&&run.deckN==12+j&&is_curse(run.deck[11+j]));
        if(!j)CHECK(load_saved_run(&original)&&original.deckN==12&&original.secondBoss==run.secondBoss);
    }
    CHECK(st==ST_SPIRE&&!spire.passage&&floor_number(&run)==52);
    for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
    CHECK(won&&st==ST_OVER);
    // Longest opening deck, long history entry, and both ends of the pause selector.
    st=ST_TITLE;variant=2;useSeed=true;chosenLevel=20;selectedSilent=1;
    RuleMask many=VALID_RULES&~(RULE_BIT(MOD_DRAFT)|RULE_BIT(MOD_SEALED)|RULE_BIT(MOD_RED)|RULE_BIT(MOD_GREEN)|RULE_BIT(MOD_BLUE)|RULE_BIT(MOD_PURPLE)|RULE_BIT(DAILY_FLIGHT)|RULE_BIT(DAILY_SHINY)|RULE_BIT(MOD_CHIMERA)|RULE_BIT(MOD_FAMILY));
    customRules=many;new_run();actTime=0;
    CHECK(run.deckN==61&&run.deck[0]==K_ASCENDERS_BANE&&run.modifiers==many&&saved);
    change_menu(PAUSED);menu_update(KEY_L,p);CHECK(pausedRule==MOD_HUNTER);
    menu_update(KEY_TOUCH,(touchPosition){278,21});CHECK(pausedRule==DAILY_HEIRLOOM);
    change_menu(NO_MENU);log_result(&run,false);
    st=ST_TITLE;change_menu(HISTORY);historyIndex=0;historyTab=0;
    CHECK(history_rules(0)==many&&detail_pages()==11);
    menu_update(KEY_A,p);CHECK(customRules==many);
    return 0;
}
