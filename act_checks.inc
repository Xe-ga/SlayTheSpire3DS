// Fight and plan regressions for the base difficulty of Exordium.
{
    unsigned seen=0,groups=0;
    for(unsigned j=0;j<500;j++){
        run_new(&r);r.seed=j;plan_act(&r);
        Run copy=r;plan_act(&copy);
        CHECK(!memcmp(copy.normal,r.normal,sizeof r.normal)&&r.boss==copy.boss);
        seen|=1u<<r.boss;
        for(int i=0;i<15;i++){
            CHECK(i==0||r.elite[i]!=r.elite[i-1]);
            CHECK(i==0||r.normal[i]!=r.normal[i-1]);
            CHECK(i<2||r.normal[i]!=r.normal[i-2]);
            CHECK((i<3)==(r.normal[i]<=4));
            if(i==3&&r.normal[2]==3){CHECK(r.normal[i]!=13);}
            if(i==3&&r.normal[2]==4){CHECK(r.normal[i]!=8&&r.normal[i]!=9);}
            b=(Battle){.run=&r};spawn_encounter(&b,ROOM_NORMAL);
            groups|=1u<<b.encounter;
            CHECK(b.eN<=MAX_ENEMIES&&b.eN>0);
            int dup[MONSTER_COUNT]={0};
            for(int a=0;a<b.eN;a++){
                Enemy *e=b.e+a;const EnemyDef *def=&ENEMIES[e->kind];
                CHECK(e->f.hp>=def->hpMin&&e->f.hp<=def->hpMax&&e->alive);
                CHECK(e->move>=0&&e->move<def->moveN);
                seen|=1u<<e->kind;dup[e->kind]++;
            }
            if(b.encounter==6){CHECK(b.eN==4&&dup[16]<=1&&dup[WIZARD]<=1&&dup[14]<=2&&dup[15]<=2&&dup[17]<=2);}
            if(b.encounter==9){CHECK(b.eN==5&&dup[0]==2&&dup[18]==3);}
        }
        for(int i=0;i<3;i++){b=(Battle){.run=&r};spawn_encounter(&b,ROOM_ELITE);seen|=1u<<b.e[0].kind;}
    }
    CHECK(groups==32766&&seen==(1u<<(HEXA+1))-1);
}
RESET();init_enemy(&b,b.e,9,111);
CHECK(b.e[0].move==3&&b.e[0].f.block==8);
PLAY(C_STRIKE);CHECK(b.e[0].move==3&&b.e[0].f.hp==111);
PLAY(C_STRIKE);CHECK(b.e[0].move==4&&b.e[0].f.hp==107);
end_turn(&b);CHECK(b.e[0].move==0&&b.p.hp==80);
end_turn(&b);end_turn(&b);CHECK(b.p.hp==44&&b.e[0].move==2);
end_turn(&b);CHECK(b.p.str==-1&&b.p.dex==-1&&b.e[0].move==0);
PLAY(C_DEFEND);CHECK(b.p.block==4);
RESET();init_enemy(&b,b.e,9,110);
for(int i=0;i<3;i++)end_turn(&b);
CHECK(b.p.hp==80&&b.e[0].move==0);
RESET();init_enemy(&b,b.e,3,83);end_turn(&b);PLAY(C_DEFEND);CHECK(b.e[0].f.str==2);
RESET();init_enemy(&b,b.e,7,48);b.e[0].move=1;end_turn(&b);
b.hand[b.handN++]=C_STRIKE;CHECK(!play_card(&b,0,0)&&b.p.net);
end_turn(&b);CHECK(!b.p.net);
RESET();init_enemy(&b,b.e,11,45);end_turn(&b);CHECK(r.gold==84);
raw_enemy(&b,0,99);CHECK(r.gold==99&&b.recovered==15);
RESET();init_enemy(&b,b.e,10,21);raw_enemy(&b,0,25);CHECK(b.p.vuln==2);
RESET();init_enemy(&b,b.e,GREEN_LOUSE,14);int curl=b.e[0].curl;
PLAY(C_STRIKE);CHECK(b.e[0].f.block==curl&&b.e[0].curl==0);
RESET();init_enemy(&b,b.e,SLIME_BOSS,140);end_turn(&b);
CHECK(b.discN==3&&b.e[0].move==1);end_turn(&b);end_turn(&b);CHECK(b.p.hp==45);
raw_enemy(&b,0,71);CHECK(enemy_intent(b.e).type==M_SPLIT);end_turn(&b);
CHECK(b.eN==2&&b.e[0].kind==SPIKE_L&&b.e[1].kind==13&&b.p.hp==45);
for(int i=0;i<2;i++){CHECK(b.e[i].f.hp==69);raw_enemy(&b,i,37);}
end_turn(&b);CHECK(b.eN==4&&b.p.hp==45);
for(int i=0;i<4;i++){CHECK(b.e[i].f.maxhp==32&&!b.e[i].newborn);}
RESET();init_enemy(&b,b.e,HEXA,250);end_turn(&b);
CHECK(enemy_intent(b.e).val==7&&enemy_intent(b.e).hits==6);
end_turn(&b);CHECK(b.p.hp==38);
for(int i=2;i<=8;i++){CHECK(b.e[0].move==i);b.p.block=99;end_turn(&b);}
CHECK(b.e[0].move==2&&b.discN==6&&b.e[0].f.str==2);
for(int i=0;i<6;i++){CHECK(b.disc[i]==C_BURN+UPGRADE);}
RESET();init_enemy(&b,b.e,4,240);b.shift=b.threshold=30;
raw_enemy(&b,0,30);CHECK(b.e[0].move==4&&b.e[0].f.block==20);
end_turn(&b);PLAY(C_TWIN_STRIKE);CHECK(b.p.hp==77);
end_turn(&b);end_turn(&b);CHECK(b.e[0].move==3&&b.shift==40);
