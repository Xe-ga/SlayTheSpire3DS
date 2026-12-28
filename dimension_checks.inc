// Runs only in the headless ARM harness. Never opens system storage.
{
    DimMotion m={0};
    CHECK(!dim_slider(&m,1)&&!dim_slider(&m,.28f));
    CHECK(!dim_slider(&m,0)&&!dim_slider(&m,.03f)&&dim_slider(&m,.75f));
    CHECK(!dim_slider(&m,.9f));
    m=(DimMotion){0};
    for(int t=0;t<=400;t+=40){CHECK(!dim_tilt(&m,0,0,512,t));}
    CHECK(m.stable&&!dim_tilt(&m,400,0,370,440));
    CHECK(!dim_tilt(&m,0,0,512,480));
    for(int t=520;t<920;t+=40){CHECK(!dim_tilt(&m,362,0,362,t));}
    CHECK(dim_tilt(&m,362,0,362,920));
    unsigned char data[20]={0,79,0,0,44,1};
    CHECK(dim_balance(data,20)==300&&dim_balance(data,19)<0);
    data[4]++;CHECK(dim_balance(data,20)<0);
    Run r={0};int offers[4]={0};
    for(unsigned i=0;i<30000;i++){
        r.dimReward=r.dimFlags=0;
        if(dim_offer(&r,i)){offers[r.dimReward]++;CHECK(!dim_offer(&r,0));}
    }
    CHECK(offers[1]==100&&offers[2]==100&&offers[3]==100);
    r.variant=1;r.dimReward=0;CHECK(!dim_offer(&r,0));
    r.dimFlags=DIM_PENDING;r.coinBefore=9;
    CHECK(dim_settle(&r,-1)<0&&dim_settle(&r,7)<0&&dim_settle(&r,8)==1);
    CHECK(dim_settle(&r,8)<0&&r.dimFlags==DIM_PAID);
    r.dimFlags=DIM_PENDING;r.coinBefore=9;CHECK(!dim_settle(&r,9)&&!r.dimFlags);
    selectedSilent=0;variant=2;useSeed=true;customRules=0;seedValue=0x3D3D3D03u;new_run();
    for(int i=I_DimensionalCoin;i<I_END;i++){
        CHECK(has_relic(&run,i)==(i<=I_DimensionalRest)&&!pool_relic(&run,i));
    }
    CHECK(run.relicN==4&&run.variant==2&&run.dimReward);
    bool included[CARD_TOTAL]={0};
    for(int h=0;h<6;h++){
        library_page(h);
        for(int i=0;i<browserN;i++){CHECK(!included[browserIds[i]]);included[browserIds[i]]=true;}
    }
    for(int i=0;i<CARD_TOTAL;i++){CHECK(included[i]);}
    begin_shop();saved=true;coinBalance=3;coinFailed=false;
    int before=run.gold;
    touchPosition tapCoin={302,119};
    reward_update(KEY_TOUCH,tapCoin);CHECK(coinFocus&&coinConfirm);
    reward_update(KEY_TOUCH,tapCoin);CHECK(coinConfirm&&run.gold==before);
    reward_update(KEY_TOUCH,(touchPosition){235,220});CHECK(coinConfirm);
    reward_update(KEY_TOUCH,(touchPosition){74,172});
    CHECK(!coinConfirm&&coinBalance==3&&run.gold==before);
    reward_update(KEY_A,tapCoin);CHECK(coinConfirm);
    reward_update(KEY_B,tapCoin);CHECK(!coinConfirm&&run.gold==before);
    reward_update(KEY_A,tapCoin);reward_update(KEY_A,tapCoin);
    CHECK(coinFailed&&run.gold==before&&!run.coinBefore&&!(run.dimFlags&DIM_PENDING));
    coinFocus=false;cursor=13;reward_update(KEY_DRIGHT,tapCoin);CHECK(coinFocus);
    // A read can also span multiple frames. No job fields are valid yet.
    coinBalance=-1;coinBusy=true;coinJob.expected=0;coinJob.balance=3;
    CHECK(!coin_complete(0x09401BFE)&&coinBusy&&coinBalance==-1);
    CHECK(coin_complete(0)&&!coinBusy&&coin_available());
    run.dimFlags=DIM_PENDING;run.coinBefore=3;coinBusy=true;coinJob.expected=3;
    coinJob.attempted=false;coinJob.balance=-1;
    CHECK(!coin_complete(0x09401BFE)&&coinBusy&&run.coinBefore==3);
    CHECK(run.dimFlags==DIM_PENDING&&run.gold==before&&!coin_available());
    coinJob.attempted=true;coinJob.balance=2;
    CHECK(!coin_complete(0x09401BFE)&&coinBusy&&coinBalance==3);
    CHECK(coin_complete(0)&&!coinBusy&&coinBalance==2&&run.dimFlags==DIM_PAID);
    CHECK(!coin_complete(0)&&run.gold==before+25&&!coin_available());
    // Simulate reloading the room's pre-entry snapshot.
    run.gold=before;begin_shop();CHECK(run.gold==before+25&&!coin_available());
    leave_rewards();map_update(KEY_B,tapCoin);CHECK(st==ST_REWARD&&shop&&run.gold==before+25&&!coin_available());
    dim_clear_room(&run);CHECK(run.dimReward&&!run.dimFlags);
    begin_shop();coinBusy=true;coinJob.expected=0;coinJob.balance=2;coinJob.attempted=false;
    CHECK(coin_complete(0)&&coin_available()&&run.gold==before+25);
    coinBalance=0;CHECK(!coin_available());
    coinBalance=2;saved=false;CHECK(!coin_available());saved=true;
    archivePotions=false;archiveCache=-1;
    memset(journal.seenRelics,0,sizeof journal.seenRelics);CHECK(archive_groups()==7);
    discover(journal.seenRelics,I_DimensionalRest);archiveGroup=7;
    CHECK(archive_groups()==8&&archive_count()==1&&archiveIds[0]==I_DimensionalRest);
}