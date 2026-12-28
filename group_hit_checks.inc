// Community #6 and #7. Simulated encounters, not the players' original saves.
{
    touchPosition p={0};
    const int actions[]={C_DEFEND,C_STRIKE,C_BASH,C_CLEAVE,G_DAGGER_SPRAY};
    for(int i=0;i<5;i++)for(int touch=0;touch<2;touch++){
        bool silent=i==4;
        if(silent)run_silent(&run);else run_new(&run);
        run.floor=3;run.seed=38;start_battle(ROOM_NORMAL);intro=0;
        bt.eN=silent?3:2;
        for(int j=0;j<bt.eN;j++){
            init_enemy(&bt,bt.e+j,GREEN_LOUSE,0);
            bt.e[j].f.hp=bt.e[j].f.maxhp=12+j*2;
            bt.e[j].curl=6;
        }
        bt.energy=3;bt.handN=5;
        for(int j=0;j<bt.handN;j++)bt.hand[j]=silent?G_DEFEND:C_DEFEND;
        sel=2;target=0;bt.hand[sel]=actions[i];
        for(int f=0;f<96;f++){
            tick++;if(pulse)pulse--;if(impact)impact--;
            if(touch){
                if(!f)grab_card(sel,(touchPosition){160,150});
                heldKeys=f<16?KEY_TOUCH:0;
                battle_update(0,(touchPosition){160,43});
            }else battle_update(f==0||f==2?KEY_A:0,p);
            out=(Cmd*)0x200000;
            battle_draw_top();screen();battle_draw_bot();
            CHECK(out-(volatile Cmd*)0x200000<2048);
        }
        CHECK(bt.cardsThisTurn==1&&bt.handN==4&&!intentN&&!cardReady&&!pending_strikes(&bt)&&!drag_live());
        int hurt=0;for(int j=0;j<bt.eN;j++){
            if(bt.e[j].f.hp<bt.e[j].f.maxhp){
                hurt++;
                CHECK(!bt.e[j].curl);
            }
        }
        CHECK(hurt==(i==0?0:i<3?1:bt.eN));
        if(i==0)CHECK(bt.p.block==5);
    }
    out=(Cmd*)0x200000;
}
// Community update. Synthetic setups isolate actions without using a device wallet.
{
    touchPosition p={0};
    for(int scene=0;scene<7;scene++){
        run_silent(&run);start_battle(ROOM_NORMAL);intro=0;
        bt.eN=3;
        for(int j=0;j<3;j++){init_enemy(&bt,bt.e+j,0,0);bt.e[j].f.hp=bt.e[j].f.maxhp=40;}
        bt.energy=3;bt.handN=3;bt.hand[1]=G_DEFEND;bt.hand[2]=G_STRIKE;
        bt.drawN=6;bt.discN=0;bt.paced=true;
        for(int j=0;j<6;j++)DRAW_OF(&bt)[j]=j==5?G_SLICE:G_BACKFLIP;
        int id=(int[]){G_DAGGER_SPRAY,G_DAGGER_THROW,G_ACROBATICS,upgraded(G_PREPARED),G_CALCULATED_GAMBLE,G_SURVIVOR,G_MASTERFUL_STAB}[scene];
        bt.hand[0]=id;
        if(scene==5)bt.hand[1]=G_REFLEX;
        if(scene==6){
            run.potions[0]=P_FairyPotion;bt.p.hp=7;
            for(int i=0;i<7;i++)take_player_damage(&bt,1);
            CHECK(run.potions[0]==0&&bt.p.hp==21&&card_cost(&bt,id)==7);
            CHECK(!play_card(&bt,0,0)&&bt.energy==3&&bt.handN==3);
            bt.energy=7;
        }
        CHECK(play_card(&bt,0,0));
        if(scene==0){
            CHECK(pending_strikes(&bt));advance_strike(&bt);
            for(int j=0;j<3;j++)CHECK(bt.e[j].f.hp==36);
            CHECK(pending_strikes(&bt));advance_strike(&bt);
            for(int j=0;j<3;j++)CHECK(bt.e[j].f.hp==32);
            CHECK(!pending_strikes(&bt));
        }else if(scene<=3){
            int n=scene==1?1:scene==2?3:2;
            CHECK(bt.pick==PICK_DISCARD&&bt.handN==2+n&&bt.drawN==6-n&&option_card(&bt,2)==G_SLICE);
            CHECK(choose_card(&bt,0));
            if(scene==3){CHECK(bt.pick==PICK_DISCARD);CHECK(choose_card(&bt,0));}
            CHECK(!bt.pick&&bt.handN==2+n-(scene==3?2:1)&&bt.hand[scene==3?0:1]==G_SLICE);
            CHECK(deals[scene==3?0:1].id==G_SLICE);
        }else if(scene==4){
            CHECK(bt.discards==2&&bt.handN==2&&bt.hand[0]==G_SLICE&&bt.drawN==4&&bt.burntN==1);
        }else if(scene==5){
            CHECK(choose_card(&bt,0)&&!bt.pick&&bt.discards==1&&bt.handN==3&&bt.hand[1]==G_SLICE);
        }else CHECK(!bt.energy&&bt.e[0].f.hp==28);
    }
    run_new(&run);run.floor=1;room=ROOM_NORMAL;eventPending=campReward=false;
    take_relic(&run,I_QuestionCard);
    reset_page(LIST,"test");combatLoot=true;give(GOODS_GOLD,12);battle_cards(ROOM_NORMAL,0);
    int gold=run.gold,count=run.deckN;
    CHECK(draftN[0]==4);
    reward_update(KEY_A,p);CHECK(loot[0].sold&&run.gold==gold+12);
    reward_update(KEY_B,p);CHECK(st==ST_MAP&&unclaimed);
    map_update(KEY_B,p);CHECK(st==ST_REWARD&&!unclaimed&&cursor==1);
    cursor=0;reward_update(KEY_A,p);CHECK(run.gold==gold+12);
    cursor=1;reward_update(KEY_A,p);CHECK(page==CARDS_PICK&&pickN==4);
    reward_update(KEY_L,p);CHECK(deckOpen);browser_update(KEY_B,p);CHECK(!deckOpen);
    reward_update(KEY_DLEFT,p);CHECK(rewardSel==3);
    int kept[4];memcpy(kept,reward,sizeof kept);
    reward_update(KEY_R,p);CHECK(st==ST_MAP&&unclaimed&&pendingRewards.cardPage);
    map_update(KEY_TOUCH,(touchPosition){156,219});
    CHECK(st==ST_REWARD&&page==CARDS_PICK&&rewardSel==3&&pickN==4&&!memcmp(kept,reward,sizeof kept));
    reward_update(KEY_TOUCH,(touchPosition){158,213});CHECK(st==ST_MAP&&unclaimed);
    map_update(KEY_B,p);CHECK(st==ST_REWARD&&page==CARDS_PICK&&rewardSel==3&&run.gold==gold+12);
    pickN=5;reward[4]=G_DEFEND;
    reward_update(KEY_TOUCH,(touchPosition){306,92});CHECK(rewardSel==4&&page==CARDS_PICK);
    reward_update(KEY_A,p);CHECK(run.deckN==count+1&&loot[1].sold);
    reward_update(KEY_B,p);CHECK(st==ST_MAP&&!unclaimed);
    chestRelic=I_Anchor;chestGold=25;chest_loot();CHECK(st==ST_REWARD&&lootN==2);
    reward_update(KEY_A,p);CHECK(loot[0].sold&&run.gold==gold+37);
    reward_update(KEY_TOUCH,(touchPosition){128,211});CHECK(st==ST_MAP&&unclaimed);
    map_update(KEY_X,p);CHECK(mode==2);map_update(KEY_B,p);CHECK(!mode&&unclaimed);
    map_update(KEY_B,p);CHECK(st==ST_REWARD&&cursor==1&&loot[0].sold&&loot[1].id==I_Anchor);
    reward_update(KEY_A,p);reward_update(KEY_B,p);CHECK(st==ST_MAP&&!unclaimed&&has_relic(&run,I_Anchor));
    run.act=1;reset_page(BOSS_ITEMS,"test");bossItems[0]=I_CursedKey;
    reward_update(KEY_B,p);CHECK(skipBoss&&run.act==1);
    reward_update(KEY_B,p);CHECK(!skipBoss&&page==BOSS_ITEMS);
    reward_update(KEY_TOUCH,(touchPosition){44,216});CHECK(skipBoss);
    reward_update(KEY_A,p);CHECK(st==ST_MAP&&run.act==2&&!has_relic(&run,I_CursedKey));
    actTime=0;begin_event(false);eventId=GHOSTS;event_options();eventSel=0;
    event_update(KEY_Y,p);CHECK(previewId==S_APPARITION);
    event_update(KEY_Y,p);CHECK(previewUpgrade);event_update(KEY_B,p);CHECK(previewId<0);
    event_update(KEY_L,p);CHECK(deckOpen&&browserKind==MASTER);
    browser_update(KEY_B,p);CHECK(st==ST_EVENT&&!deckOpen);
    run.potions[0]=P_FairyPotion;run.potions[1]=P_FruitJuice;
    int max=run.maxhp;
    event_update(KEY_X,p);CHECK(mode==2&&can_use());
    event_update(KEY_A,p);CHECK(run.maxhp==max+5&&run.potions[1]==0);
    event_update(KEY_DLEFT,p);CHECK(!can_use());
    event_update(KEY_DDOWN,p);CHECK(item<run.relicN);
    event_update(KEY_B,p);CHECK(!mode&&st==ST_EVENT);
    reset_page(LIST,"test");give(GOODS_POTION,P_BloodPotion);
    run.potions[0]=P_FairyPotion;run.potions[1]=P_FruitJuice;
    reward_update(KEY_TOUCH,(touchPosition){270,212});CHECK(mode==2&&can_use());
    reward_update(KEY_A,p);CHECK(run.potions[1]==0&&run.maxhp==max+10);
    reward_update(KEY_B,p);CHECK(!mode&&!loot[0].sold&&st==ST_REWARD);
    reward_update(KEY_TOUCH,(touchPosition){42,212});CHECK(deckOpen&&browserKind==MASTER);
    browser_update(KEY_B,p);reward_update(KEY_A,p);
    CHECK(loot[0].sold&&run.potions[1]==P_BloodPotion);
    st=ST_EVENT;
    for(int kind=SMITH;kind<=BOOKS;kind++){
        open_browser(kind);deckIndex=2;gridY=12;eventPending=true;
        browser_update(KEY_L,p);CHECK(browserKind==MASTER);
        browser_update(KEY_B,p);CHECK(browserKind==kind&&deckOpen&&deckIndex==2&&gridY==12&&eventPending);
    }
    deckOpen=eventPending=false;
    st=ST_TITLE;change_menu(MODES);menuSel=0;
    int langBefore=uiLang;
    for(uiLang=0;uiLang<LANG_COUNT;uiLang++){
        CHECK(load_strings(uiLang));
        for(int j=0;j<3;j++){
            const char *s=PATCH_TEXT.modes[j];
            tl_result r=fit_text(s,NULL,0,0,0,(tl_box){92,34,9,15,1,2,TL_CENTER},WHITE,false);
            CHECK(r.lines>0&&r.lines<=2&&r.width<=92&&r.height<=34&&r.consumed==strlen(tr(s)));
        }
    }
    uiLang=langBefore;CHECK(load_strings(uiLang));
    sub_input(KEY_TOUCH,(touchPosition){228,45});CHECK(overlay==RULES);
    customEditor=false;variant=0;change_menu(OPTIONS);menuSel=7;wideBattle=false;
    menu_update(KEY_A,p);CHECK(wideBattle);
    menu_update(KEY_TOUCH,(touchPosition){112,190});CHECK(wideBattle);
    menu_update(KEY_TOUCH,(touchPosition){265,190});CHECK(!wideBattle);
    change_menu(NO_MENU);
}

