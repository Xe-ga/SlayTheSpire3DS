// Stock generation, prices, atomic purchases, one-use purge and refill.
{
    Shop shop;
    for(int trial=0;trial<300;trial++){
        run_new(&r);shop_open(&r,&shop);
        int sales=0;
        for(int i=0;i<7;i++){
            Offer a=shop.stock[i];int id=a.id;
            CHECK(!a.sold&&a.type==GOODS_CARD&&a.price>0);
            if(i<5){CHECK(id<CARD_COUNT&&CARDS[id].type==i/2&&CARDS[id].rarity<R_STARTER);}
            else {CHECK(id>=C_APOTHEOSIS&&CARDS[id].rarity==i-4&&!a.sale);}
            int base=(int[]){50,75,150}[CARDS[id].rarity];
            CHECK(a.price>=base*(i<5?90:108)/(a.sale?200:100)&&a.price<=base*(i<5?110:132)/(a.sale?200:100));
            for(int j=0;j<i;j++)CHECK(shop.stock[j].id!=id);
            sales+=a.sale;
        }
        CHECK(sales==1&&shop.stock[13].price==75);
        for(int i=7;i<10;i++){
            Offer a=shop.stock[i];CHECK(a.type==GOODS_RELIC&&a.id>0&&a.id<I_END);
            CHECK(i==9?RELICS[a.id].rarity==R_SHOP:RELICS[a.id].rarity<=R_RARE);
            for(int j=7;j<i;j++)CHECK(a.id!=shop.stock[j].id);
        }
        for(int i=10;i<13;i++){Offer a=shop.stock[i];CHECK(a.type==GOODS_POTION&&a.id>0&&a.id<P_END&&a.price>=48&&a.price<=105);}
    }
    run_new(&r);shop_open(&r,&shop);r.gold=0;
    CHECK(!purchase(&r,&shop,0,-1)&&!shop.stock[0].sold&&r.deckN==10);
    r.gold=1000;CHECK(purchase(&r,&shop,13,1)&&r.purges==1&&r.gold==925&&r.deckN==9);
    CHECK(!purchase(&r,&shop,13,1)&&r.gold==925);
    shop_open(&r,&shop);CHECK(price_of(&r,shop.stock[13])==100);
    take_relic(&r,I_Courier);CHECK(price_of(&r,shop.stock[13])==80);
    take_relic(&r,I_MembershipCard);CHECK(price_of(&r,shop.stock[13])==50);
    take_relic(&r,I_SmilingMask);CHECK(price_of(&r,shop.stock[13])==50);
    take_relic(&r,I_MoltenEgg2);take_relic(&r,I_CeramicFish);
    int price=price_of(&r,shop.stock[0]),id=shop.stock[0].id;
    CHECK(purchase(&r,&shop,0,-1)&&!shop.stock[0].sold&&shop.stock[0].id!=id&&r.deck[9]==upgraded(id)&&r.gold==934-price);
    take_relic(&r,I_PotionBelt);CHECK(slots(&r)==5);
    for(int i=0;i<5;i++)*slot(&r,i)=P_FirePotion;
    CHECK(!purchase(&r,&shop,10,-1));
    CHECK(purchase(&r,&shop,10,4)&&!shop.stock[10].sold);
    r.deck[3]=upgraded(C_APOTHEOSIS);r.bottled[0]=1;r.count[I_PenNib]=9;
    Run copy;CHECK(save_run(&r)&&load_saved_run(&copy)&&!memcmp(&copy,&r,sizeof r));
    run_new(&r);
    for(int i=0;i<3;i++){int id=relic_of_tier(&r,R_BOSS);CHECK(RELICS[id].rarity==R_BOSS&&r.spent[id]);}
    memset(r.spent,1,sizeof r.spent);CHECK(gen_relic_reward(&r)==I_Circlet);
    run_new(&r);take_relic(&r,I_BlackBlood);CHECK(r.relicN==1&&r.relics[0]==I_BlackBlood);
    take_relic(&r,I_QuestionCard);int options[4];CHECK(reward_cards(&r,ROOM_BOSS,options)==4);
    take_relic(&r,I_BustedCrown);CHECK(reward_cards(&r,ROOM_NORMAL,options)==2);
    for(int i=1;i<P_END;i++){
        RESET();r.potions[0]=i;b.hand[b.handN++]=C_STRIKE;b.disc[b.discN++]=C_DEFEND;
        if(i==P_FairyPotion){CHECK(!drink(&b,0,0));take_player_damage(&b,100);CHECK(b.p.hp==24&&!r.potions[0]);continue;}
        if(i==P_Eclipse){CHECK(!drink(&b,0,0));exhaust_card(&b,C_STRIKE);}
        CHECK(drink(&b,0,0));if(i!=P_EntropicBrew)CHECK(!r.potions[0]);
        int guard=0;while(b.pick){CHECK(++guard<20&&choose_card(&b,0));}
    }
    RESET();take_relic(&r,I_SacredBark);r.potions[0]=P_FirePotion;
    CHECK(!drink(&b,0,1)&&drink(&b,0,0)&&b.e[0].f.hp==60);
    r.potions[0]=P_SmokeBomb;b.room=ROOM_BOSS;CHECK(!drink(&b,0,0));
    RESET();r.potions[0]=P_DuplicationPotion;CHECK(drink(&b,0,0));PLAY(C_STRIKE);CHECK(b.e[0].f.hp==88&&b.discN==1);
    RESET();r.potions[0]=P_SteroidPotion;CHECK(drink(&b,0,0)&&b.p.str==5);enemies_begin(&b);CHECK(!b.p.str);
    RESET();take_relic(&r,I_Akabeko);take_relic(&r,I_PenNib);r.count[I_PenNib]=9;
    battle_start(&b,&r,ROOM_NORMAL);b.e[0]=(Enemy){.f={100,100},.alive=true,.kind=9};
    PLAY(C_STRIKE);CHECK(b.e[0].f.hp==72);PLAY(C_STRIKE);CHECK(b.e[0].f.hp==66);
    RESET();take_relic(&r,I_ChampionsBelt);PLAY(C_BASH);CHECK(b.e[0].f.weak==1);
    RESET();take_relic(&r,I_TungstenRod);take_player_damage(&b,1);CHECK(b.p.hp==80);
    RESET();b.hand[b.handN++]=C_STRIKE;PLAY(C_APOTHEOSIS);CHECK(b.hand[0]==upgraded(C_STRIKE));
    for(int i=C_APOTHEOSIS;i<G_A_THOUSAND_CUTS;i++)for(int j=0;j<2;j++){
        RESET();b.hand[b.handN++]=C_STRIKE;b.draw[b.drawN++]=C_DEFEND;b.draw[b.drawN++]=C_STRIKE;
        PLAY(i+j*UPGRADE);int guard=0;while(b.pick){CHECK(++guard<20&&choose_card(&b,0));}
        CHECK(b.handN<=10&&b.energy>=0);
    }
}

