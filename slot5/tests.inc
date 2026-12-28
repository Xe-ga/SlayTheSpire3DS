{
    int list[5],count=roster(list);
    CHECK(!slot5_present()&&count==1);
    choose_hero(4);CHECK(!selectedSilent);
    slot5_install();
    CHECK(roster(list)==2&&list[1]==4);
    for(int group=0;group<2;group++){
        archivePotions=group;int total=0;
        for(archiveGroup=0;archiveGroup<archive_groups();archiveGroup++){
            int entries=archive_count();
            CHECK(entries>0&&entries<=5*archive_cols(entries));total+=entries;
        }
        CHECK(total==(group?P_END-1:I_DimensionalCoin+I_END-I_OldLocket));
    }
    archiveGroup=archiveIndex=0;archivePotions=false;
    journal.plays[0]=journal.plays[1]=1;journal.level[0]=1;
    CHECK(roster(list)==5&&list[4]==4);
    useSeed=true;CHECK(roster(list)==4);useSeed=false;
    variant=1;CHECK(roster(list)==4);variant=0;
    for(int size=1;size<=MAX_HAND;size++){
        int hits=0;
        for(int k=0;k<size;k++){
            CHECK(slot5_center(k,size)==(abs(2*k-size+1)<2));
            hits+=slot5_center(k,size);
        }
        CHECK(hits==(size%2?1:2)&&!slot5_center(-1,size)&&!slot5_center(size,size));
    }
    st=ST_TITLE;openingFrame=INTRO_DONE;seenHints=ALL_HINTS;change_menu(HERO_PICK);
    touchPosition tap={portrait_x(5,4),65};
    menu_update(KEY_TOUCH,tap);CHECK(selectedSilent==4&&!level_cap());
    menu_update(KEY_R,tap);CHECK(selectedSilent==0);
    menu_update(KEY_L,tap);CHECK(selectedSilent==4);
    menu_update(KEY_Y,tap);CHECK(deckOpen&&libraryHero==6&&browserN==77);
    for(int k=0;k<S5_N;k++)CHECK(browserIds[k]==S5_FIRST+k&&library_locked(browserIds[k])==(hermit_tier(browserIds[k],false)>0));
    browser_update(KEY_R,tap);CHECK(libraryHero==0);
    browser_update(KEY_L,tap);CHECK(libraryHero==6);
    browser_update(KEY_B,tap);CHECK(!deckOpen);
    bool covered[S5_END]={0};
    for(int h=0;h<7;h++){
        library_page(h);
        for(int k=0;k<browserN;k++){
            CHECK(browserIds[k]>=0&&browserIds[k]<S5_END&&!covered[browserIds[k]]);
            covered[browserIds[k]]=true;
        }
    }
    for(int k=0;k<S5_END;k++)CHECK(covered[k]);
    parent=MODES;change_menu(HERO_PICK);
    menu_update(KEY_A,tap);CHECK(st==ST_EVENT&&slot5_run(&run)&&!run.variant&&eventId==NEOW);
    CHECK(neowPhase==NEOW_HELLO&&giftCount==2&&!run.hUnlock);
    actTime=0;event_update(KEY_A,tap);CHECK(neowPhase==NEOW_GIFTS);
    enter_map();
    {
        int nc=0,nr=0;
        for(int j=S5_FIRST;j<S5_END;j++)nc+=hermit_tier(j,false)>0;
        for(int j=I_OldLocket;j<I_END;j++)nr+=hermit_tier(j,true)>0;
        CHECK(nc==9&&nr==6);
        unsigned ironXp=journal.points[0],ironRuns=journal.plays[0];
        for(int j=1;j<=5;j++){
            bool relic=!(j&1);
            for(int k=0;k<3;k++){
                int id=hermitUnlocks[j-1][k];
                CHECK(relic?!pool_relic(&run,id):!pool_card(&run,id)&&!pool_card(&run,upgraded(id)));
            }
            Run result=run;result.floor=16;result.act=3;result.difficulty=j-1;
            hermit.points=trackSteps[j]-1;log_result(&result,true);
            CHECK(unlockedPack==j&&hermit.level==j&&hermit.plays==j&&hero_stats(4)->wins==j);
            CHECK(journal.details[0].hero==4&&journal.points[0]==ironXp&&journal.plays[0]==ironRuns);
            CHECK((journal.blessings&16)&&journal.level[0]==1);
            progress_snapshot(&run);CHECK(run.hUnlock==j);
            for(int k=0;k<3;k++){
                int id=hermitUnlocks[j-1][k];
                CHECK(relic?pool_relic(&run,id):pool_card(&run,id)&&pool_card(&run,upgraded(id)));
            }
        }
        CHECK(level_cap()==5&&starting_max(4,14)==71);
    }
    CHECK(run.hp==75&&run.deckN==10&&run.relics[0]==I_OldLocket);
    CHECK(color_first(&run)==S5_FIRST&&color_end(&run)==S5_END);
    for(int k=0;k<10;k++)CHECK(slot5_card(DECK_OF(&run)[k]));
    Run base={0};run_new(&base);
    CHECK(!slot5_run(&base)&&!pool_card(&base,H_Defend_Hermit));
    CHECK(!strcmp(card_def(H_Snapshot)->name,"Выстрел навскидку"));
    CHECK(run.gold==99&&DECK_OF(&run)[8]==H_Snapshot&&DECK_OF(&run)[9]==H_Covet);
    start_battle(ROOM_NORMAL);
    CHECK(bt.handN==6&&bt.hand[5]==H_MementoCard);
    int dead=0,played=0;
    for(int k=S5_FIRST;k<S5_END;k++){
        if(slot5_bonus(k))dead++;
        for(int up=0;up<2;up++){
            if(is_curse(k)&&up)continue;
            int id=up?upgraded(k):k;
            CHECK(slot5_card(id)&&!pool_card(&base,id));
            CHECK(pool_card(&run,id)==!is_curse(id));
            for(int lang=0;lang<2;lang++){
                uiLang=lang;slot5_language(lang!=0);
                char desc[320];describe_card(NULL,id,0,desc,sizeof desc);
                CHECK(*desc&&!strstr(desc,"!M!")&&!strstr(desc,"!B!")&&!strstr(desc,"!D!")&&!strstr(desc,"SecondMagic"));
                CHECK(!strstr(desc,"[E]")&&!strstr(desc,"bronze:"));
                CardText pane={0};printed_text(&pane,NULL,id,0);
                for(int s=1;s<pane.count;s++)CHECK(pane.span[s-1].end<=pane.span[s].begin);
                if(k==H_Snapshot&&up)CHECK(pane.count==2&&pane.span[0].begin<pane.span[1].begin);
                tl_result size=fit_text(pane.s,pane.span,pane.count,0,0,(tl_box){173,72,11,16,2,0,TL_LEFT},WHITE,false);
                CHECK(size.glyphs>0);
                Gloss tips[32];
                int tipsN=card_terms(id,tips), power=hermit_card_power(id);
                int made=generated_card(NULL,id);
                if(k==H_ImpendingDoom)CHECK(tipsN==1&&tips[0].icon==HM_POW_snipe);
                if(k==H_Midnight)CHECK(made==H_ImpendingDoom);
                if(k==H_Manifest)CHECK(made==K_DECAY);
                if(k==H_Misfire)CHECK(made==K_CLUMSY);
                if(k==H_SprayPray)CHECK(made==K_DOUBT);
                if(k==H_HighCaliber){
                    CHECK(made==H_Strike_Hermit+(2+up)*UPGRADE);
                    char title[96];card_title(made,title,sizeof title);
                    CHECK(strstr(title,up?"+3":"+2")&&card_damage(NULL,made,0)==12+3*up);
                }
                if(k==H_Dissolve){
                    CHECK(power==POW_blur&&tipsN==3&&tips[0].icon==POW_blur);
                    CHECK(tips[1].icon==SHIELD&&tips[2].icon==FIRE0);
                    CHECK(!strcmp(tips[0].term,lang?"Blur":"Неуловимость"));
                    CHECK(lang||strstr(desc,"Неуловимости"));
                }
                if(power){
                    bool found=false;
                    for(int j=0;j<tipsN;j++)if(tips[j].icon==power&&tips[j].term&&*tips[j].term&&tips[j].help&&*tips[j].help)found=true;
                    CHECK(found);
                }
                if(k==H_Feint||k==H_Horror||k==H_NoHoldsBarred||k==H_Brawl||k==H_PistolWhip)
                    CHECK(tipsN>0&&tips[0].icon==HM_POW_bruise);
            }
            uiLang=0;slot5_language(false);
            s5_setup(id);
            if(k==H_ImpendingDoom){
                CHECK(!play_card(&bt,1,0));
                int hp=bt.p.hp;end_hand(&bt);
                CHECK(bt.p.hp==hp-13&&bt.e[2].f.hp==67);continue;
            }
            CHECK(play_card(&bt,1,0));played++;
            for(int step=0;step<20&&(pending_strikes(&bt)||bt.pick);step++){
                if(bt.pick)CHECK(choose_card(&bt,0));
                else advance_strike(&bt);
            }
            CHECK(!bt.pick&&!pending_strikes(&bt)&&bt.cardsThisTurn>=1);
        }
    }
    CHECK(dead==11&&played==151);
    s5_setup(H_Snapshot);bt.e[0].f.block=3;
    CHECK(play_card(&bt,1,0)&&bt.e[0].f.hp==77&&bt.p.block==3);
    s5_setup(H_Snapshot);bt.hand[0]=H_Snapshot;
    CHECK(play_card(&bt,0,0)&&bt.p.block==0&&bt.e[0].f.hp==74);
    s5_setup(H_Headshot);bt.hDouble=1;bt.hCombo=1;
    CHECK(play_card(&bt,1,0)&&bt.e[0].f.hp==59&&bt.handN==3&&!bt.hDouble);
    s5_setup(H_TrackingShot);bt.paced=true;
    CHECK(play_card(&bt,1,0)&&bt.aim&&pending_strikes(&bt));
    advance_strike(&bt);CHECK(bt.e[0].f.hp==76);
    advance_strike(&bt);CHECK(!pending_strikes(&bt)&&bt.e[0].f.hp==72);
    s5_setup(H_Covet);bt.hand[0]=H_MementoCard;bt.aimBlock=4;
    CHECK(play_card(&bt,1,0)&&bt.pick==PICK_HERM_DISCARD&&bt.drawN==4);
    CHECK(choose_card(&bt,0)&&bt.handN==2&&bt.hand[1]==H_Quickdraw&&bt.burntN==1&&bt.p.block==4);
    s5_setup(H_Malice);bt.hand[0]=K_INJURY;
    CHECK(play_card(&bt,1,1)&&choose_card(&bt,0));
    for(int i=0;i<3;i++)CHECK(bt.e[i].f.hp==64);
    s5_setup(H_BodyArmor);CHECK(play_card(&bt,1,0)&&choose_card(&bt,1)&&bt.p.block==10);
    s5_setup(H_Feint);CHECK(play_card(&bt,1,0));
    CHECK(bt.e[2].s5Mark==card_def(H_Feint)->magic);
    CHECK(card_damage(&bt,H_Strike_Hermit,2)==6+bt.e[2].s5Mark);
    s5_setup(H_HeroicBravado);CHECK(play_card(&bt,1,0)&&bt.ward==1);
    int hp=bt.p.hp;
    init_enemy(&bt,bt.e,5,0);bt.e[0].move=0;bt.e[0].f.str=9;
    bt.p.block=60;enemy_step(&bt,0,0);CHECK(bt.ward==1&&bt.p.hp==hp);
    bt.p.block=0;bt.e[0].move=0;
    enemyIndex=hitIndex=actionMove=0;enemyPhase=WINDUP;phaseTime=1;
    advance_turn();
    CHECK(!bt.ward&&bt.p.hp==hp-2&&ruggedImpact&&damage[0]==2);
    bt.e[0].move=0;hitIndex=actionMove=0;enemyPhase=WINDUP;phaseTime=1;
    advance_turn();
    CHECK(!ruggedImpact&&damage[0]>2);
    for(int i=1;i<=3;i++){
        int id=C_SEARING_BLOW+i*UPGRADE;
        char title[96],suffix[12];card_title(id,title,sizeof title);
        snprintf(suffix,sizeof suffix,"+%d",i);
        CHECK(strstr(title,suffix)&&card_damage(NULL,id,0)==12+i*(7+i)/2);
    }
    s5_setup(H_TakeCover+UPGRADE);bt.energy=2;
    int preview=generated_card(&bt,H_TakeCover+UPGRADE);
    CHECK(LEVEL(preview)==3&&card_block(NULL,preview)==14&&card_cost(&bt,preview)==0);
    CHECK(play_card(&bt,1,0)&&bt.hand[2]==preview);
    s5_setup(H_HighCaliber);CHECK(play_card(&bt,1,0));
    CHECK(card_damage(&bt,bt.hand[2],1)==12);
    s5_setup(H_TakeCover);bt.energy=0;
    bt.handN=1;bt.hand[0]=H_TakeCover;
    CHECK(first_playable(&bt)<0&&play_card(&bt,0,0)&&card_cost(&bt,bt.hand[0])==0);
    s5_setup(H_DeadOrAlive);bt.e[0].f.hp=12;int gold=run.gold;
    CHECK(play_card(&bt,1,0)&&!bt.e[0].alive&&run.gold==gold+15);
    s5_setup(H_Cheat);DRAW_OF(&bt)[3]=H_Headshot;
    CHECK(play_card(&bt,1,0)&&choose_card(&bt,0));
    CHECK(bt.e[0].f.hp+bt.e[1].f.hp+bt.e[2].f.hp==226);
    s5_setup(H_MementoCard);
    CHECK(play_card(&bt,1,0)&&bt.p.vuln==1&&bt.e[1].f.vuln==1&&!bt.burntN);
    for(int i=I_OldLocket;i<I_END;i++){
        CHECK(!pool_relic(&base,i)&&pool_relic(&run,i));
        CHECK(*relic_name(i)&&*relic_desc(i));
        CHECK(relic_art(i)==HM_ITEM_Momento+i-I_OldLocket);
    }
    int seen=0;
    for(int i=0;i<700;i++){
        int potion=roll_potion(&run);
        if(potion>=P_Tonic)seen|=1<<(potion-P_Tonic);
        CHECK(roll_potion(&base)<P_Tonic);
    }
    CHECK(seen==7);
    s5_setup(H_Covet);*slot(&run,0)=P_Tonic;
    CHECK(drink(&bt,0,0)&&bt.ward==1);
    *slot(&run,0)=P_BlackBile;
    CHECK(!drink(&bt,0,-1)&&drink(&bt,0,1)&&bt.e[1].s5Mark==6);
    *slot(&run,0)=P_Eclipse;CHECK(!drink(&bt,0,0));
    exhaust_card(&bt,H_Roughhouse);CHECK(drink(&bt,0,0)&&bt.pick==PICK_HERM_VOID);
    CHECK(choose_card(&bt,0)&&!bt.burntN&&card_cost(&bt,bt.hand[3])==0);
    take_relic(&run,I_RedScarf);take_relic(&run,I_Horseshoe);
    s5_setup(H_MementoCard);CHECK(play_card(&bt,1,0)&&!bt.p.vuln&&bt.p.block==9);
    take_relic(&run,I_BlackPowder);s5_setup(H_Snapshot);
    CHECK(play_card(&bt,1,0)&&bt.e[0].f.hp==72&&bt.e[1].f.hp==78);
    take_relic(&run,I_PetGhost);s5_setup(H_Covet);
    hp=bt.p.hp;take_player_damage(&bt,500);CHECK(bt.p.hp==hp&&bt.hGhost);
    take_relic(&run,I_BartenderGlass);s5_setup(H_Covet);
    for(int k=0;k<2;k++){*slot(&run,0)=P_Tonic;CHECK(drink(&bt,0,0)&&*slot(&run,0));}
    *slot(&run,0)=P_Tonic;CHECK(!drink(&bt,0,0)&&bt.ward==2);
    take_relic(&run,I_ClaspedLocket);
    CHECK(run.deckN==12&&!has_relic(&run,I_OldLocket)&&has_relic(&run,I_ClaspedLocket));
    s5_setup(H_Snapshot);bt.hLocket=0;bt.burntN=0;
    DRAW_OF(&bt)[3]=K_INJURY;draw_cards(&bt,1);
    CHECK(bt.burntN==1&&bt.handN==5&&bt.drawN==1);
    slot5_start(&run);
    for(int j=0;j<50;j++){
        int rewards[3];gen_card_reward(&run,j%2?ROOM_NORMAL:ROOM_BOSS,rewards);
        for(int k=0;k<3;k++)CHECK(!hermit_tier(rewards[k],false)&&slot5_card(rewards[k])&&card_def(rewards[k])->rarity<R_STARTER);
        Shop testShop;shop_open(&run,&testShop);
        for(int k=0;k<5;k++)CHECK(!hermit_tier(testShop.stock[k].id,false));
        for(int k=7;k<10;k++)CHECK(!hermit_tier(testShop.stock[k].id,true));
        for(int k=0;k<5;k++)CHECK(!testShop.stock[k].sold&&slot5_card(testShop.stock[k].id)&&card_def(testShop.stock[k].id)->type==k/2);
    }
    // The same artwork must survive an actual play, not only the glossary.
    {
        const int effects[]={H_Feint,H_PistolWhip,H_Horror,H_NoHoldsBarred,H_Brawl};
        for(unsigned int i=0;i<sizeof effects/sizeof effects[0];i++){
            int k=effects[i];s5_setup(k);CHECK(play_card(&bt,1,0));
            Condition list[64];int n=conditions(NULL,list);
            if(k==H_NoHoldsBarred||k==H_Brawl){
                int seen=0;for(int j=0;j<n;j++)seen+=list[j].icon==hermit_card_power(k);
                CHECK(seen==1);
                if(k==H_Brawl)continue;
            }
            for(int target=0;target<3;target++){
                n=conditions(&bt.e[target],list);int marks=0,horror=0;
                for(int j=0;j<n;j++){
                    if(list[j].icon==HM_POW_bruise){marks++;CHECK(list[j].value==bt.e[target].s5Mark);}
                    if(list[j].icon==HM_POW_horror)horror++;
                }
                CHECK(marks==(k!=H_PistolWhip||target==0));
                CHECK(horror==(k==H_Horror));
            }
        }
    }
    stock_books();
    for(int k=0;k<20;k++){
        CHECK(slot5_card(books[k])&&!hermit_tier(BASE(books[k]),false));
        for(int j=0;j<k;j++)CHECK(BASE(books[j])!=BASE(books[k]));
    }
    // A fresh normal run after an Act I boss gets the full offer, including a swap.
    st=ST_TITLE;variant=0;useSeed=resume=false;change_menu(HERO_PICK);choose_hero(4);
    menu_update(KEY_X,tap);CHECK(chosenLevel==1);
    menu_update(KEY_A,tap);actTime=0;
    CHECK(st==ST_EVENT&&eventId==NEOW&&giftCount==4&&gifts[3]==NW_SWAP);
    CHECK(run.hUnlock==5&&run.difficulty==1&&run.variant==0);
    neow_take(3);CHECK(!has_relic(&run,I_OldLocket)&&run.relicN>0);
    // Former forced practice saves must not stay stuck in that mode.
    slot5_start(&run);run.variant=2;run.floor=1;heldRun=false;st=ST_TITLE;
    pendingRewards=(PendingRewards){0};continue_run();
    CHECK(st==ST_MAP&&run.variant==0&&run.hUnlock==5);
    st=ST_TITLE;historyTab=1;profileHero=0;
    records_input(KEY_TOUCH,(touchPosition){211,168});CHECK(profileHero==4);
    records_input(KEY_DDOWN,tap);CHECK(profileHero==0);
}
