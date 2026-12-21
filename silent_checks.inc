{
    run_silent(&r);
    CHECK(r.hp==70&&r.maxhp==70&&r.deckN==12&&r.deck[11]==G_NEUTRALIZE);
    battle_start(&b,&r,ROOM_NORMAL);CHECK(b.handN==7&&b.drawN==5);
    take_relic(&r,I_RingOfTheSerpent);
    CHECK(!has_relic(&r,I_SnakeRing));
    battle_start(&b,&r,ROOM_NORMAL);CHECK(b.handN==6);
    for(int j=0;j<120;j++){
        run_silent(&r);Shop stock;shop_open(&r,&stock);
        int rewards[4],n=reward_cards(&r,ROOM_NORMAL,rewards);
        for(int i=0;i<n;i++)CHECK(BASE(rewards[i])>=G_A_THOUSAND_CUTS&&BASE(rewards[i])<G_SHIV);
        for(int i=0;i<5;i++)CHECK(!stock.stock[i].sold&&BASE(stock.stock[i].id)>=G_A_THOUSAND_CUTS);
        for(int i=5;i<7;i++)CHECK(BASE(stock.stock[i].id)<G_A_THOUSAND_CUTS);
        for(int i=10;i<13;i++)CHECK(stock.stock[i].id<3||stock.stock[i].id>5);
    }
    for(int id=G_A_THOUSAND_CUTS;id<=G_SHIV;id++)for(int plus=0;plus<2;plus++){
        RESET();run_silent(&r);
        b.hand[0]=G_DEFEND;b.hand[1]=G_STRIKE;b.handN=2;
        b.hand[b.handN++]=id+UPGRADE*plus;
        bool playable=play_card(&b,2,0);
        CHECK(playable==(id!=G_REFLEX&&id!=G_TACTICIAN));
        int budget=12;
        while(b.pick&&budget-->0)CHECK(choose_card(&b,0));
        CHECK(!b.pick&&b.handN<=MAX_HAND&&b.energy>=0);
    }
    RESET();run_silent(&r);take_relic(&r,I_SneckoSkull);
    b.e[0].f.artifact=1;PLAY(G_DEADLY_POISON);CHECK(!b.e[0].poison);
    PLAY(G_DEADLY_POISON);PLAY(upgraded(G_CATALYST));CHECK(b.e[0].poison==19);
    b.e[0].kind=SPHERE;b.e[0].f.block=20;enemies_begin(&b);
    CHECK(b.e[0].f.hp==81&&b.e[0].poison==18&&b.e[0].f.block==20);
    RESET();run_silent(&r);take_relic(&r,I_TheSpecimen);
    b.e[1]=b.e[0];b.eN=2;b.e[0].f.hp=b.e[0].f.maxhp=5;
    PLAY(G_CORPSE_EXPLOSION);PLAY(G_STRIKE);
    CHECK(!b.e[0].alive&&b.e[1].f.hp==95&&b.e[1].poison==6);
    RESET();run_silent(&r);take_relic(&r,I_HoveringKite);take_relic(&r,I_Tingsha);take_relic(&r,I_ToughBandages);
    b.hand[0]=G_TACTICIAN;b.hand[1]=G_REFLEX;b.handN=2;b.drawN=3;
    PLAY(G_SURVIVOR);CHECK(b.pick==PICK_DISCARD&&choose_card(&b,0));
    CHECK(b.energy==11&&b.p.block==11&&b.e[0].f.hp==97);
    PLAY(G_SURVIVOR);CHECK(b.handN==2&&b.energy==10&&b.discards==2);
    RESET();run_silent(&r);take_relic(&r,I_WristBlade);PLAY(G_ACCURACY);PLAY(G_ENVENOM);
    PLAY(G_BLADE_DANCE);CHECK(b.handN==3&&play_card(&b,0,0));
    CHECK(b.e[0].f.hp==88&&b.e[0].poison==1);
    PLAY(G_BURST);PLAY(G_DEADLY_POISON);CHECK(b.e[0].poison==11);
    PLAY(G_WELL_LAID_PLANS);CHECK(request_retain(&b)&&choose_card(&b,0));enemies_begin(&b);
    CHECK(b.handN==1&&b.hand[0]==G_SHIV);
    RESET();run_silent(&r);b.e[0].kind=6;b.e[0].f.hp=3;b.eN=2;b.e[1]=b.e[0];b.e[1].f.hp=100;
    take_relic(&r,I_TheSpecimen);poison_target(&b,0,5);enemies_begin(&b);
    CHECK(!b.e[0].alive&&b.e[0].tickLoss==3&&b.e[1].f.hp==95&&b.e[1].poison==4);
    RESET();run_silent(&r);b.drawN=1;b.draw[0]=G_STRIKE;
    b.hand[b.handN++]=G_GRAND_FINALE;CHECK(!play_card(&b,0,0));
    PLAY(G_ACROBATICS);CHECK(b.pick==PICK_DISCARD);CHECK(choose_card(&b,1));
    CHECK(play_card(&b,0,0)&&b.e[0].f.hp==50);
    RESET();run_silent(&r);r.potions[0]=P_PoisonPotion;r.potions[1]=P_CunningPotion;r.thirdPotion=P_GhostInAJar;
    CHECK(drink(&b,0,0)&&drink(&b,1,0)&&drink(&b,2,0));
    CHECK(b.intangible==1&&b.handN==3&&b.hand[0]==upgraded(G_SHIV)&&b.e[0].poison==6);
}