// Automatic focus must not wrap at the edge, even during a previous play.
{
    touchPosition p={0};
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;
    bt.energy=9;bt.handN=6;
    for(int i=0;i<bt.handN;i++)bt.hand[i]=C_DEFEND;
    sel=5;
    battle_update(KEY_A,p);battle_update(KEY_A,p);
    CHECK(bt.handN==5&&sel==4&&!intentN);
    battle_update(KEY_A,p);battle_update(KEY_A,p);
    CHECK(queued_at(4)==1&&sel==3);
    grab_card(sel,(touchPosition){210,150});
    heldKeys=KEY_TOUCH;battle_update(0,(touchPosition){210,50});
    heldKeys=0;battle_update(0,p);
    CHECK(queued_at(3)==2&&sel==2);
    for(int i=0;i<150&&intentN;i++){
        battle_update(0,p);CHECK(sel==2);
    }
    CHECK(!intentN&&bt.handN==3);
    player_input(KEY_DRIGHT,p);CHECK(sel==0);
    player_input(KEY_DLEFT,p);CHECK(sel==2);
    // Skip a reserved neighbour, keep focus when an earlier slot disappears.
    bt.handN=5;sel=3;fxTime=44;confirm_card();CHECK(sel==4);
    confirm_card();CHECK(sel==2);
    player_input(KEY_B,p);player_input(KEY_B,p);
    CHECK(!intentN&&sel==2);
    sel=1;confirm_card();CHECK(sel==2);
    sel=4;confirm_card();CHECK(sel==3);
    for(int i=0;i<150&&intentN;i++)battle_update(0,p);
    CHECK(!intentN&&bt.handN==3&&sel==2);
    // Drawing into the vacated slot must not move the cursor back to zero.
    bt.hand[2]=C_SHRUG_IT_OFF;bt.drawN=1;DRAW_OF(&bt)[0]=C_STRIKE;
    fxTime=flight=0;confirm_card();
    CHECK(!intentN&&bt.handN==3&&sel==2&&bt.hand[2]==C_STRIKE);
    // With no cards free, cancelling the last reservation restores focus.
    sel=2;confirm_card();confirm_card();confirm_card();
    CHECK(intentN==3&&sel==0);
    player_input(KEY_B,p);CHECK(intentN==2&&sel==0&&!queued_at(sel));
}

