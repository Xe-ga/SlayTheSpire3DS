// Appended after the 0.9 fixtures. Each pair represents both physical displays.
    for(int i=0;i<3;i++){
        run_new(&run);run.floor=16;run.boss=(int[]){4,SLIME_BOSS,HEXA}[i];
        start_battle(ROOM_BOSS);intro=0;
        if(i==2){bt.e[0].move=1;bt.e[0].divider=7;}
        battle_draw_top();screen();screen();
    }
    CHECK(bt.e[0].kind==HEXA);
    bt.p.block=2;
    finish_turn();
    for(int t=0;t<320&&enemyPhase;t++){
        tick++;if(impact)impact--;
        battle_update(0,p);
        if(t==74||t==85||t==112){battle_draw_top();screen();screen();}
    }
    CHECK(!enemyPhase&&bt.p.hp==40);
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;bt.eN=1;
    init_enemy(&bt,bt.e,6,49);bt.e[0].move=0;
    bt.hand[sel]=C_BASH;bt.energy=2;
    for(int i=0;i<40;i++){volatile Cmd*mark=out;battle_draw_bot();out=mark;}
    CHECK(!energyAngle[0]&&!energyAngle[1]&&!energyAngle[2]);
    battle_update(KEY_A,p);CHECK(cardReady);battle_update(KEY_B,p);CHECK(!cardReady&&bt.energy==2);
    CHECK(energyAngle[0]==80&&energyAngle[1]==40&&energyAngle[2]==720);
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(nextNotice&&energyPulse&&bt.energy==0);
    CHECK(energyAngle[0]==160&&energyAngle[1]==80&&energyAngle[2]==1440);
    for(int i=0;i<19;i++){tick++;battle_update(0,p);}
    CHECK(energyAngle[0]==160+19*8&&energyAngle[1]==80+19*5&&energyAngle[2]==1440+19*72);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    bt.e[0].f.vuln=1;bt.p.block=7;
    finish_turn();
    for(int i=0;i<87;i++){tick++;if(impact)impact--;battle_update(0,p);}
    CHECK(bt.p.hp==75&&nextWound==1&&wounds[0].value==5);
    CHECK(bt.e[0].f.vuln==0);
    battle_draw_top();screen();screen();
    for(int i=0;i<120;i++)battle_update(0,p);
    CHECK(!wounds[0].value);
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;bt.eN=1;init_enemy(&bt,bt.e,5,42);
    Journal beforeRoster=journal;
    journal.plays[0]=journal.plays[1]=1;journal.level[0]=1;
    selectedSilent=false;change_menu(HERO_PICK);menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_TOUCH,(touchPosition){126,90});CHECK(selectedSilent==1);
    menu_update(KEY_TOUCH,(touchPosition){200,90});CHECK(selectedSilent==2);
    journal=beforeRoster;
    change_menu(NO_MENU);
    for(int j=0;j<6;j++)CHECK(shop_at((touchPosition){137+36*(j%3),114+46*(j/3)})==7+j);
    for(int i=0;i<MONSTER_COUNT;i++){
        int w,h;Enemy e={.kind=i};enemy_size(&e,&w,&h);
        CHECK(w>0&&h>0&&h<=(i==HEART_BOSS?166:146));
    }

    run_new(&run);run.deck[2]=upgraded(C_SHOCKWAVE);open_browser(MASTER);deckIndex=2;
    CHECK(glossaryOpen);browser_update(KEY_TOUCH,(touchPosition){160,216});CHECK(!glossaryOpen);browser_update(KEY_Y,p);
    Gloss tips[32];CHECK(card_terms(browserIds[2],tips)==3);
    for(int j=0;j<CARD_TOTAL;j++)for(int level=0;level<2;level++){
        int n=card_terms(level?upgraded(j):j,tips);CHECK(n>=1&&n<=4);
    }
    glossary_draw(browserIds[2]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    browser_update(KEY_B,p);browser_update(KEY_B,p);CHECK(!deckOpen);
    start_battle(ROOM_NORMAL);intro=0;bt.eN=2;
    init_enemy(&bt,bt.e,6,49);init_enemy(&bt,bt.e+1,5,42);
    bt.hand[sel=2]=C_TWIN_STRIKE;target=0;bt.e[1].poison=11;
    CHECK(poison_forecast(&bt.e[1])==11);
    for(int i=0;i<40;i++){volatile Cmd*mark=out;battle_draw_bot();out=mark;}
    battle_update(KEY_A,p);battle_update(KEY_R,p);CHECK(cardReady&&target==1);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_TOUCH,(touchPosition){233,216});CHECK(bt.waves==2);
    for(int j=0;j<20;j++){
        tick++;battle_update(KEY_X,p);
        volatile Cmd*mark=out;battle_draw_bot();out=mark;
    }
    CHECK(bt.e[1].f.hp==37&&bt.waves==1&&!endWarning);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    for(int j=0;j<80;j++){tick++;battle_update(0,p);}
    CHECK(bt.e[1].f.hp==32&&!bt.waves);
    battle_update(KEY_TOUCH,(touchPosition){288,220});CHECK(endWarning);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_TOUCH,(touchPosition){65,161});CHECK(!endWarning&&!enemyPhase);
    bt.energy=0;battle_update(KEY_X,p);CHECK(!endWarning&&enemyPhase);

    // Damage, triggers and discard must agree both during and after paced replays.
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;bt.eN=2;
    init_enemy(&bt,bt.e,6,49);init_enemy(&bt,bt.e+1,5,42);
    bt.hand[0]=C_TWIN_STRIKE;bt.twice=1;bt.envenom=1;
    int pileBefore=bt.discN;
    CHECK(play_card(&bt,0,0)&&!play_card(&bt,0,1));
    for(int j=0;j<4;j++){
        int prev=bt.e[0].f.hp;
        for(int spin=0;spin<3&&pending_strikes(&bt)&&bt.e[0].f.hp==prev;spin++)advance_strike(&bt);
        CHECK(bt.e[0].f.hp==prev-5&&bt.e[0].poison==j+1);
    }
    CHECK(!pending_strikes(&bt)&&bt.discN==pileBefore+1&&bt.cardsThisTurn==2);
    bt.hand[0]=G_BANE;bt.e[0].f.hp=1;
    CHECK(play_card(&bt,0,0)&&bt.waves==2);
    advance_strike(&bt);
    CHECK(!pending_strikes(&bt)&&!bt.e[0].alive&&bt.e[1].f.hp==42);
    bt.hand[0]=C_WHIRLWIND;bt.energy=3;
    CHECK(play_card(&bt,0,1)&&bt.waves==3);
    for(int j=1;j<=3;j++){advance_strike(&bt);CHECK(bt.e[1].f.hp==42-j*5);}
    CHECK(!pending_strikes(&bt)&&bt.energy==0);

    journal.plays[1]=1;resume=false;change_menu(HERO_PICK);selectedSilent=1;menu_update(KEY_R,p);
    CHECK(selectedSilent==2);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(st==ST_EVENT&&run.silent==2&&run.hp==75);
    event_update(KEY_A,p);CHECK(gifts[1]==NW_HP);eventSel=1;event_update(KEY_A,p);event_update(KEY_A,p);CHECK(st==ST_MAP);
    run.floor=16;run.boss=SLIME_BOSS;start_battle(ROOM_BOSS);intro=0;
    bt.hand[0]=D_STRIKE;bt.hand[1]=D_DUALCAST;bt.hand[2]=upgraded(D_ZAP);bt.hand[3]=D_DEFEND;bt.hand[4]=D_BALL_LIGHTNING;
    sel=2;channel(&bt,O_FROST);channel(&bt,O_DARK);
    for(int i=0;i<55;i++){volatile Cmd*mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(bt.orbN==3&&bt.e[0].f.hp==132);
    for(int i=0;i<66;i++){tick++;if(impact)impact--;battle_update(0,p);}
    add_slots(&bt,7);bt.focus=2;
    for(int j=0;j<5;j++)channel(&bt,1+j%4);
    bt.hand[1]=D_RAINBOW;sel=1;
    for(int i=0;i<43;i++){volatile Cmd*mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    open_browser(LIBRARY);CHECK(browserN==75);deckIndex=D_RAINBOW-D_AGGREGATE;
    CHECK(glossaryOpen);glossary_draw(browserIds[deckIndex]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    deckOpen=false;
    run_defect(&run);run.floor=3;begin_event(false);eventId=IDOL;eventSel=0;eventPending=false;prepare_extra();event_options();event_update(KEY_A,p);
    CHECK(st==ST_EVENT&&idolTrap&&optionCount==3);
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    eventSel=2;event_update(KEY_A,p);CHECK(has_relic(&run,I_GoldenIdol)&&cursed()&&storyField==2);
    begin_event(false);eventId=ALTAR;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==3);
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    eventSel=2;event_update(KEY_A,p);CHECK(has_relic(&run,I_BloodyIdol)&&!has_relic(&run,I_GoldenIdol));
    run.hp=60;gain_gold(&run,10);CHECK(run.hp==65);
    begin_event(false);eventId=FOUNTAIN;eventSel=0;eventPending=false;prepare_extra();event_options();event_update(KEY_A,p);CHECK(!cursed());
    begin_event(false);eventId=NEST;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);eventSel=1;event_update(KEY_A,p);
    CHECK(run.deck[run.deckN-1]==S_RITUAL_DAGGER&&run.hp==59);
    begin_event(false);eventId=BONFIRE;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    acquire_card(&run,D_ECHO_FORM);event_update(KEY_A,p);CHECK(deckOpen&&browserKind==OFFER_FIRE);
    deckIndex=run.deckN-1;browser_update(KEY_A,p);CHECK(run.hp==85&&run.maxhp==85);
    begin_event(false);eventId=GOLD_SHRINE;eventSel=0;eventPending=false;prepare_extra();event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    eventSel=1;event_update(KEY_A,p);CHECK(cursed());
    for(int j=0;j<120;j++){
        run_defect(&run);run.floor=4;run.act=j%3+1;run.seenEvents=ALL_KEYS|ASCEND_ONE;
        for(int k=0;k<10;k++){
            begin_event(false);CHECK(optionCount>0&&optionCount<=4);
            CHECK((run.seenEvents&(ASCEND_ONE|ALL_KEYS))==(ASCEND_ONE|ALL_KEYS));
        }
    }

    st=ST_TITLE;resume=false;change_menu(NO_MENU);menuSel=0;
    menuClock+=40;title_draw();screen();menu_draw();screen();
    {
        // The fallback has its own crop. Resolve both facings against the
        // shadow command instead of assuming the center of the texture.
        int prevN=bt.eN,prevFacing=bt.facing,kind0=bt.e[0].kind,kind1=bt.e[1].kind;
        st=ST_BATTLE;run.silent=3;bt.eN=2;bt.e[0].kind=SPIRE_SHIELD;bt.e[1].kind=SPIRE_SPEAR;
        for(int f=0;f<2;f++){
            bt.facing=f;volatile Cmd *mark=out;
            actor(6,200,186,75,72,0);
            volatile Cmd *model=out-1;
            CHECK(model->id==10000+WATCH_IDLE&&model->h==100&&mark->id==GLOW);
            float foot=model->x+(f?-1.f:1.f)*model->w*8/104;
            CHECK(fabsf(foot-mark->x-mark->w*.5f)<1);
            out=mark;
        }
        run.silent=0;
        for(int f=0;f<2;f++){
            bt.facing=f;volatile Cmd *mark=out;
            actor(6,200,186,96,73,0);
            volatile Cmd *model=out-1,*shadow=mark+2;
            CHECK(model->id>=10000+POSE24_0_0&&model->id<10000+POSE24_0_0+107);
            float foot=model->x+(f?1.f:-1.f)*model->w*16.5f/126;
            CHECK(shadow->id==GLOW&&fabsf(foot-shadow->x-shadow->w*.5f)<1);
            out=mark;
        }
        for(int hero=1;hero<=2;hero++){
            run.silent=hero;volatile Cmd *mark=out;
            actor(6,200,186,75,72,0);
            volatile Cmd *model=out-1;
            CHECK(model->id==10000+(hero==1?SILENT_IDLE:DEFECT_IDLE));
            CHECK(hero==1?model->h==91:(model->h>=81&&model->h<=87));
            CHECK(model->w>=model->h&&fabsf(model->x-mark->x-mark->w*.5f)<1);
            out=mark;
        }
        bt.eN=prevN;bt.facing=prevFacing;bt.e[0].kind=kind0;bt.e[1].kind=kind1;
        st=ST_TITLE;run.silent=2;
    }
    open_browser(LIBRARY);browser_update(KEY_R,p);CHECK(browserIds[0]==W_ALPHA&&browserN==75&&run.silent==2);
    browser_update(KEY_R,p);CHECK(libraryHero==4&&browserN==51&&browserIds[0]==C_APOTHEOSIS);
    browser_update(KEY_R,p);CHECK(libraryHero==5&&browserN==19&&browserIds[0]==C_WOUND);
    browser_update(KEY_R,p);CHECK(browserIds[0]==0&&run.silent==2);
    browser_update(KEY_L,p);CHECK(libraryHero==5);browser_update(KEY_R,p);
    browser_update(KEY_R,p);CHECK(browserIds[0]==G_A_THOUSAND_CUTS);
    browser_update(KEY_TOUCH,(touchPosition){290,14});CHECK(browserIds[0]==D_AGGREGATE);
    deckOpen=false;
    run_new(&run);run.floor=1;start_battle(ROOM_NORMAL);intro=duration(60);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    intro=0;bt.eN=1;init_enemy(&bt,bt.e,6,45);bt.e[0].poison=12;bt.energy=2;
    battle_update(KEY_X,p);CHECK(endWarning);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_TOUCH,(touchPosition){196,159});
    CHECK(enemyPhase==ROUND_END&&bt.e[0].f.hp==45);
    for(int i=0;i<duration(44)-duration(24);i++)battle_update(0,p);
    CHECK(bt.e[0].f.hp==45);
    for(int i=0;i<duration(9);i++)battle_update(0,p);
    CHECK(bt.e[0].f.hp==33&&bt.e[0].poison==11&&trail[1].left>0);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    bt.p.hp=37;bt.e[0].alive=false;bt.e[0].f.hp=0;after_battle();
    CHECK(bt.relicGlow[I_BurningBlood]&&bt.p.hp==43);

    for(int i=0;i<duration(24);i++)battle_update(KEY_A,p);
    CHECK(outro>0&&st==ST_BATTLE);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    run_new(&run);run.floor=2;start_battle(ROOM_NORMAL);intro=0;
    bt.eN=1;init_enemy(&bt,bt.e,6,6);bt.e[0].poison=9;
    CHECK(poison_forecast(bt.e)==6);
    bt.energy=0;battle_update(KEY_X,p);
    int origTempo=tempo,framesLeft=phaseTime;
    for(int i=0;i<framesLeft;i++){
        if(i==framesLeft/3)tempo=origTempo==0?2:0;
        battle_update(0,p);
    }
    tempo=origTempo;
    CHECK(outro>0&&!bt.e[0].alive&&bt.e[0].tickLoss==6);
    CHECK(motion[0].death>0&&trail[1].left>0);
    st=ST_TITLE;change_menu(HERO_PICK);selectedSilent=2;
    menuClock+=40;title_draw();screen();menu_draw();screen();

    change_menu(NO_MENU);run_silent(&run);run.act=3;run.floor=11;
    run.deck[3]=upgraded(G_AFTER_IMAGE);run.deck[4]=upgraded(G_PREDATOR);
    begin_event(false);eventId=FALLING;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);CHECK(optionCount==3);
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    eventSel=1;int fullDeck=run.deckN;event_update(KEY_A,p);
    CHECK(resultPage&&storyField==3&&run.deckN==fullDeck-1&&pickedCard==upgraded(G_AFTER_IMAGE));
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_TOUCH,(touchPosition){160,67});CHECK(run.deckN==fullDeck-1&&resultPage);
    event_update(KEY_A,p);CHECK(st==ST_MAP&&run.deckN==fullDeck-1);
    st=ST_TITLE;change_menu(OPTIONS);menuSel=5;menu_update(KEY_DRIGHT,p);
    CHECK(uiLang==1&&menu_count()==9);
    title_draw();screen();menu_draw();screen();
    change_menu(NO_MENU);begin_event(false);eventId=FALLING;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);
    CHECK(!strcmp(event_line(-1),"Falling"));
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    uiLang=0;
    run_new(&run);run.floor=6;start_battle(ROOM_ELITE);intro=0;
    bt.eN=3;
    for(int j=0;j<3;j++)init_enemy(&bt,bt.e+j,8,40);
    bt.e[0].move=1;bt.energy=0;battle_update(KEY_X,p);
    for(int j=0;j<duration(44)+duration(20);j++)battle_update(0,p);
    CHECK(enemyPhase==WINDUP&&enemyIndex==0);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    for(int j=0;j<duration(38);j++)battle_update(0,p);
    CHECK(enemyPhase==RECOVER&&arcs[0].card==C_DAZED&&arcs[1].card==C_DAZED&&arcs[1].age>0);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    attach_card_animation();exhaust_card(&bt,C_DAZED);exhaust_card(&bt,C_DAZED);
    for(int j=0;j<duration(23);j++)tick_cards();
    CHECK(arcs[0].to==TO_EXHAUST&&arcs[1].life);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    cardMotion=false;tick_cards();CHECK(!arcs[0].life);cardMotion=true;
    begin_shop();st=ST_MERCHANT;shop=false;tick+=49;
    merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();

    run_new(&run);run.floor=5;begin_event(false);eventId=FALLING;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);
    for(int j=0;j<4;j++){
        uiLang=(int[]){20,23,22,19}[j];event_options();
        CHECK(art_page(-1)&&art_page(1));
        event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    }
    uiLang=0;begin_event(false);eventId=NEST;eventSel=0;eventPending=false;prepare_extra();event_options();CHECK(optionCount==1);event_update(KEY_A,p);
    volatile Cmd *endOfShots=out;event_draw(true);out=endOfShots;
    CHECK(storyPages>1);event_update(KEY_R,p);CHECK(storyPage==1);
    event_update(KEY_TOUCH,(touchPosition){17,16});CHECK(!storyPage);
    eventSel=0;int coinsBefore=run.gold;event_update(KEY_A,p);
    CHECK(resultPage&&run.gold==coinsBefore+99);
    event_update(KEY_A,p);CHECK(st==ST_MAP&&run.gold==coinsBefore+99);

    // A passive must change the battle on its own frame. Holding confirm must
    // neither skip the gap nor advance poison, block expiry or enemy moves.
    {
        run_defect(&run);run.floor=16;run.boss=SLIME_BOSS;start_battle(ROOM_BOSS);
        intro=0;tempo=1;bt.energy=0;add_slots(&bt,1);
        channel(&bt,O_LIGHTNING);channel(&bt,O_FROST);channel(&bt,O_DARK);
        bt.e[0].poison=2;
        int h=bt.e[0].f.hp;
        battle_update(KEY_X,p);
        CHECK(bt.orbPhase==ORB_END&&bt.e[0].f.hp==h&&!bt.poisonPending);
        for(int j=0;j<4;j++){
            int serial=bt.orbSerial;
            for(int f=0;f<30&&serial==bt.orbSerial;f++){tick++;battle_update(KEY_A,p);}
            CHECK(bt.orbSerial==serial+1&&bt.orbSlot==j);
            for(int f=0;f<6;f++){tick++;battle_update(KEY_A,p);}
            CHECK(bt.e[0].f.hp==h-(j?6:3)&&bt.e[0].poison==2);
            CHECK(bt.p.block==(j<2?0:2)&&bt.orbs[3].charge==(j<3?6:12));
            battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
        }
        for(int f=0;f<18;f++)battle_update(0,p);
        CHECK(!orb_busy()&&bt.poisonPending&&bt.e[0].f.hp==h-6);
        for(int f=0;f<30;f++)battle_update(0,p);
        CHECK(bt.e[0].f.hp==h-8&&!bt.poisonPending);
        start_battle(ROOM_BOSS);intro=0;bt.hand[0]=upgraded(D_FISSION);
        channel(&bt,O_LIGHTNING);channel(&bt,O_LIGHTNING);
        bt.eN=2;init_enemy(&bt,bt.e,2,5);init_enemy(&bt,bt.e+1,2,40);bt.electro=1;
        sel=0;try_play();CHECK(bt.waves==3);
        for(int w=0;w<3;w++){
            for(int f=0;f<(w?23:14);f++)battle_update(0,p);
            CHECK(!bt.e[0].alive&&bt.e[1].f.hp==32-8*w&&bt.orbN==2-w);
        }
        CHECK(bt.energy==6&&!bt.waves);
        start_battle(ROOM_BOSS);intro=0;bt.energy=0;bt.eN=2;
        init_enemy(&bt,bt.e,2,2);init_enemy(&bt,bt.e+1,2,2);
        channel(&bt,O_LIGHTNING);battle_update(KEY_X,p);
        battle_update(0,p);
        CHECK(bt.e[0].alive!=bt.e[1].alive&&bt.orbSerial==1);
        int dead=bt.e[0].alive?1:0;
        CHECK(motion[dead].death>0&&trail[1+dead].left>0&&!motion[1-dead].death);
        unsigned firstTarget=bt.orbTargets;
        for(int f=0;f<22;f++)battle_update(0,p);
        CHECK(bt.orbSerial==1);battle_update(0,p);
        CHECK(!bt.e[0].alive&&!bt.e[1].alive&&bt.orbSerial==2&&firstTarget!=bt.orbTargets);
        start_battle(ROOM_BOSS);intro=0;bt.energy=0;bt.e[0].f.hp=2;
        channel(&bt,O_LIGHTNING);battle_update(KEY_X,p);
        for(int f=0;f<28;f++)battle_update(0,p);
        CHECK(outro&&!orb_busy()&&bt.orbSerial==1);
        start_battle(ROOM_BOSS);intro=0;bt.orbN=0;channel(&bt,O_PLASMA);channel(&bt,O_PLASMA);
        enemies_end(&bt);CHECK(bt.orbPhase==ORB_START);
        int energyBefore=bt.energy;
        battle_update(0,p);CHECK(bt.energy==energyBefore+1);
        for(int f=0;f<39;f++)battle_update(0,p);
        CHECK(bt.energy==energyBefore+2&&!orb_busy()&&bt.handN>0);
        change_menu(OPTIONS);
        menu_update(KEY_TOUCH,(touchPosition){163,68});CHECK(volume==0);
        heldKeys=KEY_TOUCH;
        menu_update(KEY_TOUCH,(touchPosition){282,68});CHECK(volume==5);
        menu_update(0,(touchPosition){210,70});CHECK(volume==2);
        heldKeys=0;menu_update(0,p);
        menu_update(KEY_TOUCH,(touchPosition){282,68});CHECK(volume==5);
    }

    st=ST_TITLE;change_menu(NO_MENU);uiLang=1;resume=false;
    CHECK(!strcmp(tr("Язык"),"Language")&&!strcmp(tr("Удар+"),"Strike+"));
    CHECK(!strcmp(tr(RELICS[I_BurningBlood].name),"Burning Blood"));
    CHECK(!strcmp(tr(ENEMIES[8].name),"Sentry")&&!strcmp(tr(POTIONS[P_EnergyPotion].name),"Energy Potion"));
    char cardLine[384];localized_card(NULL,C_STRIKE,-1,cardLine,sizeof cardLine);
    CHECK(strstr(cardLine,"6 damage"));
    title_draw();screen();menu_draw();screen();
    run_defect(&run);run.floor=16;run.boss=SLIME_BOSS;start_battle(ROOM_BOSS);intro=0;
    bt.hand[0]=D_STRIKE;bt.hand[1]=upgraded(D_ZAP);bt.hand[2]=D_DUALCAST;bt.hand[3]=D_DEFEND;bt.hand[4]=D_BALL_LIGHTNING;sel=0;
    for(int i=0;i<40;i++){volatile Cmd*mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    uiLang=23;
    CHECK(!strcmp(tr("Язык"),"语言")&&glyph_index(0x8bed)>=EXTRA_FIRST);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    st=ST_TITLE;change_menu(HERO_PICK);uiLang=3;menuClock+=50;selectedSilent=2;
    CHECK(!strcmp(tr("Язык"),"Langue"));
    title_draw();screen();menu_draw();screen();
    uiLang=0;CHECK(!strcmp(tr("Удар"),"Удар"));

    for(int lang=1;lang<LANG_COUNT;lang++){
        uiLang=lang;
        CHECK(load_strings(lang)&&stringCount>1800);
        CHECK(strcmp(tr("Удар"),"Удар")||lang==8||lang==15);
        CHECK(tr("Настройки")&&*tr("Настройки"));
        CHECK(tr("Язык")&&*tr("Язык"));
        localized_card(NULL,upgraded(D_DUALCAST),-1,cardLine,sizeof cardLine);
        CHECK(*cardLine&&!strstr(cardLine,"!M!"));
        menuClock++;change_menu(OPTIONS);menuSel=5;
        volatile Cmd *mark=out;title_draw();menu_draw();out=mark;
    }
    uiLang=0;

    change_menu(NO_MENU);
    run_new(&run);run.silent=1;run.floor=3;start_battle(ROOM_NORMAL);intro=0;
    bt.eN=1;init_enemy(&bt,bt.e,2,50);bt.hand[0]=upgraded(G_BOUNCING_FLASK);
    bt.energy=0;sel=target=0;try_play();CHECK(fail&&bt.handN);
    battle_draw_top();screen();screen();
    bt.energy=3;try_play();CHECK(bt.waves==4&&!bt.e[0].poison);
    for(int h=0;h<4;h++){
        int span=waveTimer;
        for(int t=0;t<span;t++){
            if(h==1&&t==span/2){battle_draw_top();screen();screen();}
            CHECK(bt.e[0].poison==3*h);
            battle_update(0,p);
        }
        CHECK(bt.e[0].poison==3*(h+1));
    }
    CHECK(!pending_strikes(&bt));
    run_new(&run);run.floor=6;start_battle(ROOM_ELITE);intro=0;
    bt.eN=3;for(int j=0;j<3;j++)init_enemy(&bt,bt.e+j,8,40);
    bt.e[0].move=0;bt.energy=0;battle_update(KEY_X,p);
    for(int j=0;j<duration(44)+duration(38)+3;j++)battle_update(0,p);
    CHECK(enemyPhase==RECOVER);
    battle_draw_top();screen();screen();
    begin_shop();st=ST_MERCHANT;shop=false;tick+=690;
    merchant_draw(true);screen();screen();
    begin_event(false);eventId=CRYPT;eventSel=0;eventPending=false;prepare_extra();event_options();uiLang=1;
    CHECK(strstr(event_line(0),"#p"));
    event_draw(true);screen();screen();
    uiLang=0;run.act=2;eventId=BANDITS;event_options();
    event_draw(true);screen();screen();

    event_draw(true);screen();art(SLATE,0,0,320,240);
    event_draw(false);screen();
    event_update(KEY_DUP,p);event_update(KEY_A,p);
    CHECK(!run.gold&&roomStep==1);
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    for(int i=1;i<=4;i++){CHECK(st==ST_EVENT&&roomStep==i);event_update(KEY_A,p);}
    CHECK(st==ST_MAP);
    run.act=3;begin_event(false);eventId=SPHERE_EVENT;eventSel=0;eventPending=false;prepare_extra();event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_A,p);tick+=30;
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    CHECK(st==ST_EVENT&&roomStep==1);

    begin_event(false);eventId=SPHERE_EVENT;eventSel=0;eventPending=false;prepare_extra();event_options();
    touchPosition leaveRoom={.px=150,.py=214};
    event_update(KEY_TOUCH,leaveRoom);CHECK(eventSel==1&&!roomStep);
    event_update(KEY_TOUCH,leaveRoom);CHECK(roomStep==2&&st==ST_EVENT);
    leaveRoom.py=185;event_update(KEY_TOUCH,leaveRoom);CHECK(st==ST_MAP);

    st=ST_TITLE;change_menu(NO_MENU);menu_update(KEY_R,p);CHECK(overlay==COLLECTION);
    for(int kind=0;kind<2;kind++){
        archivePotions=kind;
        int total=0;
        for(archiveGroup=0;archiveGroup<archive_groups();archiveGroup++){
            int entries=archive_count();CHECK(entries>0&&entries<=5*archive_cols(entries));total+=entries;
        }
        CHECK(!slot5_present()&&total==(kind?P_Tonic-1:I_DimensionalCoin));
    }
    archiveGroup=archiveIndex=0;archivePotions=false;
    menu_update(KEY_R,p);CHECK(archiveGroup==1&&archiveIndex==0);
    title_draw();screen();menu_draw();screen();
    menu_update(KEY_X,p);CHECK(archivePotions&&archiveIndex==0);
    title_draw();screen();menu_draw();screen();
    menu_update(KEY_B,p);change_menu(OPTIONS);menu_update(KEY_TOUCH,(touchPosition){163,171});
    CHECK(musicVolume==0&&volume==5);
    menu_update(KEY_DRIGHT,p);CHECK(musicVolume==1);
    title_draw();screen();menu_draw();screen();
    change_menu(NO_MENU);run_new(&run);enter_city(&run);enter_map();act_begin();actTime/=2;
    map_layer(true);act_banner(true);screen();map_layer(false);act_banner(false);screen();
    actTime=0;map_layer(true);screen();map_layer(false);screen();
    scrollY=crest_scroll();map_layer(true);screen();map_layer(false);screen();
    begin_shop();st=ST_MERCHANT;shop=false;tick+=50;
    merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();
    merchant_update(KEY_A,p);reward_draw_top();screen();reward_draw_bot();screen();

    actTime=0;st=ST_TITLE;change_menu(NO_MENU);resume=false;title_draw();screen();menu_draw();screen();
    change_menu(OPTIONS);menu_update(KEY_R,p);CHECK(overlay==CONTROLS);
    swapXY=reverseLR=false;menu_update(KEY_A,p);CHECK(swapXY);
    menu_update(KEY_TOUCH,(touchPosition){155,90});CHECK(menuSel==1&&!reverseLR);
    menu_update(KEY_TOUCH,(touchPosition){267,90});CHECK(reverseLR);
    title_draw();screen();menu_draw();screen();
    menu_update(KEY_R,p);CHECK(overlay==CONTROLS);
    menu_update(KEY_L,p);CHECK(overlay==OPTIONS);
    swapXY=reverseLR=false;change_menu(NO_MENU);
    enter_map();act_begin();actTime=actLength*3/4;
    map_layer(true);act_banner(true);screen();map_layer(false);screen();
    actTime=0;
    for(int j=0;j<choiceN;j++)if(available(j))
        CHECK(node_hit(nx(run.floor+1,j),node_y(run.floor+1,j)-240)==j);
    run_new(&run);run.floor=1;start_battle(ROOM_NORMAL);intro=actTime=0;
    for(int j=0;j<bt.handN;j++){
        float dx=58*(j-(bt.handN-1)*.5f);
        handX[j]=160+dx;handY[j]=132+.00076f*dx*dx-(j==sel?15:0);
        handScale[j]=j==sel?1.045f:.965f;handTilt[j]=j==sel?0:dx*.00125f;
    }
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();

    // Profile and menu round trips on the same ARM implementation used on device.
    journal=(Journal){0};st=ST_TITLE;heldRun=resume=false;parent=NO_MENU;
    selectedSilent=0;change_menu(NO_MENU);menu_update(KEY_A,p);CHECK(overlay==MODES);
    menuClock+=30;title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(overlay==HERO_PICK);
    menu_update(KEY_DRIGHT,p);CHECK(overlay==HERO_PICK&&!hero_open(1)&&selectedSilent==0);
    menu_update(KEY_DLEFT,p);menu_update(KEY_A,p);CHECK(st==ST_EVENT&&run.hints==3);
    CHECK(!pool_card(&run,C_HEAVY_BLADE)&&!pool_relic(&run,I_Shovel));
    run.act=3;run.floor=16;run.foesKilled=10;run.bossWins=3;log_result(&run,true);
    CHECK(hero_open(1)&&journal.level[0]==1&&journal.points[0]==720);
    st=ST_OVER;won=true;result_draw(true);screen();art(SLATE,0,0,320,240);result_draw(false);screen();
    return_title();menu_update(KEY_A,p);menu_update(KEY_A,p);menu_update(KEY_X,p);CHECK(chosenLevel==1);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(pool_card(&run,C_HEAVY_BLADE)&&!pool_card(&run,C_EVOLVE)&&run.difficulty==1);
    st=ST_OVER;return_title();menu_update(KEY_A,p);menu_update(KEY_DRIGHT,p);menu_update(KEY_A,p);menu_update(KEY_A,p);
    CHECK(run.variant==1&&run.seed==daily_seed()&&run.silent==daily_seed()%4);
    log_result(&run,true);CHECK(journal.daily==1&&journal.points[0]==720&&!hero_open(2));
    st=ST_TITLE;change_menu(PREFERENCES);menu_update(KEY_DRIGHT,p);menuClock+=24;
    title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(overlay==CONTROLS);menu_update(KEY_B,p);CHECK(overlay==PREFERENCES);
    menu_update(KEY_B,p);run_new(&run);st=ST_CAMP;actTime=0;
    int basicCamp[6];CHECK(camp_actions(basicCamp)==2&&!burning(fireFloor,fireLane));
    st=ST_CHEST;chestTime=60;chestRelic=I_Anchor;chest_update(KEY_X,p);
    CHECK(!(run.seenEvents&SAPPHIRE)&&chestRelic==I_Anchor&&st==ST_CHEST);
    Journal beforeCamp=journal;journal.level[0]=journal.level[1]=journal.level[2]=1;
    st=ST_CAMP;run.difficulty=0;CHECK(keys_enabled());
    run.floor=8;take_relic(&run,I_PeacePipe);take_relic(&run,I_Girya);take_relic(&run,I_Shovel);
    campSel=2;camp_draw(true);screen();camp_draw(false);screen();
    run.floor=9;st=ST_CHEST;chestRelic=I_Anchor;chestTime=60;chestGold=33;chestSize=1;
    chest_draw(true);screen();art(SLATE,0,0,320,240);chest_draw(false);screen();
    chest_update(KEY_TOUCH,(touchPosition){90,195});CHECK(run.seenEvents&SAPPHIRE);journal=beforeCamp;
    for(int i=0;i<14;i++)run.deck[run.deckN++]=i;
    open_browser(MASTER);browser_update(KEY_TOUCH,(touchPosition){56,173});heldKeys=KEY_TOUCH;
    browser_update(0,(touchPosition){56,74});heldKeys=0;browser_update(0,p);CHECK(gridY==83);
    compare_draw(browserIds[deckIndex]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    browser_update(KEY_B,p);run_new(&run);enter_map();mode=stamp=0;dragging=false;ink_reset();
    map_update(KEY_SELECT,p);CHECK(drawing);
    heldKeys=KEY_TOUCH;
    for(int i=0;i<=40;i++){
        float a=i*.15708f;
        map_update(i?0:KEY_TOUCH,(touchPosition){nx(1,mapSel)+21*cosf(a),node_y(1,mapSel)-240+18*sinf(a)});
    }
    heldKeys=0;map_update(0,p);CHECK(inkN>15&&!stamp);
    map_layer(true);screen();map_layer(false);screen();
    map_update(KEY_L,p);CHECK(!inkN);map_update(KEY_B,p);CHECK(!drawing);
    run.difficulty=5;run.hp=40;enter_city(&run);CHECK(run.hp==70);

    CHECK(track_rank(1049)==1&&track_rank(1050)==2&&track_rank(5550)==5);
    Enemy scaled={.kind=BYRD,.difficulty=2,.move=0};
    CHECK(enemy_intent(&scaled).hits==6);
    scaled.kind=8;CHECK(enemy_intent(&scaled).val==9);
    scaled.difficulty=3;CHECK(enemy_intent(&scaled).val==10);
    scaled.kind=HEART_BOSS;scaled.move=1;CHECK(enemy_intent(&scaled).hits==12);
    scaled.difficulty=4;CHECK(enemy_intent(&scaled).hits==15);
    // Unlock schedules differ by character, even when a relic is shared.
    static const char stages[4][6]={"CRCCR","CRCRC","CCCRR","CCCRR"};
    for(int h=0;h<4;h++){
        run.silent=h;
        for(int u=1;u<=5;u++){
            int cards=0,relics=0;run.unlocks[h]=u;
            for(int id=color_first(&run);id<color_end(&run);id++){
                bool before=pool_card(&run,id);run.unlocks[h]++;
                cards+=!before&&pool_card(&run,id);run.unlocks[h]--;
            }
            for(int id=0;id<I_END;id++){
                bool before=pool_relic(&run,id);run.unlocks[h]++;
                relics+=!before&&pool_relic(&run,id);run.unlocks[h]--;
            }
            CHECK(cards+relics==3);
            CHECK(cards==(stages[h][u-1]=='C'?3:0));
        }
    }
    run_new(&run);run.floor=10;run.foesKilled=8;run.eliteWins=1;won=false;st=ST_OVER;log_result(&run,false);
    result_draw(true);screen();art(SLATE,0,0,320,240);result_draw(false);screen();
    st=ST_TITLE;change_menu(MODES);menu_update(KEY_DRIGHT,p);menuClock+=20;
    title_draw();screen();menu_draw();screen();
    change_menu(NO_MENU);st=ST_REWARD;shop=false;page=BOSS_ITEMS;sceneTitle="Реликвия босса";
    bossItems[0]=I_Sozu;bossItems[1]=I_TinyHouse;bossItems[2]=I_FusionHammer;
    cursor=1;reward_draw_top();screen();art(SLATE,0,0,320,240);reward_draw_bot();screen();
    enter_map();map_layer(true);screen();map_layer(false);tutorial=1;hint_draw();tutorial=0;screen();

    run_silent(&run);actTime=0;deckOpen=false;change_menu(NO_MENU);
    for(int scene=0;scene<4;scene++){
        if(scene==0)enter_city(&run);
        if(scene==1)enter_act(&run,3);
        if(scene==2){run.seenEvents|=ALL_KEYS;enter_act(&run,4);}
        if(scene==3)run_new(&run);
        run.boss=scene==0?AUTOMATON:scene==1?REPTOMANCER:scene==2?HEART_BOSS:4;
        run.floor=scene==2?4:16;start_battle(ROOM_BOSS);intro=0;
        if(scene==0){
            enemy_step(&bt,0,0);CHECK(bt.eN==3&&bt.e[1].kind==BRONZE_ORB);
            CHECK(foe_x(1)<foe_x(0)&&foe_x(2)>foe_x(0));
        }
        if(scene==1){
            bt.eN=5;
            for(int j=0;j<5;j++)init_enemy(&bt,bt.e+j,j==1?REPTOMANCER:DAGGER,0);
            CHECK(foe_bottom(0)<foe_bottom(3)&&foe_x(0)==foe_x(3)&&foe_x(2)==foe_x(4));
        }
        if(scene==2)CHECK(foe_bottom(0)==156);
        if(scene==3){strcpy(eventLine,"Страж   /   Усиление");bt.e[0].move=4;enemyPhase=RECOVER;enemyIndex=0;actionMove=4;phaseTime=12;phaseLength=24;}
        for(int j=0;j<bt.eN;j++)bt.e[j].newborn=false;
        battle_draw_top();screen();
        for(int j=0;j<40;j++){volatile Cmd*old=out;battle_draw_bot();out=old;}
        art(SLATE,0,0,320,240);battle_draw_bot();screen();
    }

    run_new(&run);start_battle(ROOM_NORMAL);intro=enemyPhase=outro=0;mode=0;
    bt.burntN=2;bt.burnt[0]=G_STORM_OF_STEEL+UPGRADE;bt.burnt[1]=C_WILD_STRIKE;
    CHECK(generated_card(NULL,bt.burnt[0])==G_SHIV+UPGRADE&&generated_card(NULL,C_WILD_STRIKE)==C_WOUND);
    CHECK(generated_card(NULL,D_TURBO)==C_VOID&&generated_card(NULL,G_DISTRACTION)==-1);
    battle_update(KEY_TOUCH,(touchPosition){302,77});
    CHECK(deckOpen&&browserKind==BURNT_PILE&&browserN==2&&glossaryOpen);
    glossary_draw(browserIds[0]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    browser_update(KEY_Y,p);CHECK(!glossaryOpen);browser_update(KEY_R,p);CHECK(browserKind==MASTER&&glossaryOpen);
    browser_update(KEY_R,p);CHECK(browserKind==DRAW_PILE&&glossaryOpen);
    browser_update(KEY_B,p);CHECK(!deckOpen);
    tutorial=2;run.hints=2;
    for(int page=2;page<=4;page++){
        CHECK(tutorial==page);
        battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();CHECK(hint_draw());screen();
        hint_update(KEY_A,p);
    }
    CHECK(!tutorial&&!run.hints);

    for(int lang=1;lang<LANG_COUNT;lang++){
        uiLang=lang;CHECK(load_strings(lang));
        for(tutorial=2;tutorial<=4;tutorial++){
            volatile Cmd *mark=out; CHECK(hint_draw());out=mark;
        }
    }
    tutorial=uiLang=0;load_strings(0);

    st=ST_TITLE;variant=0;useSeed=false;selectedSilent=0;journal.level[0]=6;
    change_menu(HERO_PICK);menuClock+=40;
    menu_update(KEY_X,p);CHECK(chosenLevel==1);
    menu_update(KEY_TOUCH,(touchPosition){32,118});CHECK(chosenLevel==0);
    menu_update(KEY_DDOWN,p);CHECK(chosenLevel==0&&levelPreview==6);
    menu_update(KEY_X,p);CHECK(chosenLevel==6);
    title_draw();screen();menu_draw();screen();
    for(int lang=0;lang<LANG_COUNT;lang++){
        uiLang=lang;CHECK(load_strings(lang));
        volatile Cmd *mark=out;
        for(int d=0;d<=MAX_ASCENSION;d++){
            chosenLevel=d;menu_draw();out=mark;
            tl_result result=fit_text(diffLabels[d],NULL,0,0,0,(tl_box){268,24,9,14,1,2,TL_CENTER},WHITE,false);
            CHECK(result.consumed==strlen(tr(diffLabels[d])));
        }
        if(lang==1){title_draw();screen();menu_draw();screen();}
    }
    uiLang=0;load_strings(0);change_menu(NO_MENU);
    run_new(&run);run.boss=4;run.floor=0;enter_map();actTime=0;notice=0;
    // The act intro still frames the boss on top. Manual panning can
    // carry the emblem all the way down to the touch screen.
    goalY=9999;map_update(0,p);scrollY=goalY;CHECK(ny(last_floor())==336);
    scrollY=goalY=crest_scroll();CHECK(ny(last_floor())==CREST_Y);
    map_layer(true);screen();map_layer(false);screen();
    start_battle(ROOM_NORMAL);intro=0;mode=2;item=0;
    int sample[]={I_NeowsLament,I_HappyFlower,I_Kunai,I_WingBoots,I_PenNib,I_Sundial};
    run.relicN=6;memcpy(run.relics,sample,sizeof sample);
    run.count[I_PenNib]=9;bt.attacks=5;run.count[I_WingBoots]=2;
    CHECK(relic_counter(I_Kunai)==2&&relic_counter(I_PenNib)==9&&relic_counter(I_WingBoots)==1);
    CHECK(relic_counter(I_NeowsLament)==3&&relic_counter(I_Sundial)==0);
    battle_draw_top();screen();art(SLATE,0,0,320,240);details();screen();

    run_defect(&run);run.floor=16;run.boss=SLIME_BOSS;start_battle(ROOM_BOSS);
    intro=outro=enemyPhase=0;mode=0;sel=2;bt.hand[sel]=D_RAINBOW;
    bt.focus=2;bt.slots=5;bt.orbN=0;
    for(int i=1;i<=4;i++)channel(&bt,i);
    bt.orbs[2].charge=34;bt.energy=5;
    for(int k=0;k<64;k++){volatile Cmd* mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_DUP,p);CHECK(mode==1);
    battle_update(KEY_X,p);CHECK(mode==4&&orbIndex==0);
    battle_update(KEY_L,p);CHECK(orbIndex==1);
    battle_update(KEY_TOUCH,(touchPosition){orb_x(2),55});CHECK(orbIndex==2);
    CHECK(orb_value(&bt,bt.orbs[2],true)==34&&orb_value(&bt,bt.orbs[2],false)==8);
    battle_draw_top();screen();art(SLATE,0,0,320,240);details();screen();
    for(int l=0;l<LANG_COUNT;l++){
        uiLang=l;CHECK(load_strings(l));
        for(orbIndex=0;orbIndex<5;orbIndex++){volatile Cmd *mark=out;CHECK(orb_details());out=mark;}
    }
    uiLang=1;load_strings(1);orbIndex=3;
    battle_draw_top();screen();art(SLATE,0,0,320,240);details();screen();
    battle_update(KEY_B,p);CHECK(mode==1);battle_update(KEY_B,p);CHECK(!mode);
    battle_update(KEY_TOUCH,(touchPosition){32,31});CHECK(mode==4);
    bt.slots=10;bt.orbN=10;
    for(int j=4;j<10;j++)bt.orbs[j]=(Orb){1+j%4,6};
    battle_update(KEY_TOUCH,(touchPosition){orb_x(9),55});CHECK(orbIndex==9);
    battle_update(KEY_L,p);CHECK(orbIndex==0);
    uiLang=0;load_strings(0);bt.electro=1;
    battle_draw_top();screen();art(SLATE,0,0,320,240);details();screen();

    char liveOrb[256];
    orb_description(liveOrb,sizeof liveOrb,&bt,bt.orbs[0],true);CHECK(strstr(liveOrb,"10"));
    orb_description(liveOrb,sizeof liveOrb,&bt,bt.orbs[2],true);CHECK(strstr(liveOrb,"34"));
    bt.focus=-7;
    orb_description(liveOrb,sizeof liveOrb,&bt,bt.orbs[1],false);CHECK(strstr(liveOrb,"0"));
    CHECK(orb_value(&bt,bt.orbs[3],true)==2);
    run_defect(&run);start_battle(ROOM_NORMAL);intro=mode=0;sel=0;
    bt.hand[0]=D_DUALCAST;bt.e[0].f.hp=100;channel(&bt,O_FROST);
    battle_update(KEY_A,p);battle_update(KEY_A,p);
    for(int j=0;j<14;j++)battle_update(0,p);
    CHECK(bt.orbSerial==1&&bt.orbN==2&&!flashes[(flashIndex-1)%6].removed);
    for(int j=0;j<23;j++)battle_update(0,p);
    CHECK(bt.orbSerial==2&&bt.orbN==1&&flashes[(flashIndex-1)%6].removed&&bt.orbs[0].kind==O_FROST);
