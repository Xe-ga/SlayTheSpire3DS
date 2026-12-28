{
    unsigned savedSeed=seed;
    CHECK(CARD_TOTAL==370&&I_DimensionalCoin==179&&I_OldLocket==182&&P_Tonic==43);
    CHECK(S5_END==447&&I_END==196&&RELIC_COUNT==I_END&&P_END==46);
    RESET();
    take_relic(&r,I_DarkstonePeriapt);take_relic(&r,I_Omamori);
    CHECK(acquire_card(&r,K_DOUBT)&&acquire_card(&r,K_REGRET));
    CHECK(r.deckN==10&&r.hp==80&&r.count[I_Omamori]==2);
    take_relic(&r,I_CallingBell);take_relic(&r,I_CallingBell);
    CHECK(r.deckN==11&&r.deck[10]==K_CURSE_OF_THE_BELL&&bottled(&r,10));
    CHECK(r.hp==86&&r.maxhp==86&&curse_count(&r)==1);
    CHECK(!upgradable(K_CURSE_OF_THE_BELL)&&!upgradable(K_PRIDE));
    CHECK(card_cost(&b,K_CURSE_OF_THE_BELL)==-2);
    take_relic(&r,I_BlueCandle);
    PLAY(K_CURSE_OF_THE_BELL);
    CHECK(b.p.hp==79&&b.burntN==1&&b.burnt[0]==K_CURSE_OF_THE_BELL);
    RESET();
    take_relic(&r,I_Omamori);take_relic(&r,I_CallingBell);
    CHECK(r.count[I_Omamori]==1&&r.deckN==10);
    b.hand[b.handN++]=K_PRIDE;end_hand(&b);
    CHECK(b.drawN==1&&b.draw[0]==K_PRIDE&&b.discN==1);
    RESET();PLAY(K_PRIDE);CHECK(b.burntN==1&&b.energy==9);
    // One manual choice per resolution, exactly one physical card discarded.
    RESET();b.paced=true;PLAY(C_DOUBLE_TAP);
    b.disc[b.discN++]=C_DEFEND;b.disc[b.discN++]=C_STRIKE;
    PLAY(C_HEADBUTT);
    CHECK(b.pick==PICK_HEAD&&choose_card(&b,1)&&pending_strikes(&b));
    CHECK(b.drawN==1&&b.draw[0]==C_DEFEND);
    advance_strike(&b);
    CHECK(b.pick==PICK_HEAD&&choose_card(&b,1));
    CHECK(!pending_strikes(&b)&&b.drawN==2&&b.draw[1]==C_STRIKE&&b.e[0].f.hp==82);
    CHECK(b.discN==2&&b.disc[0]==C_DOUBLE_TAP&&b.disc[1]==C_HEADBUTT);
    RESET();take_relic(&r,I_Sundial);take_relic(&r,I_Abacus);
    r.count[I_Sundial]=2;b.evolve=1;b.fire=6;b.jugger=3;
    b.disc[b.discN++]=C_STRIKE;b.draw[b.drawN++]=C_VOID;
    draw_cards(&b,1);
    CHECK(b.handN==2&&b.hand[0]==C_VOID&&b.hand[1]==C_STRIKE);
    CHECK(b.p.block==6&&b.energy==11&&b.e[0].f.hp==91&&!r.count[I_Sundial]);
    RESET();take_relic(&r,I_ToughBandages);take_relic(&r,I_HoveringKite);
    PLAY(G_BURST);b.hand[b.handN++]=G_TACTICIAN;b.hand[b.handN++]=G_REFLEX;
    b.hand[b.handN++]=G_STRIKE;b.draw[b.drawN++]=G_DEFEND;b.draw[b.drawN++]=G_STRIKE;
    PLAY(G_SURVIVOR);
    CHECK(b.pick==PICK_DISCARD&&choose_card(&b,0));
    CHECK(b.pick==PICK_DISCARD&&choose_card(&b,0));
    CHECK(!b.pick&&b.discards==2&&b.p.block==22&&b.handN==3&&b.energy==10);
    for(int hero=0;hero<4;hero++){
        if(hero==0)run_new(&r);else if(hero==1)run_silent(&r);else if(hero==2)run_defect(&r);else run_watcher(&r);
        take_relic(&r,I_CursedKey);take_relic(&r,I_PrismaticShard);
        for(int k=0;k<4;k++)r.unlocks[k]=1;
        int colors=0,out[5];
        for(int j=0;j<80;j++){
            int n=reward_cards(&r,ROOM_NORMAL,out);
            CHECK(n==3);
            for(int k=0;k<n;k++){
                int id=BASE(out[k]);CHECK(id<W_BETA&&pool_card(&r,id)&&card_def(id)->rarity<=R_RARE);
                CHECK(!is_curse(id)&&card_def(id)->type!=T_STATUS);
                for(int z=0;z<k;z++)CHECK(id!=BASE(out[z]));
                colors|=1<<(id<W_ALPHA?id<D_AGGREGATE?id<G_A_THOUSAND_CUTS?id<C_APOTHEOSIS?0:4:1:2:3);
            }
            n=roll_cards(&r,ROOM_NORMAL,out,false);
            for(int k=0;k<n;k++)CHECK(BASE(out[k])>=color_first(&r)&&BASE(out[k])<color_end(&r));
        }
        CHECK(colors==31);
        for(int t=R_COMMON;t<=R_RARE;t++){
            int id=bell_relic(&r,t);
            CHECK(id>=0&&RELICS[id].rarity==t&&(id<I_BottledFlame||id>I_BottledTornado));
        }
        battle_start(&b,&r,ROOM_NORMAL);
        CHECK(b.slots==(hero==2?3:1)&&b.maxEnergy==4);
        if(hero!=2){PLAY(D_ZAP);CHECK(b.orbN==1);}
        take_relic(&r,I_CallingBell);
        clear_run();
        // Checkpoint every floor. Use the real room setup but do not fake player input.
        Run restored;
        for(int act=1;act<=4;act++){
            if(act==4)r.seenEvents|=ALL_KEYS;
            if(act>1)enter_act(&r,act);
            int last=act==4?3:15;
            for(int floor=0;floor<=last;floor++){
                r.floor=floor;
                CHECK(save_run(&r)&&load_saved_run(&restored)&&!memcmp(&r,&restored,sizeof r));
                r=restored;
                if(floor==last){
                    battle_start(&b,&r,ROOM_BOSS);CHECK(b.eN>0&&b.maxEnergy==4);
                    if(act==4)CHECK(b.e[0].kind==HEART_BOSS);
                }
            }
        }
    }
    clear_run();seed=savedSeed;
}