// Exercise real player input, damage, reactions and both display lists.
{
    touchPosition pos={0};
    for(int scenario=0;scenario<15;scenario++){
        int hit=scenario%3;
        bool defect=scenario<3,slimes=scenario==4||scenario==9||scenario==10;
        bool silent=(scenario>=6&&scenario<9)||scenario==11;
        bool partial=scenario==9||scenario==11;
        if(defect){
            run_defect(&run);
            take_relic(&run,I_NeowsLament);
            take_relic(&run,I_DollysMirror);
            take_relic(&run,I_FrozenEgg2);
            take_relic(&run,I_Torii);
        }else if(silent)run_silent(&run);
        else run_new(&run);
        run.seed=silent?0x6CC8CC4B:38;run.floor=silent?10:3;
        start_battle(ROOM_NORMAL);intro=0;
        // There is also a five-slime encounter. On turn two only three
        // may remain, with holes between their original target slots.
        bt.eN=scenario==9||scenario==10?5:scenario==12?2:scenario==13?4:3;
        if(slimes)bt.turn=2;
        bt.handN=5;
        int hand[]={D_DEFEND,D_CLAW,D_DEFEND,D_CLAW,D_SWEEPING_BEAM};
        for(int j=0;j<5;j++)bt.hand[j]=hand[j];
        if(!defect)bt.hand[1]=silent?G_STRIKE:C_THUNDER_CLAP;
        for(int j=0;j<bt.eN;j++){
            int kind=slimes?(j%2?0:18):scenario>=12&&j%2?1:GREEN_LOUSE;
            init_enemy(&bt,bt.e+j,kind,0);
            bt.e[j].f.hp=bt.e[j].f.maxhp=scenario==7?(j==2?17:11):15;
            if(partial&&(scenario==9?j%2==1:j==0)){
                bt.e[j].alive=false;bt.e[j].f.hp=0;
            }
            if(scenario==14&&j!=1)bt.e[j].f.hp=3;
            if(!slimes)bt.e[j].curl=(scenario==5&&j==0)?0:scenario==7&&j==1?4:6;
        }
        sel=1;target=hit;
        for(int frame=0;frame<68;frame++){
            tick++;if(pulse)pulse--;if(impact)impact--;
            if(scenario==7){
                if(!frame)grab_card(sel,(touchPosition){108,150});
                heldKeys=frame<16?KEY_TOUCH:0;
                battle_update(0,(touchPosition){160,48});
                if(frame==15)CHECK(drag_live()&&target==1&&bt.energy==3&&!bt.cardsThisTurn);
            }else battle_update(frame==0||frame==2?KEY_A:0,pos);
            out=(Cmd*)0x200000;
            battle_draw_top();screen();battle_draw_bot();
            CHECK(out-(volatile Cmd*)0x200000<2048);
        }
        CHECK(bt.cardsThisTurn==1&&bt.handN==4&&!cardReady&&!intentN);
        for(int j=0;j<bt.eN;j++){
            Enemy *e=bt.e+j;
            if(partial&&(scenario==9?j%2==1:j==0)){
                CHECK(!e->alive&&!e->f.hp&&!e->f.vuln);continue;
            }
            if(scenario==14&&j!=1){
                CHECK(!e->alive&&!e->f.hp&&!motion[j].death);continue;
            }
            bool hurt=(!silent&&!defect)||hit==j;
            CHECK((e->f.hp<e->f.maxhp)==hurt);
            CHECK(!motion[j].change);
            if(!slimes&&hurt&&!(scenario==5&&j==0))CHECK(!e->curl&&e->f.block==(scenario==7?4:6));
            if(!silent&&!defect)CHECK(e->f.vuln==1);
        }
    }
}

