{
#define WATCH() do{RESET();run_watcher(&r);b.p.hp=b.p.maxhp=72;b.drawPerTurn=5;b.e[0].f.hp=b.e[0].f.maxhp=500;}while(0)
    WATCH();
    CHECK(r.deckN==10&&r.hp==72&&r.relics[0]==I_PureWater&&r.deck[8]==W_ERUPTION&&r.deck[9]==W_VIGILANCE);
    CHECK(color_end(&r)-color_first(&r)==75&&curse_count(&r)==0);
    clear_run();r.unlocks[3]=2;
    CHECK(save_run(&r));Run copy;CHECK(load_saved_run(&copy)&&!memcmp(&copy,&r,sizeof r));clear_run();
    battle_start(&b,&r,ROOM_NORMAL);CHECK(b.handN==6&&b.hand[5]==W_MIRACLE);
    take_relic(&r,I_HolyWater);battle_start(&b,&r,ROOM_NORMAL);CHECK(b.handN==8&&b.hand[7]==W_MIRACLE);
    for(int id=W_ALPHA;id<=W_EXPUNGER;id++)for(int plus=0;plus<2;plus++){
        WATCH();
        for(int j=0;j<6;j++){b.draw[b.drawN++]=W_STRIKE;b.disc[b.discN++]=W_DEFEND;}
        int v=id+plus*UPGRADE;
        CHECK(upgraded(id)==id+UPGRADE&&BASE(v)==id&&LEVEL(v)==plus);
        if(id==W_DEUS_EX_MACHINA){
            b.draw[b.drawN++]=v;draw_cards(&b,1);
            CHECK(b.handN==2+plus&&b.burntN==1&&b.hand[0]==W_MIRACLE);continue;
        }
        if(id==W_EXPUNGER)v+=RAMP_STEP*3;
        PLAY(v);
        for(int j=0;j<12&&b.pick;j++)CHECK(choose_card(&b,0));
        CHECK(!b.pick&&b.handN<=MAX_HAND&&b.energy>=0);
    }
    WATCH();PLAY(W_VIGILANCE);CHECK(b.stance==CALM&&b.p.block==8);
    PLAY(W_ERUPTION);CHECK(b.stance==WRATH&&b.energy==8&&b.e[0].f.hp==491);
    CHECK(card_damage(&b,W_STRIKE,0)==12&&intent_damage(&b,b.e,9)==18);
    PLAY(W_EMPTY_FIST);CHECK(b.stance==STANCE_NONE&&b.e[0].f.hp==473);
    WATCH();PLAY(W_WORSHIP);PLAY(W_WORSHIP);
    CHECK(b.stance==DIVINITY&&b.energy==9&&!b.mantra&&card_damage(&b,W_BRILLIANCE,0)==66);
    enemies_begin(&b);enemies_end(&b);CHECK(!b.stance);
    WATCH();PLAY(W_MENTAL_FORTRESS);PLAY(W_FLURRY_OF_BLOWS);PLAY(W_TRANQUILITY);
    CHECK(b.handN==1&&b.hand[0]==W_FLURRY_OF_BLOWS&&b.p.block==4);
    WATCH();b.draw[0]=W_STRIKE;b.draw[1]=W_DEFEND;b.draw[2]=W_WEAVE;b.drawN=3;
    PLAY(W_CUT_THROUGH_FATE);CHECK(b.pick==PICK_SCRY&&b.optionN==2&&option_card(&b,0)==W_WEAVE);
    CHECK(choose_card(&b,0)&&choose_card(&b,-1)&&b.handN==2&&b.hand[1]==W_DEFEND);
    WATCH();b.draw[b.drawN++]=W_MIRACLE;PLAY(W_JUST_LUCKY);
    CHECK(b.pick==PICK_SCRY&&!b.p.block&&b.e[0].f.hp==500&&b.attacks==0);
    CHECK(choose_card(&b,-1)&&b.p.block==2&&b.e[0].f.hp==497&&b.attacks==1);
    WATCH();b.stance=WRATH;b.waveHand=1;PLAY(W_HALT);
    CHECK(b.p.block==12&&b.e[0].f.weak==1);
    WATCH();b.e[0].f.block=17;PLAY(W_PRESSURE_POINTS);PLAY(W_PRESSURE_POINTS);
    CHECK(b.e[0].mark==16&&b.e[0].f.hp==476&&b.e[0].f.block==17);
    WATCH();b.hand[0]=W_SANDS_OF_TIME;b.hand[1]=W_PERSEVERANCE;b.handN=2;PLAY(W_ESTABLISHMENT);
    end_hand(&b);CHECK(b.handN==2&&card_cost(&b,b.hand[0])==2&&card_block(&b,b.hand[1])==7);
    WATCH();b.paced=true;PLAY(W_TANTRUM);CHECK(!b.stance&&b.waves==3);
    advance_strike(&b);CHECK(b.e[0].f.hp==497&&b.waves==2);
    advance_strike(&b);advance_strike(&b);CHECK(b.stance==WRATH&&b.e[0].f.hp==491&&b.drawN==1);
    WATCH();b.draw[b.drawN++]=W_STRIKE;PLAY(W_OMNISCIENCE);
    CHECK(choose_card(&b,0)&&b.e[0].f.hp==488&&b.burntN==2);
    WATCH();PLAY(W_VAULT);int hp=b.p.hp;end_turn(&b);CHECK(b.p.hp==hp&&b.turn==1&&!b.vault);
    WATCH();r.potions[0]=P_StancePotion;r.potions[1]=P_BottledMiracle;r.thirdPotion=P_Ambrosia;
    CHECK(drink(&b,0,0)&&choose_card(&b,1)&&b.stance==CALM);
    CHECK(drink(&b,1,0)&&b.handN==2&&drink(&b,2,0)&&b.stance==DIVINITY);
    for(int h=0;h<4;h++){
        if(!h)run_new(&r);else if(h==1)run_silent(&r);else if(h==2)run_defect(&r);else run_watcher(&r);
        for(int stage=0;stage<=5;stage++){
            r.unlocks[h]=stage+1;int gated=0;
            for(int i=color_first(&r);i<color_end(&r);i++)gated+=!pool_card(&r,i+UPGRADE);
            const int locked[4][6]={{9,6,6,3,0,0},{9,6,6,3,3,0},{9,6,3,0,0,0},{9,6,3,0,0,0}};
            CHECK(gated==locked[h][stage]);
            for(int j=0;j<36;j++){
                Shop shop;shop_open(&r,&shop);int out[4],n=reward_cards(&r,ROOM_NORMAL,out);
                for(int i=0;i<n;i++)CHECK(pool_card(&r,out[i]));
                for(int i=0;i<5;i++)CHECK(pool_card(&r,shop.stock[i].id));
                CHECK(pool_card(&r,transformed(&r,r.deck[0])));
                for(int i=7;i<10;i++)CHECK(pool_relic(&r,shop.stock[i].id));
            }
        }
    }
    WATCH();PLAY(W_FORESIGHT);PLAY(W_DEVOTION);
    for(int j=0;j<7;j++)b.draw[b.drawN++]=W_DEFEND;
    enemies_begin(&b);enemies_end(&b);
    CHECK(b.pick==PICK_SCRY&&b.handN==0&&b.mantra==2);
    CHECK(choose_card(&b,-1)&&b.handN==6&&b.hand[5]==W_MIRACLE);
    WATCH();PLAY(W_MASTER_REALITY);PLAY(W_ALPHA);
    CHECK(b.drawN==1&&b.draw[0]==W_BETA+UPGRADE);
    draw_cards(&b,1);CHECK(play_card(&b,0,0)&&b.draw[0]==W_OMEGA+UPGRADE);
    draw_cards(&b,1);CHECK(play_card(&b,0,0)&&b.omega==60);
    enemies_begin(&b);CHECK(b.e[0].f.hp==440);
    WATCH();PLAY(W_WISH+UPGRADE);int gold=r.gold;
    CHECK(b.pick==PICK_WISH&&!choose_card(&b,-1)&&choose_card(&b,1)&&r.gold==gold+30);
    WATCH();PLAY(W_TALK_TO_THE_HAND);PLAY(W_TANTRUM);
    CHECK(b.p.block==6&&b.stance==WRATH);
    WATCH();PLAY(W_MEDITATE);CHECK(b.ending&&b.stance==CALM);
    WATCH();b.e[0].f.hp=8;PLAY(W_LESSONS_LEARNED);int plus=0;
    for(int i=0;i<r.deckN;i++)plus+=LEVEL(r.deck[i]);
    CHECK(plus==1);
    WATCH();b.turn=1;PLAY(W_BLASPHEMY);end_turn(&b);CHECK(battle_result(&b)==-1);
    for(int i=0;i<120;i++){
        RESET();run_defect(&r);r.unlocks[2]=1;
        PLAY(D_WHITE_NOISE);CHECK(b.handN&&pool_card(&r,b.hand[0]));
        b.hello=2;start_powers(&b);
        for(int j=0;j<b.handN;j++)CHECK(pool_card(&r,b.hand[j]));
    }
    // Exercise each generator through its public gameplay path. A foreign
    // attack uses the unlocks of its owner even when the Watcher is maxed.
    for(int h=0;h<4;h++)for(int j=0;j<72;j++){
        RESET();
        if(h==1)run_silent(&r);else if(h==2)run_defect(&r);else if(h==3)run_watcher(&r);
        for(int k=0;k<4;k++)r.unlocks[k]=1;
        if(h==3){
            r.unlocks[h]=6;
            PLAY(W_FOREIGN_INFLUENCE+UPGRADE);
            CHECK(b.pick==PICK_FOREIGN&&b.optionN==3);
            for(int k=0;k<3;k++)CHECK(pool_card(&r,b.options[k]));
            CHECK(choose_card(&b,0));r.unlocks[h]=1;
        }else{
            int creator=h==0?C_INFERNAL_BLADE:h==1?G_DISTRACTION:D_WHITE_NOISE;
            PLAY(creator);
        }
        CHECK(b.handN==1&&pool_card(&r,b.hand[0]));
        PLAY(C_METAMORPHOSIS);PLAY(C_CHRYSALIS);
        CHECK(b.drawN==6);
        for(int i=0;i<b.drawN;i++)CHECK(pool_card(&r,b.draw[i]));
        r.relics[r.relicN++]=I_DeadBranch;r.relics[r.relicN++]=I_Enchiridion;
        exhaust_card(&b,C_WOUND);opening_book(&b);
        CHECK(b.handN==3&&pool_card(&r,b.hand[1])&&pool_card(&r,b.hand[2]));
        if(j%4==3){PLAY(C_DISCOVERY);}
        else{r.potions[0]=P_AttackPotion+j%4;CHECK(drink(&b,0,0));}
        CHECK(b.pick==PICK_DRAFT&&b.optionN==3);
        for(int i=0;i<3;i++)CHECK(pool_card(&r,b.options[i]));
    }
    Journal prev=journal;journal=(Journal){0};WATCH();
    CHECK(!hero_open(3));journal.plays[1]=1;journal.level[0]=1;CHECK(hero_open(3));
    r.potions[0]=P_Ambrosia;CHECK(note_owned(&r)&&!note_owned(&r));
    CHECK(discovered(journal.seenPotions,P_Ambrosia)&&discovered(journal.seenRelics,I_PureWater));
    CHECK(library_hidden(W_BLASPHEMY)&&!library_hidden(W_VIGILANCE));
    journal=prev;
#undef WATCH
}
