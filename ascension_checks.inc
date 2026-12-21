// Run inside the actual UI state machine. No free rewards or heal before boss two.
{
    Journal oldJournal=journal;
    journal=(Journal){0};
    seenHints=ALL_HINTS;pendingHintN=tutorial=0;actTime=0;
    for(int h=0;h<3;h++)for(int level=0;level<=20;level++){
        selectedSilent=h;chosenLevel=level;variant=useSeed=0;new_run();
        int full=(int[]){80,70,75}[h]-(level>=14?(h?4:5):0);
        SCENE(run.difficulty==level&&run.maxhp==full&&run.hp==(level<6?full:(9*full+5)/10));
        SCENE(run.deckN==10+2*(h==1)+(level>=10));
        SCENE(level<10||(run.deck[0]==K_ASCENDERS_BANE&&bottled(&run,0)&&card_def(run.deck[0])->ethereal));
        SCENE(slots(&run)==3-(level>=11));
        take_relic(&run,I_PotionBelt);SCENE(slots(&run)==5-(level>=11));
    }
    journal.level[0]=19;
    run_new(&run);run.difficulty=19;run.floor=15;log_result(&run,true);
    SCENE(journal.level[0]==20&&unlockedLevel==20&&journal.level[1]==0);
    run.difficulty=20;log_result(&run,true);SCENE(journal.level[0]==20&&!unlockedLevel);
    selectedSilent=0;chosenLevel=20;variant=useSeed=0;new_run();
    actTime=0;overlay=HERO_PICK;st=ST_TITLE;resume=false;menuClock+=180;
    title_draw();screen();menu_draw();screen();overlay=NO_MENU;
    run.floor=1;int inHand=0;
    for(int seed=1;seed<=48;seed++){
        srand(seed);run.seed=seed;run.fights=0;start_battle(ROOM_NORMAL);
        for(int j=0;j<bt.handN;j++)inHand+=BASE(bt.hand[j])==K_ASCENDERS_BANE;
    }
    SCENE(inHand>0&&inHand<48);
    for(int lvl=6;lvl<=20;lvl++){
        run.difficulty=lvl;run.maxhp=run.hp=80;tries=0;
        SCENE(idol_damage()==(lvl>=15?28:20)&&light_damage()==(lvl>=15?24:16));
        SCENE(wheel_loss()==(lvl>=15?12:8)&&library_heal()==(lvl>=15?16:26));
        SCENE(trap_chance()==(lvl>=15?35:25)&&scrap_damage()==(lvl>=15?5:3));
        SCENE(price_of(&run,(Offer){.type=GOODS_CARD,.price=75})==(lvl>=16?83:75));
        SCENE(price_of(&run,(Offer){.type=GOODS_PURGE,.price=75})==75);
        Enemy *e=bt.e;bt.eN=1;
        init_enemy(&bt,e,2,0);SCENE(lvl<7||(e->f.hp>=50&&e->f.hp<=56));
        init_enemy(&bt,e,4,0);SCENE(e->f.hp==(lvl>=9?250:240));
        SCENE(bt.threshold==(lvl>=19?40:lvl>=9?35:30));
        init_enemy(&bt,e,BYRD,0);SCENE(e->wings==(lvl>=17?4:3));
        init_enemy(&bt,e,SPIRE_SPEAR,0);SCENE(e->f.artifact==(lvl>=18?2:1));
        init_enemy(&bt,e,AWAKENED,0);SCENE(e->regen==(lvl>=19?15:10));
        init_enemy(&bt,e,DONU,0);SCENE(e->f.artifact==(lvl>=19?3:2));
        init_enemy(&bt,e,HEART_BOSS,0);SCENE(bt.beat==(lvl>=19?2:1)&&e->cap==(lvl>=19?200:300));
        init_enemy(&bt,e,12,17);SCENE(e->f.hp==17&&e->f.maxhp==17);
        init_enemy(&bt,e,3,0);SCENE(lvl<8||(e->f.hp>=85&&e->f.hp<=90));
        enemy_step(&bt,0,0);SCENE(bt.enrage==(lvl>=18?3:2));
        if(lvl>=18)SCENE(e->move==2);
    }
    for(int lvl=14;lvl<=15;lvl++){
        run_new(&run);run.difficulty=lvl;run.floor=5;
        begin_event(false);eventId=BLUE_LADY;eventPending=false;event_options();
        SCENE(optionCount==4);eventSel=3;event_update(KEY_A,p);
        SCENE(run.hp==(lvl==15?76:80));
        begin_event(false);eventId=GOLD_SHRINE;eventPending=false;event_options();
        eventSel=0;event_update(KEY_A,p);SCENE(run.gold==(lvl==15?149:199));
        begin_event(false);eventId=GHOSTS;eventPending=false;prepare_extra();event_options();
        eventSel=0;event_update(KEY_A,p);SCENE(run.deckN==(lvl==15?13:15));
    }
    journal.level[0]=journal.level[1]=journal.level[2]=1;
    unsigned pairs=0;
    for(int boss=TIME_EATER;boss<=DONU;boss++)for(int trial=0;trial<12;trial++){
        run_new(&run);run.seed=trial+5;run.difficulty=trial?20:19;
        run.seenEvents|=ASCEND_ONE;if(trial%2)run.seenEvents|=ALL_KEYS;
        enter_act(&run,3);run.floor=16;run.boss=boss;run.hp=30;
        start_battle(ROOM_BOSS);SCENE(boss_kind(&run)==boss&&floor_number(&run)==50);
        for(int j=0;j<bt.eN;j++)bt.e[j].alive=false;
        after_battle();settle_battle();
        if(!trial){SCENE(st==ST_SPIRE&&floor_number(&run)==51);for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);SCENE(st==ST_OVER&&won&&run.bossWins==1&&!run.secondBoss);continue;}
        int next=run.secondBoss;
        SCENE(st==ST_BATTLE&&run.bossWins==1&&room==ROOM_BOSS&&run.hp==36&&bt.p.hp==36);
        SCENE(next!=boss&&next>=TIME_EATER&&next<=DONU&&floor_number(&run)==51);
        pairs|=1u<<((boss-TIME_EATER)*3+next-TIME_EATER);
        int initial[MAX_HAND];memcpy(initial,bt.hand,sizeof initial);srand(1997);
        heldRun=false;continue_run();SCENE(!memcmp(initial,bt.hand,sizeof initial));SCENE(boss_kind(&run)==next&&run.hp==36);
        SCENE(bt.e[next==AWAKENED?2:next==DONU?1:0].kind==next);
        if(boss==TIME_EATER&&trial==1){
            intro=0;battle_draw_top();screen();battle_draw_bot();screen();
        }
        if(trial==2){
            bt.p.hp=0;after_battle();settle_battle();SCENE(st==ST_OVER&&!won&&run.bossWins==1);continue;
        }
        for(int j=0;j<bt.eN;j++)bt.e[j].alive=false;
        after_battle();settle_battle();
        SCENE(st==ST_SPIRE&&floor_number(&run)==52&&spire.passage==(trial%2));
        for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
        SCENE(run.bossWins==2&&run.perfects==2);
        if(trial%2)SCENE(run.act==4&&!run.secondBoss&&st==ST_MAP&&floor_number(&run)==52);
        else SCENE(st==ST_OVER&&won&&run.act==3);
    }
    SCENE(pairs==0xee);
    int scores[6];
    run_new(&run);run.floor=16;run.difficulty=20;run.bossWins=1;
    run.foesKilled=5;run.eliteWins=run.eliteUnits=1;run.champions=run.perfects=1;
    SCENE(run_scores(&run,false,scores)==450&&scores[4]==225);
    journal=(Journal){0};selectedSilent=chosenLevel=variant=useSeed=0;new_run();
    event_update(KEY_A,p);SCENE(optionCount==2&&gifts[0]==NW_LAMENT&&gifts[1]==NW_HP);
    eventSel=0;event_update(KEY_A,p);SCENE(has_relic(&run,I_NeowsLament));
    run.floor=16;log_result(&run,false);new_run();event_update(KEY_A,p);SCENE(optionCount==4);
    unsigned seenGifts=0,seenCosts=0;
    for(int seed=0;seed<400;seed++){
        run.seed=seed;neow_plan(true);
        for(int j=0;j<4;j++)seenGifts|=1u<<gifts[j];
        seenCosts|=1u<<neowPrice;
        SCENE(!(neowPrice==NW_POOR&&gifts[2]==NW_RICH));
        SCENE(!(neowPrice==NW_CURSE&&gifts[2]==NW_REMOVE2));
        SCENE(!(neowPrice==NW_MAX&&gifts[2]==NW_HP2));
    }
    SCENE(seenGifts==((1u<<(NW_SWAP+1))-1)&&seenCosts==30);
    for(int g=0;g<=NW_SWAP;g++){
        selectedSilent=g%3;chosenLevel=20;variant=2;useSeed=true;seedValue=927+g;
        new_run();actTime=0;gifts[2]=g;neowPrice=NW_POOR;
        event_update(KEY_A,p);eventSel=2;int n=run.deckN;
        event_update(KEY_A,p);
        if(g==NW_REMOVE||g==NW_REMOVE2||g==NW_CHANGE||g==NW_CHANGE2||g==NW_UPGRADE){
            SCENE(deckOpen&&run.gold==0&&deckIndex>0);
            if(g==NW_CHANGE2||g==NW_REMOVE2)browser_update(KEY_A,p);
            browser_update(KEY_B,p);SCENE(!deckOpen&&run.gold==99&&run.deckN==n);
            eventSel=2;event_update(KEY_A,p);
            browser_update(KEY_A,p);
            if(g==NW_CHANGE2||g==NW_REMOVE2)browser_update(KEY_A,p);
            SCENE(!deckOpen&&run.deckN==n-(g==NW_REMOVE?1:g==NW_REMOVE2?2:0));
            SCENE(run.deck[0]==K_ASCENDERS_BANE&&neowPhase==NEOW_GRANTED);
        }
        if(g==NW_CHOOSE||g==NW_NEUTRAL||g==NW_RARE_NEUTRAL||g==NW_RARES){
            SCENE(st==ST_REWARD&&page==CARDS_PICK&&pickN==3);
            SCENE(reward[0]!=reward[1]&&reward[0]!=reward[2]&&reward[1]!=reward[2]);
            reward_update(KEY_A,p);SCENE(run.deckN==n+1);reward_update(KEY_B,p);
            SCENE(st==ST_EVENT&&neowPhase==NEOW_GRANTED);
        }
        if(g==NW_POTIONS)SCENE(st==ST_REWARD&&lootN==3);
        if(g==NW_RANDOM)SCENE(run.deckN==n+1&&card_def(run.deck[n])->rarity==R_RARE);
    }
    for(int mask=0;mask<8;mask++){
        selectedSilent=mask%3;variant=1;useSeed=true;selectedDay=day_number();
        seedValue=selectedSilent+4*((mask&1?0:5)+9*((mask&2?4:0)+11*(mask&4?5:3)));
        new_run();actTime=0;
        SCENE(run.variant==1&&run.difficulty==0&&st==ST_MAP);
        SCENE(mask&1?card_def(run.deck[0])->rarity==R_RARE:run.relicN==2);
        int hp=run.maxhp;take_node(N_FIGHT);
        SCENE(run.maxhp==hp-!!(mask&4)&&bt.plate>=5*!!(mask&4));
        if(mask&2)SCENE(daily_has(&run,MOD_COLORLESS));
        enter_act(&run,2);enter_act(&run,3);
        SCENE(start_seed(&run)==seedValue&&daily_has(&run,DAILY_BINARY)==!(mask&4));
        int choices[4];SCENE(reward_cards(&run,ROOM_NORMAL,choices)==2+!!(mask&4)+has_relic(&run,I_QuestionCard));
    }
    run_new(&run);run.unlocks[0]=run.unlocks[1]=2;
    SCENE(!pool_relic(&run,I_Omamori)&&!pool_relic(&run,I_DuVuDoll)&&!pool_relic(&run,I_BlueCandle));
    run.unlocks[0]=6;run.unlocks[1]=3;
    SCENE(pool_relic(&run,I_Omamori)&&pool_relic(&run,I_DuVuDoll)&&pool_relic(&run,I_BlueCandle));
    take_relic(&run,I_Omamori);take_relic(&run,I_DuVuDoll);take_relic(&run,I_BlueCandle);
    for(int j=0;j<3;j++)acquire_card(&run,K_INJURY);
    SCENE(run.deckN==11&&relic_counter(I_Omamori)==0&&relic_counter(I_DuVuDoll)==1);
    run.floor=1;start_battle(ROOM_NORMAL);
    SCENE(bt.p.str==1&&card_cost(&bt,K_INJURY)==0&&card_cost(&bt,C_WOUND)==-2);
    bt.hand[0]=K_INJURY;bt.p.block=9;
    SCENE(play_card(&bt,0,0)&&bt.p.hp==79&&bt.p.block==9&&bt.burntN==1);
    for(int l=0;l<5;l++){
        int d=(int[]){0,4,9,19,20}[l];
        run_new(&run);run.difficulty=d;enter_act(&run,3);run.floor=16;run.boss=AWAKENED;
        start_battle(ROOM_BOSS);intro=0;bt.paced=false;bt.energy=9;
        Enemy *a=bt.e+2;
        SCENE(bt.eN==3&&bt.e[0].kind==2&&bt.e[1].kind==2&&a->kind==AWAKENED&&a->move==0);
        SCENE(form_key(a)==3&&a->f.maxhp==(d>=9?320:300)&&a->f.str==(d>=4?2:0));
        bt.hand[0]=C_INFLAME;
        SCENE(play_card(&bt,0,2)&&a->f.str==(d>=4?2:0)+(d>=19?2:1));
        a->poison=3;a->lockOn=1;a->f.weak=a->f.vuln=2;
        int power=a->f.str;
        raw_enemy(&bt,2,999);target=2;fix_target(1);
        SCENE(awakening(a)&&!targetable(a)&&form_key(a)==3&&target==0&&!intent_icon(a));
        SCENE(!a->poison&&!a->lockOn&&!a->f.weak&&!a->f.vuln);
        damage_all_raw(&bt,999);damage_all_raw(&bt,999);
        SCENE(awakening(a)&&!battle_result(&bt)&&a->alive&&a->move==2&&!a->f.hp);
        bt.handN=1;bt.hand[0]=C_STRIKE;
        SCENE(first_playable(&bt)<0&&!play_card(&bt,0,2));
        bt.hand[0]=C_DEFEND;SCENE(play_card(&bt,0,2));
        SCENE(!enemy_step(&bt,2,0)&&a->phase==2&&a->f.hp==a->f.maxhp&&form_key(a)==0);
        SCENE(a->move==3&&enemy_intent(a).val==40&&targetable(a));
        bt.e[1].alive=true;
        for(int j=0;j<100;j++)tick_foes();
        SCENE(wingWidth>180&&wingWidth<182&&foe_x(2)-wingWidth*.5f>foe_x(1));
        bt.e[1].alive=false;
        for(int j=0;j<100;j++)tick_foes();
        SCENE(wingWidth>217&&foe_x(2)+wingWidth*.5f<400);
        bt.handN=1;bt.hand[0]=C_INFLAME;
        SCENE(play_card(&bt,0,2)&&power==a->f.str);
        bt.p.block=999;enemy_step(&bt,2,0);
        SCENE(a->move==4||a->move==5);
        int n=bt.drawN;a->move=4;enemy_step(&bt,2,0);
        SCENE(bt.drawN==n+1);
        int voids=0;for(int j=0;j<bt.drawN;j++)voids+=bt.draw[j]==C_VOID;
        SCENE(voids==1);
        raw_enemy(&bt,2,999);SCENE(battle_result(&bt)==1);
    }
    for(int d=16;d<=20;d++){
        run_new(&run);run.difficulty=d;run.floor=1;start_battle(ROOM_NORMAL);
        intro=0;bt.eN=1;bt.paced=false;bt.p.block=900;
        Enemy *e=bt.e;
        init_enemy(&bt,e,CHOSEN,0);SCENE(e->move==(d>=17));
        init_enemy(&bt,e,DARKLING,0);e->move=2;enemy_step(&bt,0,0);
        SCENE(e->f.str==(d>=17?2:0)&&e->f.block==12);
        init_enemy(&bt,e,8,0);e->move=1;SCENE(enemy_intent(e).val==(d>=18?3:2));
        init_enemy(&bt,e,9,0);e->move=2;SCENE(enemy_intent(e).val==(d>=18?2:1));
        init_enemy(&bt,e,SLIME_BOSS,0);e->move=0;SCENE(enemy_intent(e).val==(d>=19?5:3));
        init_enemy(&bt,e,TIME_EATER,0);e->move=1;
        int n=bt.discN;enemy_step(&bt,0,0);
        SCENE(bt.discN==n+(d>=19?2:0));
        e->move=2;enemy_step(&bt,0,0);
        SCENE(bt.p.frail==(d>=19)&&bt.p.weak&&bt.p.vuln);
        e->move=3;e->f.hp=1;e->f.block=0;e->poison=8;
        enemy_step(&bt,0,0);
        SCENE(e->f.hp==e->f.maxhp/2&&!e->poison&&e->f.block==(d>=19?32:0));
        bt.eN=2;init_enemy(&bt,e,DONU,0);init_enemy(&bt,e+1,DECA,0);
        e[1].move=1;enemy_step(&bt,1,0);
        SCENE(e->armor==(d>=19?3:0)&&e[1].armor==e->armor&&e->f.block==16);
        init_enemy(&bt,e,SPIRE_SHIELD,0);init_enemy(&bt,e+1,SPIRE_SPEAR,0);
        int draw=bt.drawN;bt.facing=1;e[1].move=0;
        SCENE(enemy_step(&bt,1,0)&&!enemy_step(&bt,1,1));
        SCENE(bt.drawN==draw+(d>=18?2:0));
        if(d>=18)SCENE(bt.draw[draw]==C_BURN&&bt.draw[draw+1]==C_BURN);
        e->move=2;enemy_step(&bt,0,0);SCENE(d<18||e->f.block==99);
        bt.eN=1;init_enemy(&bt,e,HEART_BOSS,0);
        int hp=e->f.hp;raw_enemy(&bt,0,410);raw_enemy(&bt,0,10);
        SCENE(e->f.hp==hp-(d>=19?200:300)&&e->cap==0);
    }
    // A half-dead Darkling is visible but cannot take another hit. The last
    // knockout breaks all three links permanently, even on the revival turn.
    for(int pos=0;pos<3;pos++){
        run_new(&run);run.difficulty=17;run.floor=1;start_battle(ROOM_NORMAL);
        intro=0;bt.eN=3;bt.paced=false;
        for(int i=0;i<3;i++)init_enemy(&bt,bt.e+i,DARKLING,55);
        Enemy *e=bt.e+pos;e->f.str=4;e->f.weak=1;e->lockOn=3;
        raw_enemy(&bt,pos,500);
        SCENE(regrowing(e)&&!targetable(e)&&!e->f.str&&!e->f.weak&&!e->lockOn&&e->move==3);
        enemy_step(&bt,pos,0);SCENE(regrowing(e)&&e->move==4);
        enemy_step(&bt,pos,0);SCENE(targetable(e)&&e->f.hp==27&&e->move<=2&&(pos!=1||e->move!=1));
        raw_enemy(&bt,pos,500);enemy_step(&bt,pos,0);damage_all_raw(&bt,500);
        enemy_step(&bt,pos,0);
        SCENE(!regrowing(e)&&!e->alive&&battle_result(&bt)==1);
    }
    journal=oldJournal;
}