{
    touchPosition p={0};
    sel=0;
    player_input(circle_press(-120,0),p);CHECK(sel==bt.handN-1);circle_press(0,0);
    player_input(directions(KEY_CSTICK_RIGHT|KEY_CSTICK_UP),p);CHECK(sel==0&&!mode);
    intents[0]=(PlayIntent){.slot=bt.handN-1};intentN=1;
    player_input(KEY_DLEFT,p);CHECK(sel==bt.handN-2);
    player_input(KEY_DRIGHT,p);CHECK(sel==0);intentN=0;
    run_new(&run);begin_event(true);event_update(KEY_A,p);
    CHECK(neowPhase==NEOW_GIFTS);
    int oldSel=eventSel,oldGift=gifts[0];
    event_update(KEY_Y,p);CHECK(previewMap);
    event_update(KEY_DUP,p);CHECK(goalY>0);
    event_update(KEY_A,p);event_update(KEY_TOUCH,(touchPosition){150,120});
    event_update(0,p);CHECK(st==ST_EVENT&&previewMap&&run.floor==0);
    event_update(KEY_B,p);
    CHECK(!previewMap&&eventSel==oldSel&&gifts[0]==oldGift&&neowPhase==NEOW_GIFTS);
    {
        run.relics[run.relicN++]=I_MealTicket;run.hp=10;run.gold=500;
        begin_shop();st=ST_MERCHANT;shop=false;
        CHECK(run.hp==25);
        merchant_update(KEY_B,p);CHECK(unclaimed&&st==ST_MAP&&pendingRewards.tag==STORE_TAG);
        map_update(KEY_B,p);CHECK(!unclaimed&&st==ST_MERCHANT&&run.hp==25);
        merchant_update(KEY_A,p);CHECK(shop&&page==STORE);
        cursor=2;reward_update(KEY_A,p);CHECK(merchant.stock[2].sold);
        int coins=run.gold,deck=run.deckN;Shop before=merchant;
        reward_update(KEY_B,p);CHECK(st==ST_MAP&&unclaimed);
        map_update(KEY_TOUCH,(touchPosition){156,219});
        CHECK(st==ST_REWARD&&shop&&cursor==2&&run.hp==25);
        for(int j=0;j<14;j++){
            Offer a=merchant.stock[j],b=before.stock[j];
            CHECK(a.id==b.id&&a.price==b.price&&a.sale==b.sale&&a.sold==b.sold);
        }
        reward_update(KEY_A,p);CHECK(run.gold==coins&&run.deckN==deck);
        reward_update(KEY_B,p);CHECK(st==ST_MAP);
    }
    reset_page(CARDS_PICK,"");pickN=3;rewardSel=1;reward[1]=C_THUNDER_CLAP;
    int cards=run.deckN;
    reward_update(KEY_L,p);CHECK(deckOpen&&browserKind==MASTER&&browserN==cards);
    browser_update(KEY_B,p);CHECK(!deckOpen&&page==CARDS_PICK&&rewardSel==1);
    reward_update(KEY_TOUCH,(touchPosition){20,12});CHECK(deckOpen);
    browser_update(KEY_SELECT,p);CHECK(!deckOpen&&run.deckN==cards&&!rewardCompare);
    reward_update(KEY_Y,p);CHECK(rewardCompare);
    reward_update(KEY_SELECT,p);CHECK(deckOpen);
    browser_update(KEY_SELECT,p);CHECK(!deckOpen&&rewardCompare&&rewardSel==1);
}

