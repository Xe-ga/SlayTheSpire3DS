// Event tests use the actual controller, reward UI, inventory and browser.
{
    #define ROOM(id) do{run_new(&run);run.floor=8;run.gold=200;deckOpen=false;begin_event(false);eventId=(id);prepare_extra();event_options();}while(0)
    #define PICK(index) do{eventSel=index;event_update(KEY_A,p);}while(0)
    #define VERIFY(x) do{if(!(x))return 22000+__LINE__;}while(0)
    uiLang=0;
    ROOM(JOUST);PICK(0);VERIFY(roomStep==1&&optionCount==2);PICK(1);
    VERIFY(roomStep==2&&run.gold==150&&extraField==3);
    PICK(0);VERIFY(resultPage&&(run.gold==150||run.gold==400));
    VERIFY((storyField==5)==(run.gold==400));
    ROOM(SHROOMS);PICK(1);VERIFY(run.deckN==11&&run.deck[10]==K_PARASITE);
    ROOM(BEGGAR);PICK(0);VERIFY(roomStep==1&&!deckOpen);PICK(0);browser_update(KEY_B,p);
    VERIFY(!deckOpen&&run.gold==200&&!roomStep);PICK(0);PICK(0);browser_update(KEY_A,p);
    VERIFY(run.gold==125&&run.deckN==9&&resultPage);
    ROOM(CLERIC);PICK(2);VERIFY(resultPage&&storyField==3&&run.gold==200);
    ROOM(GOLD_SHRINE);PICK(2);VERIFY(storyField==3&&resultPage&&run.gold==200);
    ROOM(IDOL);PICK(1);VERIFY(resultPage&&storyField==5&&!has_relic(&run,I_GoldenIdol));
    ROOM(IDOL);run.maxhp=run.hp=77;PICK(0);PICK(1);VERIFY(resultPage&&run.maxhp==71&&run.hp==71);
    ROOM(WINDING);PICK(0);PICK(1);VERIFY(resultPage&&storyField==3&&run.deck[10]==K_WRITHE);
    ROOM(BONFIRE);acquire_card(&run,K_REGRET);PICK(0);PICK(0);deckIndex=10;browser_update(KEY_A,p);
    VERIFY(resultPage&&has_relic(&run,I_SpiritPoop)&&storyField==3);
    ROOM(SERPENT);PICK(0);VERIFY(roomStep==1&&run.gold==200);PICK(0);
    VERIFY(resultPage&&run.gold==375&&run.deck[10]==K_DOUBT);
    ROOM(TOME);PICK(1);VERIFY(resultPage&&storyField==6&&run.hp==80);
    ROOM(TOME);PICK(0);PICK(0);PICK(0);PICK(0);PICK(1);
    VERIFY(resultPage&&storyField==7&&run.hp==71&&run.relicN==1);
    ROOM(FACE_SHOP);PICK(0);PICK(0);VERIFY(run.gold==275&&run.hp==72);
    ROOM(FACE_SHOP);PICK(0);PICK(1);VERIFY(run.relicN==2&&run.relics[1]>=I_FaceOfCleric&&run.relics[1]<=I_CultistMask);
    ROOM(VAMPIRES);take_relic(&run,I_BloodVial);event_options();PICK(1);
    VERIFY(run.maxhp==80&&!has_relic(&run,I_BloodVial)&&run.deck[9]==S_BITE&&storyField==4);
    ROOM(GHOSTS);run.maxhp=run.hp=77;PICK(0);VERIFY(run.maxhp==38&&run.hp==38);
    ROOM(SKULL);for(int j=0;j<3;j++)*slot(&run,j)=P_BlockPotion;
    PICK(0);PICK(0);VERIFY(st==ST_REWARD&&page==SWAP&&run.hp==74);
    int nextPotion=loot[0].id;reward_update(KEY_A,p);reward_update(KEY_B,p);
    VERIFY(st==ST_EVENT&&run.potions[0]==nextPotion&&skullPrice[0]==7);
    PICK(1);VERIFY(run.deckN==11&&card_def(run.deck[10])->rarity==R_UNCOMMON);
    PICK(3);VERIFY(resultPage&&run.hp==62);
    ROOM(FISH);take_relic(&run,I_TungstenRod);run.hp=1;run.potions[0]=P_FairyPotion;
    event_damage(1);VERIFY(run.hp==1);event_damage(3);VERIFY(run.hp==24&&!run.potions[0]);
    take_relic(&run,I_LizardTail);event_damage(30);VERIFY(run.hp==40&&run.count[I_LizardTail]);
    take_relic(&run,I_MarkOfBloom);run.potions[0]=P_FairyPotion;event_damage(50);
    VERIFY(!run.hp&&run.potions[0]==P_FairyPotion);
    ROOM(DEAD_HERO);tries=1;finds[0]=2;finds[1]=1;finds[2]=0;extra_page(4,0);PICK(0);
    VERIFY(room==ROOM_AMBUSH&&ambushGold&&!ambushRelic);begin_loot(room);
    VERIFY(loot[0].type==GOODS_GOLD&&loot[0].id>=55&&loot[0].id<=65);
    ROOM(DEAD_HERO);tries=2;finds[2]=2;extra_page(4,0);PICK(0);begin_loot(room);
    VERIFY(!ambushGold&&ambushRelic&&loot[1].type==GOODS_RELIC);
    ROOM(AGAIN);run.gold=0;eventSel=0;prepare_extra();event_options();
    VERIFY(optionLocked[0]&&optionLocked[1]&&optionLocked[2]&&eventSel==3);
    PICK(3);VERIFY(resultPage&&run.relicN==1);
    ROOM(PORTAL);PICK(0);VERIFY(roomStep==1);PICK(0);VERIFY(st==ST_BATTLE&&room==ROOM_BOSS&&run.floor==16);
    ROOM(BLOOM);run.floor=6;event_options();PICK(2);VERIFY(run.gold==1199&&run.deckN==12);
    ROOM(BLOOM);run.floor=7;run.hp=12;event_options();PICK(2);VERIFY(run.hp==80&&run.deck[10]==K_DOUBT);
    ROOM(BLOOM);PICK(0);begin_loot(ROOM_WAR);VERIFY(loot[1].id==50);
    ROOM(BLUE_LADY);run.difficulty=15;event_options();PICK(3);VERIFY(resultPage&&run.hp==76);
    ROOM(ALCHEMY);run.difficulty=15;PICK(0);VERIFY(lootN==2);
    ROOM(FISH);run.seenEvents=ONCE_LOW|(1u<<FORGE);run.moreEvents=REPEAT_HIGH|(1u<<(NOTE-28));
    enter_act(&run,2);VERIFY((run.seenEvents&ONCE_LOW)==ONCE_LOW&&!(run.seenEvents&(1u<<FORGE)));
    VERIFY(!(run.moreEvents&REPEAT_HIGH)&&(run.moreEvents&(1u<<(NOTE-28))));
    // Build each intro and its follow-up with the 3DS font metrics and real UI packages.
    run_new(&run);run.act=2;run.floor=9;run.gold=300;run.potions[0]=P_BlockPotion;
    take_relic(&run,I_BloodVial);acquire_card(&run,K_REGRET);
    for(int id=0;id<EVENT_COUNT;id++){
        if(id==NEOW)continue;
        eventId=id;roomStep=tries=eventSel=0;idolTrap=false;prepare_extra();
        for(int lang=0;lang<LANG_COUNT;lang++){
            uiLang=lang;
            VERIFY(*event_line(-1)&&*event_line(extraField));
            for(int step=0;step<=1;step++){
                roomStep=step;idolTrap=id==IDOL&&step;
                event_options();
                VERIFY(optionCount>0&&optionCount<=4&&uiLang==lang);
                if(id==WHEEL_GAME)continue;
                for(int row=0;row<optionCount;row++){
                    if(!*options[row])return 50000+lang*1000+id*10+row;
                    tl_box limits={268,32,9,15,1,3,TL_CENTER};
                    tl_result fit=fit_text(options[row],optionStyle[row],optionStyles[row],0,0,limits,WHITE,false);
                    if(fit.consumed!=strlen(options[row]))return 90000+lang*1000+id*10+row;
                }
                if(id!=FALLING&&id!=NEST&&id!=BEGGAR&&id!=JOUST&&id!=IDOL&&id!=WINDING&&id!=SKULL&&
                   id!=FACE_SHOP&&id!=DESIGNER&&id!=STONE&&id!=TOME&&id!=NOTE&&id!=ARENA)break;
            }
        }
    }
    // Stable test cases for actual on-device layouts in five scripts.
    for(int j=0;j<5;j++){
        uiLang=(int[]){0,1,3,20,23}[j];
        ROOM(FISH);event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
        PICK(2);VERIFY(resultPage&&storyField==4&&run.deck[10]==K_REGRET);
        event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    }
    uiLang=0;run_new(&run);run.floor=3;start_battle(ROOM_NORMAL);
    intro=outro=mode=sel=0;softFx=false;swapXY=false;
    bt.handN=2;bt.energy=1;bt.hand[0]=C_BASH;bt.hand[1]=C_WOUND;
    for(int step=0;step<60;step++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    // Two idle intervals surrounding two full 1.2 second pulses. Render all
    // intervening frames as well, so the recording never manipulates the timer.
    for(int frame=0;frame<192;frame++){
        bool ready=frame>=24&&frame<168;
        bt.energy=ready?1:2;
        tick++;
        volatile Cmd *mark=out;
        screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
        int lights=0,idle=0,layers=0,passes=0;bool add=false;
        for(volatile Cmd *cmd=mark;cmd<out;cmd++){
            if(cmd->id==-3){VERIFY(!add);add=true;passes++;}
            else if(cmd->id==-4){VERIFY(add);add=false;}
            else if(add){
                VERIFY(cmd->id==TURN_LIT&&cmd->opacity<=.2f&&cmd->w>=116);
                int age=frame-24;
                if(age==60)VERIFY(fabsf(cmd->w-174)<.01f&&fabsf(cmd->opacity-.1f)<.001f);
                layers++;
            }else if(cmd->id==TURN_LIT)lights++;
            else if(cmd->id==TURN_IDLE)idle++;
        }
        VERIFY(!add&&passes==ready&&lights==ready&&idle==!ready);
        VERIFY(!ready||(layers>=1&&layers<=2));
        if(frame==96)VERIFY(layers==2);
        if(frame&1)out=mark;
    }
    bt.energy=0;bt.hand[0]=C_ANGER;swapXY=true;
    for(int step=0;step<2;step++){
        softFx=step!=0;
        if(step)bt.hand[0]=C_BASH;
        volatile Cmd *mark=out;
        tick++;battle_draw_bot();
        int face=0,buttonY=0;
        for(volatile Cmd *cmd=mark;cmd<out;cmd++){
            VERIFY(cmd->id!=-3&&cmd->id!=-4);
            face+=cmd->id==(step?TURN_LIT:TURN_IDLE);
            buttonY+=cmd->id==PAD_Y;
        }
        VERIFY(face==1&&buttonY>=1);out=mark;
    }
    softFx=swapXY=false;
    #undef ROOM
    #undef PICK
    #undef VERIFY
}
