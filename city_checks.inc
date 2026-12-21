{
    unsigned groups=0,elites=0,bosses=0;
    for(unsigned seed=0;seed<200;seed++){
        run_new(&r);r.seed=seed;r.hp=1;r.gold=258;r.floor=16;r.purges=2;r.deck[0]=upgraded(C_STRIKE);
        enter_city(&r);
        CHECK(r.act==2&&r.hp==80&&r.floor==0&&r.gold==258&&r.purges==2&&LEVEL(r.deck[0]));
        CHECK(r.boss>=CHAMP&&r.boss<=COLLECTOR);
        bosses|=1u<<(r.boss-CHAMP);
        for(int j=0;j<16;j++){
            CHECK((j<2)==(r.normal[j]<=5));
            CHECK(!j||(r.elite[j]!=r.elite[j-1]&&r.normal[j]!=r.normal[j-1]));
            CHECK(j<2||r.normal[j]!=r.normal[j-2]);
            b=(Battle){.run=&r};spawn_encounter(&b,ROOM_NORMAL);
            CHECK(b.eN&&b.eN<=3&&b.encounter==r.normal[j]);
            groups|=1u<<b.encounter;
            b=(Battle){.run=&r};spawn_encounter(&b,ROOM_ELITE);
            CHECK(b.eN&&b.eN<=3);elites|=1u<<r.lastElite;
        }
    }
    CHECK(bosses==7&&elites==14&&groups==16382);
    for(int k=BYRD;k<MONSTER_COUNT;k++){
        if(k==BYRD_DOWN)continue;
        b=(Battle){.run=&r,.eN=1,.p={2000,2000},.ai=99};
        init_enemy(&b,b.e,k,0);
        for(int j=0;j<14;j++){
            for(int i=0;i<b.eN;i++){
                Enemy*e=b.e+i;
                CHECK(e->move>=0&&e->move<ENEMIES[e->kind].moveN);
                CHECK(enemy_intent(e).type<=M_SLIME);
            }
            end_turn(&b);
            CHECK(b.eN<=3&&b.discN<=MAX_PILE);
        }
    }
    b=(Battle){.run=&r,.eN=1,.p={80,80}};
    init_enemy(&b,b.e,BYRD,30);
    for(int j=0;j<3;j++)card_hit_enemy(&b,0,6);
    CHECK(!b.e->wings&&b.e->move==3&&b.e->f.hp==21);
    end_turn(&b);CHECK(b.e->move==4&&b.p.hp==80);
    end_turn(&b);end_turn(&b);CHECK(b.e->wings==3);
    init_enemy(&b,b.e,SPHERE,0);end_turn(&b);
    CHECK(b.e->f.block==65&&b.e->f.artifact==3);
    init_enemy(&b,b.e,CHAMP,0);raw_enemy(&b,0,215);CHECK(b.e->move==5);
    end_turn(&b);CHECK(b.e->move==6&&b.e->f.str==6);
    init_enemy(&b,b.e,AUTOMATON,0);end_turn(&b);CHECK(b.eN==3&&b.e[1].kind==BRONZE_ORB);
    b.drawN=1;b.draw[0]=C_BASH;b.e[1].move=2;enemy_step(&b,1,0);
    CHECK(!b.drawN&&b.e[1].prison==C_BASH+1);
    raw_enemy(&b,1,100);CHECK(b.handN&&b.hand[b.handN-1]==C_BASH);
    raw_enemy(&b,0,400);CHECK(battle_result(&b)==1);
    b=(Battle){.run=&r,.eN=1,.p={80,80}};
    init_enemy(&b,b.e,STAB_BOOK,0);b.e->move=0;end_turn(&b);
    CHECK(b.p.hp==68&&b.e->guard==3&&b.discN==2);
}
