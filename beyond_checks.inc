// Visits all groups even when a single route omits some of them.
{
    run_new(&r);r.seed=0x1234abcd;enter_act(&r,2);enter_act(&r,3);
    r.seenEvents=ALL_KEYS;enter_act(&r,4);r.floor=3;
    CHECK(start_seed(&r)==0x1234abcd&&save_run(&r));
    log_result(&r,true);log_result(&r,false);
    journal=(Journal){0};read_history();
    CHECK(!historyError&&journal.total==2&&journal.hearts==1&&journal.wins==1);
    CHECK(journal.rows[1].seed==0x1234abcd&&journal.rows[0].floor==54);
    fileLen[5]--;journal=(Journal){0};read_history();
    CHECK(!historyError&&journal.total==1&&journal.hearts==1);
    Run restored;CHECK(load_saved_run(&restored)&&restored.act==4&&restored.seenEvents==ALL_KEYS);
    unsigned coverage=0;
    for(unsigned seed3=0;seed3<200;seed3++){
        run_new(&r);r.seed=seed3;r.hp=1;r.seenEvents=RUBY|SAPPHIRE|3;
        enter_act(&r,3);
        CHECK(r.hp==r.maxhp&&r.floor==0&&floor_number(&r)==34&&r.seenEvents==(RUBY|SAPPHIRE));
        CHECK(validate_run(&r,sizeof r));
        for(int j=0;j<16;j++){
            int g=r.normal[j];CHECK(g>=1&&g<=11&&((g<=3)==(j<2)));
            if(j)CHECK(g!=r.normal[j-1]&&r.elite[j]!=r.elite[j-1]);
            coverage|=1u<<g;
        }
    }
    CHECK(coverage==4094);
    for(int g=1;g<=18;g++){
        run_new(&r);enter_act(&r,3);
        if(g<12)r.normal[0]=g;
        else if(g<15)r.elite[0]=g-11;
        else if(g<18)r.boss=TIME_EATER+g-15;
        else{r.seenEvents=ALL_KEYS;enter_act(&r,4);}
        battle_start(&b,&r,g<12?ROOM_NORMAL:g<15||g==18?ROOM_ELITE:ROOM_BOSS);
        CHECK(b.eN>=1&&b.eN<=MAX_ENEMIES);
        b.p.hp=b.p.maxhp=10000;
        for(int j=0;j<16&&!battle_result(&b);j++){
            for(int i=0;i<b.eN;i++){
                Enemy*e=b.e+i;
                CHECK(e->kind>=0&&e->kind<MONSTER_COUNT);
                CHECK(e->move>=0&&e->move<ENEMIES[e->kind].moveN);
                if(e->alive&&e->kind==DAGGER&&j%2)raw_enemy(&b,i,50);
            }
            end_turn(&b);CHECK(b.eN<=MAX_ENEMIES);
        }
    }
    run_new(&r);enter_act(&r,3);r.normal[0]=1;
    battle_start(&b,&r,ROOM_NORMAL);
    raw_enemy(&b,0,100);CHECK(!b.e[0].alive&&!battle_result(&b));
    end_turn(&b);CHECK(!b.e[0].alive);end_turn(&b);CHECK(b.e[0].alive&&b.e[0].f.hp==b.e[0].f.maxhp/2);
    damage_all_raw(&b,200);CHECK(battle_result(&b)==1);
    r.boss=AWAKENED;battle_start(&b,&r,ROOM_BOSS);CHECK(b.eN==3);
    raw_enemy(&b,2,999);CHECK(b.e[2].alive&&b.e[2].move==2);
    end_turn(&b);CHECK(b.e[2].f.hp==300&&b.e[2].move==3);
    raw_enemy(&b,2,999);CHECK(battle_result(&b)==1);
    r.boss=TIME_EATER;battle_start(&b,&r,ROOM_BOSS);
    for(int i=0;i<12;i++){PLAY(C_ANGER);}
    CHECK(b.timeStop&&b.e[0].f.str==2&&!play_card(&b,0,0));
    end_turn(&b);CHECK(!b.timeStop);
    r.seenEvents=ALL_KEYS;enter_act(&r,4);CHECK(validate_run(&r,sizeof r));
    r.floor=3;CHECK(validate_run(&r,sizeof r));r.floor=4;CHECK(!validate_run(&r,sizeof r));
    battle_start(&b,&r,ROOM_BOSS);
    CHECK(b.e[0].f.hp==750&&b.beat==1);
    PLAY(C_STRIKE);CHECK(b.p.hp==r.hp-1);
    raw_enemy(&b,0,900);CHECK(b.e[0].f.hp==450&&!b.e[0].cap);
    end_turn(&b);CHECK(b.e[0].cap==300&&b.p.vuln&&b.p.weak&&b.p.frail);
    raw_enemy(&b,0,900);CHECK(b.e[0].f.hp==150);
    end_turn(&b);raw_enemy(&b,0,900);CHECK(battle_result(&b)==1);
}
