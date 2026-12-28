// Exercise the real room transitions, deck, combat and alternating save slots.
// Use a fixed, overpowered test deck to separate progression bugs from balance.
static unsigned best[17],dead[17][8];
static int route27(int f,int from){
    if(f==17)return 1;
    if(dead[f][from])return 0;
    for(int j=0;j<count_at(f);j++){
        if(f>1&&!linked(f-1,from,j))continue;
        if(node(f,j)==N_EVENT)continue; // events get their own branch suite
        if(!run.act&&f==fireFloor&&j!=fireLane)continue;
        best[f]=j;
        if(route27(f+1,j))return 1;
    }
    dead[f][from]=1;
    return 0;
}
static int through27(void){
    // Reload a real two-slot checkpoint, including the second Prayer Wheel group
    // and a deck large enough to use the extended wire representation.
    for(int big=0;big<2;big++){
        touchPosition tap={0};
        run_new(&run);run.floor=1;eventPending=campReward=false;
        if(big){
            CHECK(deck_reserve(&run,400));
            for(int i=run.deckN;i<400;i++)DECK_OF(&run)[i]=C_STRIKE;
            run.deckN=400;
        }
        reset_page(LIST,"test");combatLoot=true;give(GOODS_GOLD,23);
        battle_cards(ROOM_NORMAL,0);battle_cards(ROOM_NORMAL,1);
        int gold=run.gold;reward_update(KEY_A,tap);
        cursor=2;reward_update(KEY_A,tap);reward_update(KEY_DRIGHT,tap);
        int expected=reward[1];reward_update(KEY_R,tap);
        CHECK(st==ST_MAP&&saved&&unclaimed&&pendingRewards.sold==1&&pendingRewards.focus==2);
        memset(loot,0,sizeof loot);memset(drafts,0,sizeof drafts);
        pendingRewards=(PendingRewards){0};deck_release(&run);heldRun=unclaimed=false;
        CHECK(load_checkpoint(&run,&pendingRewards)&&run.gold==gold+23);
        st=ST_TITLE;continue_run();CHECK(st==ST_MAP&&unclaimed);
        map_update(KEY_B,tap);CHECK(page==CARDS_PICK&&st==ST_REWARD&&rewardSel==1&&reward[1]==expected&&loot[0].sold);
        reward_update(KEY_A,tap);CHECK(loot[2].sold&&run.gold==gold+23);
        reward_update(KEY_B,tap);CHECK(st==ST_MAP&&unclaimed&&pendingRewards.sold==5&&saved);
        PendingRewards broken=pendingRewards;broken.sizes[0]=255;CHECK(!valid_rewards(&run,&broken));
        broken=pendingRewards;broken.id[1]=3;CHECK(!valid_rewards(&run,&broken));
        run.resumeLane=mapSel+1;CHECK(save_run(&run));deck_release(&run);
        CHECK(load_checkpoint(&run,&pendingRewards)&&!pendingRewards.tag&&run.resumeLane);
        deck_release(&run);clear_run();pendingRewards=(PendingRewards){0};unclaimed=false;
    }
    {
        touchPosition tap={0};
        run_new(&run);run.floor=1;run.gold=500;begin_shop();
        cursor=2;reward_update(KEY_A,tap);CHECK(merchant.stock[2].sold);
        int coins=run.gold;Shop before=merchant;
        reward_update(KEY_B,tap);CHECK(st==ST_MAP&&unclaimed&&saved);
        PendingRewards invalid=pendingRewards;invalid.shopCursor=14;CHECK(!valid_rewards(&run,&invalid));
        invalid=pendingRewards;invalid.stockId[7]=I_END;CHECK(!valid_rewards(&run,&invalid));
        merchant=(Shop){0};pendingRewards=(PendingRewards){0};deck_release(&run);heldRun=unclaimed=false;
        CHECK(load_checkpoint(&run,&pendingRewards)&&pendingRewards.tag==STORE_TAG);
        st=ST_TITLE;continue_run();CHECK(st==ST_MAP&&unclaimed);
        map_update(KEY_B,tap);CHECK(shop&&st==ST_REWARD&&cursor==2&&merchant.stock[2].sold&&run.gold==coins);
        for(int j=0;j<14;j++)CHECK(merchant.stock[j].id==before.stock[j].id&&merchant.stock[j].price==before.stock[j].price);
        reward_update(KEY_B,tap);CHECK(st==ST_MAP&&unclaimed);
        map_update(KEY_A,tap);while(stamp)map_update(0,tap);
        CHECK(!unclaimed&&!pendingRewards.tag);
        deck_release(&run);clear_run();
    }
    journal.level[0]=journal.level[1]=journal.level[2]=1;
    touchPosition p={0};
    Run copy;
    // Find a connected path including a burning elite and all three keys.
    for(unsigned seed=1;seed<=500;seed++){
        run_new(&run);run.seed=seed;run.difficulty=20;plan_act(&run);
        Run savedRun=run;bool viable=true;
        for(int a=1;a<=3;a++){
            if(a>1)enter_act(&run,a);
            generate_rooms();memset(dead,0,sizeof dead);
            if((a==1&&!fireFloor)||!route27(1,0)){viable=false;break;}
        }
        if(viable){run=savedRun;break;}
    }
    CHECK(!run.act);
    seenHints=ALL_HINTS;tempo=2;tick=133;won=false;
    begin_event(true);gifts[0]=NW_HP;
    for(int j=0;j<3;j++)event_update(KEY_A,p);
    CHECK(st==ST_MAP&&run.maxhp==88);
    for(int i=0;i<run.deckN;i++)run.deck[i]=C_SEARING_BLOW+20*UPGRADE;
    run.maxhp=run.hp=500;
    take_relic(&run,I_CursedKey);
    take_relic(&run,I_DarkstonePeriapt);
    enter_map();
    int nodes=0,loadCount=0,fights=0,bosses=0,heartTurns=0;
    for(int steps=0;steps<180&&st!=ST_OVER;steps++){
        tick+=160;
        if(st==ST_MAP){
            CHECK(saved&&load_saved_run(&copy)&&!memcmp(&copy,&run,sizeof run));
            run=copy;loadCount++;
            if(!run.floor&&run.act!=4){
                memset(dead,0,sizeof dead);CHECK(route27(1,0));
            }
            mapSel=run.act==4?0:best[run.floor+1];
            CHECK(mapSel<choiceN&&available(mapSel));
            nodes++;take_node(choice[mapSel]);
        }else if(st==ST_BATTLE){
            fights++;if(room==ROOM_BOSS)bosses++;
            if(run.secondBoss){
                CHECK(saved&&load_saved_run(&copy)&&!memcmp(&copy,&run,sizeof run));
                CHECK(copy.secondBoss!=copy.boss);
                run=copy;loadCount++;
            }
            bt.paced=false;
            for(int turn=0;turn<30&&!battle_result(&bt);turn++){
                if(bt.e[0].kind==HEART_BOSS)heartTurns++;
                for(int action=0;action<12&&!battle_result(&bt);action++){
                    int t=0;
                    while(t<bt.eN&&!targetable(bt.e+t))t++;
                    if(t==bt.eN)break;
                    int i=0;
                    while(i<bt.handN&&BASE(bt.hand[i])!=C_SEARING_BLOW)i++;
                    if(i==bt.handN||!play_card(&bt,i,t))break;
                }
                if(!battle_result(&bt))end_turn(&bt);
            }
            CHECK(battle_result(&bt)==1);after_battle();settle_battle();
            if(st==ST_SPIRE){
                CHECK(saved&&load_saved_run(&copy)&&!memcmp(&copy,&run,sizeof run));
                int pts=spire.score;
                run=copy;loadCount++;heldRun=false;continue_run();
                CHECK(st==ST_SPIRE&&spire.passage&&spire.score==pts&&floor_number(&run)==52);
                for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
                CHECK(st==ST_MAP&&run.act==4&&floor_number(&run)+1==53);
            }
        }else if(st==ST_CAMP){
            campSel=(run.seenEvents&RUBY)?0:2;
            camp_update(KEY_A,p);CHECK(campSpent);tick+=160;camp_update(KEY_A,p);
        }else if(st==ST_CHEST){
            int n=run.deckN;chest_update(KEY_A,p);
            CHECK(run.deckN==n+1&&is_curse(run.deck[n]));
            for(int j=0;j<48;j++)chest_update(0,p);
            chest_update((run.seenEvents&SAPPHIRE)?KEY_A:KEY_X,p);
        }else if(st==ST_MERCHANT){
            merchant_update(KEY_A,p);CHECK(st==ST_REWARD&&shop);
            reward_update(KEY_B,p);CHECK(st==ST_MAP&&unclaimed&&pendingRewards.tag==STORE_TAG);
        }else if(st==ST_REWARD)reward_update(skipBoss?KEY_A:KEY_B,p);
        else return __LINE__;
    }
    CHECK(nodes==52&&loadCount==54&&fights>12&&bosses==5&&heartTurns>=4);
    CHECK(st==ST_OVER&&won&&run.act==4&&(run.seenEvents&ALL_KEYS)==ALL_KEYS);
    CHECK(!load_saved_run(&copy));
    return 0;
}
#include "modes28_checks.inc"
int test(void){int rc=through27();return rc?rc:modes28_checks();}
