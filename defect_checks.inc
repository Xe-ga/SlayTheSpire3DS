{
    run_defect(&r);
    CHECK(r.hp==75&&r.deckN==10&&r.relics[0]==I_CrackedCore&&r.deck[8]==D_ZAP&&r.deck[9]==D_DUALCAST);
    CHECK(color_end(&r)-color_first(&r)==75);
    r.deck[0]=upgraded(D_STRIKE);r.deck[1]=D_GENETIC_ALGORITHM+(7<<10);
    r.moreEvents=17;r.deck[2]=K_WRITHE;r.deck[3]=upgraded(S_RITUAL_DAGGER);
    clear_run();CHECK(save_run(&r));Run saved;CHECK(load_saved_run(&saved)&&!memcmp(&r,&saved,sizeof r));clear_run();
    battle_start(&b,&r,ROOM_NORMAL);
    CHECK(b.slots==3&&b.orbN==1&&b.orbs[0].kind==O_LIGHTNING);
    for(int j=0;j<120;j++){
        run_defect(&r);r.act=2;r.floor=3;
        int rewards[4],n=reward_cards(&r,ROOM_NORMAL,rewards);
        for(int i=0;i<n;i++)CHECK(BASE(rewards[i])>=D_AGGREGATE&&BASE(rewards[i])<=D_ZAP);
        Shop stock;shop_open(&r,&stock);
        for(int i=0;i<5;i++)CHECK(BASE(stock.stock[i].id)>=D_AGGREGATE&&BASE(stock.stock[i].id)<=D_ZAP);
        for(int i=7;i<10;i++)CHECK(stock.stock[i].id<I_HoveringKite||stock.stock[i].id>I_WristBlade);
        for(int i=10;i<13;i++){int p=stock.stock[i].id;CHECK((p<3||p>5)&&(p<P_PoisonPotion||p>=P_FocusPotion));}
    }
    #define ROBOT() do{RESET();run_defect(&r);b.slots=3;b.p.hp=b.p.maxhp=75;}while(0)
    for(int id=D_AGGREGATE;id<=D_ZAP;id++)for(int level=0;level<2;level++){
        ROBOT();int v=id+level*UPGRADE;
        CHECK(BASE(v)==id&&LEVEL(v)==level&&upgraded(id)==id+UPGRADE);
        channel(&b,O_LIGHTNING);channel(&b,O_DARK);
        for(int j=0;j<6;j++){b.disc[b.discN++]=D_CLAW;b.draw[b.drawN++]=D_STRIKE;}
        b.hand[b.handN++]=D_DEFEND;b.hand[b.handN++]=D_ZAP;
        PLAY(v);
        for(int j=0;j<10&&b.pick;j++)CHECK(choose_card(&b,0));
        CHECK(!b.pick&&b.orbN<=b.slots&&b.handN<=10&&b.energy>=0);
        if(!battle_result(&b)){enemies_begin(&b);enemies_end(&b);}
    }
    ROBOT();r.relics[r.relicN++]=I_Boot;
    CHECK(limit_enemy_damage(&b,b.e,3,true)==5&&!b.relicGlow[I_Boot]);
    PLAY(D_CLAW);CHECK(b.e[0].f.hp==95&&b.relicGlow[I_Boot]);
    ROBOT();r.relics[r.relicN++]=I_EmotionChip;r.relics[r.relicN++]=I_GoldPlatedCables;
    channel(&b,O_LIGHTNING);channel(&b,O_FROST);
    take_player_damage(&b,1);orb_start(&b);
    CHECK(b.p.block==2&&b.e[0].f.hp==94&&b.relicGlow[I_EmotionChip]&&b.relicGlow[I_GoldPlatedCables]);
    ROBOT();PLAY(D_ZAP);PLAY(D_DUALCAST);CHECK(b.e[0].f.hp==84&&!b.orbN);
    ROBOT();PLAY(D_RAINBOW);PLAY(upgraded(D_DEFRAGMENT));orb_end(&b);
    CHECK(b.e[0].f.hp==95&&b.p.block==4&&b.orbs[2].charge==14);
    PLAY(D_FUSION);CHECK(b.e[0].f.hp==85&&b.orbs[0].kind==O_FROST);
    PLAY(D_DUALCAST);CHECK(b.p.block==18);
    PLAY(D_RECURSION);CHECK(b.e[0].f.hp==71&&b.orbs[1].charge==14);
    int e=b.energy;orb_start(&b);CHECK(b.energy==e+1);
    PLAY(D_DUALCAST);CHECK(b.energy==e+4);
    ROBOT();PLAY(D_CORE_SURGE);PLAY(D_BIASED_COGNITION);CHECK(b.focus==4&&!b.bias&&!b.p.artifact);
    PLAY(D_CONSUME);CHECK(b.slots==2&&b.focus==6);
    ROBOT();b.eN=2;b.e[1]=b.e[0];b.e[1].f.hp=50;
    PLAY(D_ELECTRODYNAMICS);orb_end(&b);CHECK(b.e[0].f.hp==94&&b.e[1].f.hp==44);
    PLAY(D_DARKNESS);PLAY(upgraded(D_FISSION));CHECK(!b.orbN&&b.e[0].f.hp==78&&b.e[1].f.hp==22);
    ROBOT();PLAY(D_ECHO_FORM);orb_start(&b);PLAY(D_DEFRAGMENT);CHECK(b.focus==2);
    PLAY(D_AMPLIFY);PLAY(D_CAPACITOR);CHECK(b.slots==7);
    ROBOT();PLAY(D_CLAW);PLAY(D_CLAW);CHECK(b.e[0].f.hp==92);
    PLAY(D_REBOUND);PLAY(D_DEFEND);CHECK(b.drawN==1&&b.draw[0]==D_DEFEND);
    ROBOT();b.hand[0]=D_METEOR_STRIKE;b.handN=1;PLAY(D_RECYCLE);CHECK(b.energy==14&&b.burntN==1);
    ROBOT();r.deck[2]=D_GENETIC_ALGORITHM;PLAY(D_GENETIC_ALGORITHM+3*RAMP_STEP);
    CHECK(card_block(NULL,r.deck[2])==3&&b.p.block==1);
    ROBOT();take_relic(&r,I_DataDisk);take_relic(&r,I_GoldPlatedCables);take_relic(&r,I_RunicCapacitor);
    take_relic(&r,I_SymbioticVirus);take_relic(&r,I_NuclearBattery);battle_start(&b,&r,ROOM_NORMAL);
    CHECK(b.slots==6&&b.orbN==3&&b.focus==1&&b.energy==4);
    take_relic(&r,I_FrozenCore);CHECK(!has_relic(&r,I_CrackedCore)&&has_relic(&r,I_FrozenCore));
    ROBOT();r.potions[0]=P_FocusPotion;r.potions[1]=P_PotionOfCapacity;r.thirdPotion=P_EssenceOfDarkness;
    CHECK(drink(&b,0,0)&&drink(&b,1,0)&&drink(&b,2,0)&&b.slots==5&&b.orbN==5&&b.focus==2);
    for(int j=0;j<5;j++)CHECK(b.orbs[j].kind==O_DARK);
    ROBOT();take_relic(&r,I_EmotionChip);take_relic(&r,I_Inserter);channel(&b,O_FROST);
    self_loss(&b,1);orb_start(&b);CHECK(b.p.block==2&&b.slots==3);orb_start(&b);CHECK(b.slots==4);
    ROBOT();b.hand[b.handN++]=K_REGRET;b.hand[b.handN++]=D_STRIKE;enemies_begin(&b);CHECK(b.p.hp==73);
    #undef ROBOT
}