// Stick, stylus and read-only map views. Keep the display lists for previews.
{
    CHECK(!circle_press(17,14));
    CHECK(circle_press(110,50)==KEY_DRIGHT);
    CHECK(!(directions(KEY_CPAD_UP)&(KEY_DUP|KEY_DDOWN)));
    CHECK(!circle_press(55,123)&&circleHeld==KEY_DRIGHT);
    CHECK(!circle_press(15,115)&&circleHeld==KEY_DRIGHT);
    CHECK(circle_press(15,115)==KEY_DUP);
    CHECK(!circle_press(38,116)&&circleHeld==KEY_DUP);
    circle_press(0,0);
    CHECK(!circle_press(5,-95));
    CHECK(circle_press(5,-95)==KEY_DDOWN);
    CHECK(!circle_press(0,0)&&!circleHeld);
    CHECK(directions(KEY_DDOWN)==KEY_DDOWN);

    run_new(&run);run.seed=19;run.floor=6;enter_map();ink_reset();
    out=(Cmd*)0x200000;
    touchPosition p={0},pen={23,24};
    int initial=mapSel;
    heldKeys=KEY_DDOWN;
    for(int i=0;i<210;i++)map_update(0,p);
    CHECK(scrollY==map_bottom()&&ny(1)==292&&!drawing);
    heldKeys=KEY_DUP;
    for(int i=0;i<330;i++)map_update(0,p);
    CHECK(scrollY==map_top()&&ny(last_floor())==336);
    heldKeys=0;map_update(KEY_B,p);
    for(int i=0;i<40;i++)map_update(0,p);
    CHECK(scrollY==0);
    map_layer(true);screen();map_layer(false);screen();
    heldKeys=KEY_TOUCH;map_update(KEY_TOUCH,pen);
    map_update(0,(touchPosition){117,90});heldKeys=0;map_update(0,p);
    CHECK(drawing&&!inkN&&!stamp&&!dragging&&mapSel==initial);
    CHECK(ink_width()==INK_WIDTH);
    heldKeys=KEY_TOUCH;map_update(KEY_TOUCH,(touchPosition){160,5});
    heldKeys=0;map_update(0,p);CHECK(!inkN);
    heldKeys=KEY_TOUCH;map_update(KEY_TOUCH,(touchPosition){23,92});
    heldKeys=0;map_update(0,p);CHECK(inkN==1);
    map_update(KEY_L,p);CHECK(!inkN);
    for(int n=0;n<=INK_CAP;n++){
        inkN=n;
        CHECK(ink_width()>=0&&ink_width()<=INK_WIDTH);
        CHECK((ink_width()>0)==(n<INK_CAP));
        if(n==INK_CAP/2)CHECK(ink_width()==INK_WIDTH/2);
    }
    inkN=0;
    heldKeys=KEY_TOUCH;
    for(int i=0;i<=40;i++){
        float a=i*.15708f;
        map_update(i?0:KEY_TOUCH,(touchPosition){nx(7,mapSel)+23*cosf(a),node_y(7,mapSel)-240+21*sinf(a)});
    }
    heldKeys=0;map_update(0,p);CHECK(inkN>18&&!stamp);
    map_layer(true);screen();map_layer(false);screen();
    int used=inkN;
    map_update(KEY_TOUCH,pen);CHECK(!drawing&&inkN==used);
    map_update(KEY_SELECT,p);CHECK(drawing);
    map_update(KEY_L,p);CHECK(!inkN);
    circle_press(0,-125);circle_press(0,-125);
    for(int i=0;i<130;i++)map_update(0,p);
    CHECK(scrollY==map_bottom());
    circle_press(0,0);map_update(KEY_B,p);CHECK(!drawing&&!stamp);
    heldKeys=KEY_TOUCH;map_update(KEY_TOUCH,(touchPosition){140,180});
    map_update(0,(touchPosition){140,60});heldKeys=0;map_update(0,p);
    CHECK(!dragging&&!stamp&&scrollY==map_bottom());
    start_battle(ROOM_NORMAL);intro=0;sel=2;fxTime=18;
    int hp=bt.p.hp,turn=bt.turn;
    menu_update(KEY_START,p);CHECK(overlay==PAUSED&&pause_has_map());
    battle_draw_top();pause_draw_top();screen();art(SLATE,0,0,320,240);menu_draw();screen();
    menu_update(KEY_Y,p);CHECK(pauseMap);
    menu_update(KEY_A,p);menu_update(KEY_TOUCH,(touchPosition){166,123});
    menu_update(0,p);menu_update(KEY_DUP,p);
    CHECK(pauseMap&&overlay==PAUSED&&!stamp&&run.floor==6&&mapSel==initial);
    map_layer(true);screen();menu_draw();screen();
    menu_update(KEY_B,p);CHECK(!pauseMap&&overlay==PAUSED);
    menu_update(KEY_START,p);
    CHECK(!overlay&&st==ST_BATTLE&&sel==2&&fxTime==18&&bt.p.hp==hp&&bt.turn==turn);
    State roomsToCheck[]={ST_EVENT,ST_MERCHANT,ST_CHEST,ST_CAMP,ST_REWARD,ST_BATTLE};
    for(int j=0;j<6;j++){
        st=roomsToCheck[j];run.floor=last_floor();eventSel=1;
        menu_update(KEY_START,p);menu_update(KEY_TOUCH,(touchPosition){151,215});
        CHECK(pauseMap&&run.floor==last_floor());
        volatile Cmd *mark=out;map_layer(true);menu_draw();out=mark;
        menu_update(KEY_START,p);
        CHECK(!overlay&&!pauseMap&&eventSel==1&&st==roomsToCheck[j]);
    }
    uiLang=0;run_new(&run);enter_map();mode=2;
    item=run.relicN;take_relic(&run,I_MercuryHourglass);
    map_layer(true);screen();art(SLATE,0,0,320,240);details();screen();
    volatile Cmd *mark=out;
#ifdef HAVE_RELIC_LORE
    CHECK(strstr(relic_desc(I_MercuryHourglass),"в начале вашего хода"));
    CHECK(relic_info(I_MercuryHourglass,20,107,(tl_box){280,78,9,14,1,6,TL_LEFT}));
    CHECK(!relic_info(I_MercuryHourglass,20,107,(tl_box){280,25,9,14,1,6,TL_LEFT}));
    for(int id=0;id<I_DimensionalCoin;id++){
        CHECK(*relic_lore(id));
        const char *effect=relic_desc(id);
        tl_result r=fit_text(effect,NULL,0,20,107,(tl_box){280,78,9,14,1,6,TL_LEFT},WHITE,false);
        CHECK(r.consumed==strlen(effect));
    }
#endif
    out=mark;
    storyPage=0;
    for(int eye=-1;eye<=1;eye+=2){
        testEye=eye;draw_story("A #yB ~C~ @D@",156,83);CHECK(testDepth==0);
    }
    CHECK(out-mark==8&&mark[0].x==mark[4].x);
    for(int i=1;i<4;i++)CHECK(mark[i].x-mark[4+i].x>1.6f);
    testEye=0;out=mark;
    draw_story("A #yB ~C~ @D@",156,83);
    CHECK(out-mark==4&&testDepth==0);
    testEye=1;out=mark;
    draw_story("A #yB ~C~ @D@",46,9);
    CHECK(out-mark==4&&testDepth==0);
    testEye=0;out=mark;
}

// Isolate each relic in a real reward roll, before and after its owner's
// unlock. A shared unlock must work on all four characters, including those
// with zero progression of their own. Class-only relics stay restricted.
{
    static const struct {int hero,level,id[3],exclusive;} packs[]={
        {0,2,{I_Omamori,I_PrayerWheel,I_Shovel},0},
        {0,5,{I_BlueCandle,I_DeadBranch,I_SingingBowl},0},
        {1,2,{I_DuVuDoll,I_SmilingMask,I_TinyChest},0},
        {1,4,{I_ArtOfWar,I_Courier,I_PandorasBox},0},
        {2,4,{I_GoldPlatedCables,I_Turnip,I_RunicCapacitor},5},
        {2,5,{I_EmotionChip,I_SymbioticVirus,I_DataDisk},7},
        {3,4,{I_Akabeko,I_Duality,I_CeramicFish},2},
        {3,5,{I_StrikeDummy,I_TeardropLocket,I_CloakClasp},6}
    };
    for(unsigned p=0;p<sizeof packs/sizeof *packs;p++){
        int owner=packs[p].hero,level=packs[p].level;
        for(int j=0;j<3;j++)for(int h=0;h<4;h++){
            int id=packs[p].id[j],tier=RELICS[id].rarity;
            Run probe={0};probe.silent=h;
            memset(journal.points,0,sizeof journal.points);
            journal.points[owner]=trackSteps[level]-1;
            progress_snapshot(&probe);
            memset(probe.spent,1,sizeof probe.spent);
            probe.spent[id]=0;
            CHECK(!pool_relic(&probe,id)&&relic_of_tier(&probe,tier)==I_Circlet);
            journal.points[owner]++;
            progress_snapshot(&probe);
            CHECK(pool_relic(&probe,id));
            bool eligible=h==owner||!(packs[p].exclusive&(1<<j));
            CHECK(relic_of_tier(&probe,tier)==(eligible?id:I_Circlet));
        }
    }
}

// Issue #5. Queue the three upgrades or wait between them. A17+ needs
// four hits to land, so the same play must leave a stack of Flight.
{
    seenHints=ALL_HINTS;heldKeys=0;tempo=1;
    for(int s=0;s<24;s++){
        int hit=(s/2)%3,step=s&1?6:40;
        bool split=s>=12&&s<18,high=s>=18,reverse=(s/6)&1;
        run_new(&run);run.hints=0;run.act=2;run.floor=2;run.seed=5;run.normal[0]=4;
        run.difficulty=high?17:0;
        start_battle(ROOM_NORMAL);intro=0;
        CHECK(bt.eN==3);
        for(int j=0;j<3;j++){
            CHECK(bt.e[j].kind==BYRD&&bt.e[j].wings==(high?4:3));
            bt.e[j].f.hp=bt.e[j].f.maxhp=31;
        }
        bt.handN=5;bt.energy=4;
        bt.hand[0]=UPGRADE+(reverse?C_CLOTHESLINE:C_THUNDER_CLAP);
        bt.hand[1]=UPGRADE+(reverse?C_THUNDER_CLAP:C_CLOTHESLINE);
        bt.hand[2]=UPGRADE+C_POMMEL_STRIKE;bt.hand[3]=bt.hand[4]=C_DEFEND;
        bt.drawN=2;DRAW_OF(&bt)[0]=C_STRIKE;DRAW_OF(&bt)[1]=C_DEFEND;
        sel=0;target=hit;bool landed=false;
        for(int t=0;t<158;t++){
            tick++;if(pulse)pulse--;if(impact)impact--;
            unsigned k=0;
            for(int j=0;j<3;j++)if(t==4+j*step||t==6+j*step){
                target=split&&j==2?(hit+1)%3:hit;k=KEY_A;
            }
            battle_update(k,(touchPosition){0});
            if(motion[hit].change)landed=true;
            if(t%12&&!motion[hit].change)continue;
            out=(Cmd*)0x200000;battle_draw_top();
            int birds=0;
            for(volatile Cmd *c=(Cmd*)0x200000;c<out;c++){
                int id=c->id-10000;
                for(int n=0;n<2;n++)for(int j=0;j<5;j++){
                    const Motion *clip=&poses[n?BYRD_DOWN:BYRD][j];
                    if(id>=clip->start&&id<clip->start+clip->n){birds++;break;}
                }
            }
            CHECK(birds==3);
            screen();battle_draw_bot();CHECK(out-(volatile Cmd*)0x200000<2048);
        }
        CHECK(bt.cardsThisTurn==3&&bt.energy==0&&bt.handN==4&&!intentN&&!cardReady);
        CHECK(landed==(!split&&!high)&&!motion[hit].change);
        CHECK(bt.e[hit].wings==(split||high?1:0));
        CHECK(foe_bottom(hit)==(landed?187:187-BYRD_LIFT));
        if(landed){
            CHECK(bt.e[hit].move==3&&bt.e[hit].f.hp==(reverse?14:11));
            FoePose old[MAX_ENEMIES]={0};int hp[MAX_ENEMIES+1]={0};
            for(int i=0;i<3;i++)old[i]=foe_pose(i);
            bt.e[hit].move=5;enemy_step(&bt,hit,0);observe_foes(old,3,hp);
            CHECK(bt.e[hit].wings==3&&motion[hit].change&&foe_bottom(hit)==187-BYRD_LIFT);
            while(motion[hit].change){
                out=(Cmd*)0x200000;battle_draw_top();tick_foes();
            }
        }
    }
    for(int n=0;n<GROUP_COUNT;n++){
        group_start(n);
        CHECK(bt.eN>=2&&bt.eN<=MAX_ENEMIES);
        if(n==GROUP_COUNT-2)CHECK(bt.eN==5);
        if(n==GROUP_COUNT-1)CHECK(bt.e[0].alive&&bt.e[1].alive);
        for(int t=0;t<68;t++){
            tick++;if(pulse)pulse--;if(impact)impact--;
            battle_update(t==1||t==3?KEY_A:0,(touchPosition){0});
            if(t%6==0||t==3){
                out=(Cmd*)0x200000;
                battle_draw_top();screen();battle_draw_bot();
                CHECK(out-(volatile Cmd*)0x200000<2048);
            }
        }
        CHECK(bt.cardsThisTurn==1&&bt.handN==4&&!intentN&&!cardReady);
        for(int i=0;i<bt.eN;i++)CHECK(!motion[i].change&&!motion[i].death);
    }
}
