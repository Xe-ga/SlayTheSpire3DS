// Reward choices survive inspection, cancellation and inventory changes.
enum MarketPage { LIST, CARDS_PICK, STORE, SWAP, BOSS_ITEMS };
static enum MarketPage page;
static int lootN,cursor,pickN,swapIndex,bossItems[3],drafts[5][REWARD_SLOTS],draftN[5];
static bool bossLoot,skipBoss,combatLoot,chestLoot;
static enum LootTitle lootTitle;
static int relicChoice,remaining,returnPage;
static bool *replaced;
static void relic_followup(int id);
static Offer loot[LOOT_MAX];
static const char *sceneTitle;
static char feedback[96];
static void compare_draw(int id);
static void reset_page(enum MarketPage next,const char *title){
    unclaimed=skipBoss=combatLoot=chestLoot=false;lootTitle=LOOT_WIN;
    returnPage=mode=0;st=ST_REWARD;shop=next==STORE;page=next;sceneTitle=title;
    cursor=rewardSel=lootN=0;feedback[0]=0;rewardCompare=bossLoot=false;
}
static void give(int type,int id){
    if(id>=0&&lootN<LOOT_MAX)loot[lootN++]=(Offer){.type=type,.id=id};
}
static void battle_cards(RoomType type,int group){
    draftN[group]=reward_cards(&run,type,drafts[group]);
    give(GOODS_PICK,group);
}
static void offer_cards(RoomType type,int group){
    draftN[group]=roll_cards(&run,type,drafts[group],false);
    give(GOODS_PICK,group);
}
static bool ambushGold,ambushRelic;
static int elite_reward(void){
    if(!daily_has(&run,MOD_HUNTER))return gen_relic_reward(&run);
    int roll=rand()%100+10;
    return relic_of_tier(&run,roll<50?R_COMMON:roll<83?R_UNCOMMON:R_RARE);
}
static void begin_loot(RoomType type){
    reset_page(LIST,type==ROOM_BOSS?"Босс побеждён":type==ROOM_ELITE?"Элита побеждена":"Победа");
    bossLoot=type==ROOM_BOSS;
    combatLoot=!bossLoot;
    if(type==ROOM_ELITE)lootTitle=fire_battle?LOOT_EMERALD:LOOT_ELITE;
    if(type==ROOM_ELITE&&fire_battle&&!bt.escaped)sceneTitle="Получен изумрудный ключ";
    if(bt.escaped){enter_map();return;}
    if(type==ROOM_WAR){
        give(GOODS_RELIC,relic_of_tier(&run,R_RARE));
        rewardGold=run.difficulty>=13?25:50;
    }else if(type==ROOM_ARENA){
        give(GOODS_RELIC,relic_of_tier(&run,R_RARE));
        give(GOODS_RELIC,relic_of_tier(&run,R_UNCOMMON));
        rewardGold=100;
    }else if(type==ROOM_SPHERE){
        give(GOODS_RELIC,relic_of_tier(&run,R_RARE));
        rewardGold=run.variant==1?rand()%51:45+rand()%11;
    }else{
        int base=bossLoot?95:type==ROOM_FUNGI?20:
            type==ROOM_ELITE||type==ROOM_AMBUSH||type==ROOM_BANDITS?25:10;
        rewardGold=run.variant==1&&type>=ROOM_BANDITS?rand()%(base+6):base+rand()%11;
        if(bossLoot&&run.difficulty>=13)rewardGold=(rewardGold*3+2)/4;
        if(type==ROOM_AMBUSH&&ambushGold)rewardGold+=30;
    }
    if(daily_has(&run,MOD_MIDAS))rewardGold*=3;
    if(has_relic(&run,I_GoldenIdol))rewardGold=rewardGold*5/4;
    if(rewardGold&&!has_relic(&run,I_Ectoplasm))give(GOODS_GOLD,rewardGold);
    if(type==ROOM_AMBUSH&&ambushRelic)give(GOODS_RELIC,gen_relic_reward(&run));
    if(type==ROOM_FUNGI)give(GOODS_RELIC,has_relic(&run,I_OddMushroom)?I_Circlet:I_OddMushroom);
    if(type==ROOM_BANDITS)give(GOODS_RELIC,has_relic(&run,I_RedMask)?I_Circlet:I_RedMask);
    if(type==ROOM_ELITE){
        give(GOODS_RELIC,elite_reward());
        if(has_relic(&run,I_BlackStar))give(GOODS_RELIC,elite_reward());
    }
    if(potion_roll(&run,rand()%100))give(GOODS_POTION,roll_potion(&run));
    srand(mix(run.seed^run.route^(run.floor*0x32acu)));
    if(type==ROOM_NORMAL&&daily_has(&run,MOD_VINTAGE)){
        give(GOODS_RELIC,gen_relic_reward(&run));
        return;
    }
    battle_cards(type,0);
    if(type==ROOM_NORMAL&&has_relic(&run,I_PrayerWheel))battle_cards(type,1);
}
static void chest_loot(void){
    reset_page(LIST,"Сокровищница");
    chestLoot=true;lootTitle=chestRelic<0?LOOT_SAPPHIRE:LOOT_CHEST;
    if(chestGold&&!has_relic(&run,I_Ectoplasm))give(GOODS_GOLD,chestGold);
    give(GOODS_RELIC,chestRelic);
    if(chestRelic<0)sceneTitle="Получен синий ключ";
    if(has_relic(&run,I_Matryoshka)&&run.count[I_Matryoshka]<2){
        run.count[I_Matryoshka]++;give(GOODS_RELIC,gen_relic_reward(&run));
    }
    if((run.dimFlags&DIM_CHEST)&&run.dimReward>=1&&run.dimReward<=3)
        give(GOODS_RELIC,I_DimensionalCoin+run.dimReward-1);
    if(!lootN)enter_map();
}
static unsigned pointTick,speechTick;
static int buyLine=-1;
static unsigned replyDelay;
static void thank_customer(void){
    buyLine=(buyLine+1)%5;speechTick=tick;
    replyDelay=cardMotion?duration(45):0;
}
static unsigned obtainedAt;
static int obtainedId=-1;
static void obtain_fx(int id){
    if(!cardMotion)return;
    obtainedAt=tick;obtainedId=id;sound(S_OBTAIN);
}
static void draw_obtained(void){
    if(!cardMotion||obtainedId<0||tick-obtainedAt>=duration(43))return;
    float t=(tick-obtainedAt)/(float)duration(43),q=t*t,scale=1-.77f*q;
    // On an event page keep the card over the illustration until it clears
    // the first line of prose, then arc into the deck counter.
    float x=st==ST_EVENT?81+204*clamp((t-.67f)*3.04f,0,1):191+94*q;
    float y=164-149*q-49*sinf(3.14159f*t);
    for(int j=1;j<=10;j++){
        float s=clamp(t-j*.012f,0,1),u=s*s;
        float trailX=st==ST_EVENT?73+204*clamp((s-.67f)*3.04f,0,1):183+94*u;
        paint(FX_exhaust_smallBlur,trailX,154-149*u-49*sinf(3.14159f*s),17,19,0,j<4?0xffefad:0xff9332,(1-j*.085f)*clamp(t*9,0,1)*(softFx?.4f:1));
    }
    for(int j=0;j<6;j++){
        float a=j*1.047f+t;
        paint(FX_glowSpark2,x+cosf(a)*42*scale-6,y+49*sinf(a)*scale-6,12,12,0,AMBER,1-t);
    }
    scene_depth(-1.2f*sinf(t*3.141593f));
    draw_face(obtainedId,card_def(obtainedId)->cost,x-32*scale,y-44*scale,64*scale,88*scale,.1f*t,clamp(4*(1-t),0,1));
    scene_depth(0);
}
#include "coin_io.inc"
static void begin_shop(void){
    coin_open();
    sound(S_HELLO);pointTick=speechTick=tick;buyLine=-1;replyDelay=0;
    reset_page(STORE,"Торговец");
    shop_open(&run,&merchant);
}
// Reopening the map must not reroll the stock, replay Meal Ticket or reset a sale.
static bool snapshot_shop(PendingRewards *m,bool onRug){
    *m=(PendingRewards){.tag=STORE_TAG,.onRug=onRug,.shopCursor=onRug&&(unsigned)cursor<14?cursor:0};
    for(int i=0;i<14;i++){
        Offer o=merchant.stock[i];
        m->stockId[i]=o.id;m->prices[i]=o.price;
        if(o.sold)m->soldMask|=1u<<i;
        if(o.sale)m->saleMask|=1u<<i;
    }
    return valid_rewards(&run,m);
}
static void reopen_shop(void){
    const PendingRewards *m=&pendingRewards;
    if(!unclaimed||m->tag!=STORE_TAG||!valid_rewards(&run,m))return;
    reset_page(STORE,"Торговец");
    for(int i=0;i<14;i++)merchant.stock[i]=(Offer){
        .type=stock_type(i),.id=m->stockId[i],.price=m->prices[i],
        .sold=(m->soldMask>>i)&1,.sale=(m->saleMask>>i)&1};
    cursor=m->shopCursor;
    pointTick=speechTick=tick;buyLine=-1;replyDelay=0;
    coinFocus=coinConfirm=false;
    if(!(run.dimFlags&DIM_PAID)&&!coinBusy)coin_open();
    if(m->onRug)sound(S_RUG_OPEN);
    else {shop=false;st=ST_MERCHANT;}
    pendingRewards=(PendingRewards){0};
}
// Multi-step acquisitions return to the same store or resume the room.
enum { BACK_MAP=1, BACK_SHOP, BACK_WIN, BACK_LIST };
static void complete_act(void){
    if(run.act==2){enter_act(&run,3);strcpy(msg,"Акт III    /    Запределье");}
    else{enter_city(&run);strcpy(msg,"Акт II    /    Город");}
    enter_map();act_begin();
}
static void resume_room(void){
    int where=returnPage;returnPage=0;deckOpen=false;
    if(where==BACK_WIN){complete_act();return;}
    if(where==BACK_SHOP){if(buyLine>=0)speechTick=tick;page=STORE;shop=true;cursor=relicChoice==I_DollysMirror||relicChoice==I_Cauldron||relicChoice==I_Orrery?9:7;sceneTitle="Торговец";return;}
    if(where==BACK_LIST)return;
    exit_choice();
}
static bool selectable(int i){
    if((unsigned)i>=run.deckN)return false;
    if(relicChoice==I_DollysMirror)return true;
    if(bottled(&run,i)||(replaced&&replaced[i]))return false;
    if(relicChoice>=I_BottledFlame&&relicChoice<=I_BottledTornado)
        return card_def(DECK_OF(&run)[i])->type==relicChoice-I_BottledFlame;
    return relicChoice!=I_EmptyCage||run.deckN>1;
}
static void relic_followup(int id){
    int where=shop?BACK_SHOP:st!=ST_REWARD?BACK_MAP:page==BOSS_ITEMS?BACK_WIN:BACK_LIST;
    if(id==I_CallingBell){
        reset_page(LIST,relic_name(id));returnPage=where;relicChoice=id;
        for(int tier=R_COMMON;tier<=R_RARE;tier++)give(GOODS_RELIC,bell_relic(&run,tier));
        if(run.deckN&&DECK_OF(&run)[run.deckN-1]==K_CURSE_OF_THE_BELL)obtain_fx(K_CURSE_OF_THE_BELL);
        sound(S_BELL);
        return;
    }
    if(id==I_Orrery||id==I_Cauldron||id==I_TinyHouse){
        reset_page(LIST,relic_name(id));returnPage=where;relicChoice=id;
        if(id==I_Orrery)for(int j=0;j<5;j++)offer_cards(ROOM_NORMAL,j);
        else if(id==I_Cauldron)for(int j=0;j<5;j++)give(GOODS_POTION,roll_potion(&run));
        else{give(GOODS_POTION,roll_potion(&run));offer_cards(ROOM_NORMAL,0);}
        return;
    }
    int kind=id==I_DollysMirror?COPY_CARD:id==I_EmptyCage?CAGE:id==I_Astrolabe?ASTRO:
        id>=I_BottledFlame&&id<=I_BottledTornado?BOTTLE:-1;
    if(kind<0)return;
    returnPage=where;relicChoice=id;remaining=kind==CAGE?2:kind==ASTRO?3:1;
    free(replaced);replaced=calloc(run.deckN,sizeof *replaced);
    if(!replaced){returnPage=0;return;}
    for(int i=0;i<run.deckN;i++)if(selectable(i)){open_browser(kind);deckIndex=i;return;}
    returnPage=0;
}
static void merchant_update(u32 k,touchPosition p){
    bool top=(k&KEY_A)||((k&KEY_TOUCH)&&in(p,47,84,226,58));
    bool bottom=(k&KEY_B)||((k&KEY_TOUCH)&&in(p,47,157,226,50));
    if(bottom){enter_map();return;}
    if(top){
        reset_page(STORE,"Торговец");sound(S_RUG_OPEN);pointTick=speechTick=tick;buyLine=-1;replyDelay=0;
    }
}
static void merchant_draw(bool top){
    if(top){
        room_rear(false);if(run.act<2)torch_light(132,0);
        actor(6,(run.silent||slot5_run(&run))?72:75,179,run.silent?75:96,run.silent?72:73,0);
        art(MERCHANT_OBJECTS,193,140,176,80);
#ifndef UI_TEST
        if(!bonesOn||!rig_draw(RIG_MERCHANT,0,rig_idle(RIG_MERCHANT),-1,283,185,54,69,1))
#endif
        sprite(TRADER,285,187,76,71);
        room_front();header();
        unsigned age=tick-pointTick,phase=age%960;
        if(phase<215){
            float y=56+1.6f*sinf(tick*.045f);
            float a=clamp(fminf((phase+1)/12.f,(215-phase)/18.f),0,1);
            speech(226,y+14,age<960?"Привет!":scene_line(13+(age/960-1+run.floor)%16),a);
        }
    }else{
        center(160,28,21,AMBER,"Торговец");
        center(160,56,14,WHITE,"Золото   %d",run.gold);
        button(47,84,226,54,"A   Посмотреть товары",true);
        keyed_button(47,157,226,46,'B',"Карта",false);
    }
}
static bool can_revisit_loot(void){
    return (combatLoot||chestLoot)&&!shop&&!bossLoot&&!returnPage;
}
static bool snapshot_loot(PendingRewards *m){
    if(!can_revisit_loot()||(page!=LIST&&page!=CARDS_PICK)||!lootN||lootN>LOOT_MAX)return false;
    *m=(PendingRewards){.tag=LOOT_TAG,.title=lootTitle,.count=lootN};
    int first=-1;
    for(int j=0;j<lootN;j++){
        Offer a=loot[j];
        m->type[j]=a.type;m->id[j]=a.id;
        if(a.sold)m->sold|=1u<<j;
        else if(first<0)first=j;
        if(a.type==GOODS_PICK){
            if((unsigned)a.id>=LOOT_GROUPS||draftN[a.id]<1||draftN[a.id]>REWARD_SLOTS)return false;
            m->sizes[a.id]=draftN[a.id];
            memcpy(m->cards[a.id],drafts[a.id],draftN[a.id]*sizeof(int));
        }
    }
    if(first<0)return false;
    m->focus=(unsigned)cursor<lootN&&!loot[cursor].sold?cursor:first;
    m->cardPage=page==CARDS_PICK;
    m->selection=m->cardPage?rewardSel:0;
    return valid_rewards(&run,m);
}
static void reopen_loot(void){
    // Restore exactly what was offered, including a partially inspected card group.
    if(!unclaimed||st!=ST_MAP||!valid_rewards(&run,&pendingRewards))return;
    static const char *const title[]={"Победа","Элита побеждена","Получен изумрудный ключ","Сокровищница","Получен синий ключ"};
    PendingRewards m=pendingRewards;
    reset_page(LIST,title[m.title]);
    lootTitle=m.title;chestLoot=lootTitle>=LOOT_CHEST;combatLoot=!chestLoot;
    lootN=m.count;cursor=m.focus;
    for(int j=0;j<lootN;j++){
        loot[j]=(Offer){.type=m.type[j],.id=m.id[j],.sold=!!(m.sold&(1u<<j))};
        if(loot[j].type==GOODS_PICK){
            int g=m.id[j];draftN[g]=m.sizes[g];
            memcpy(drafts[g],m.cards[g],sizeof m.cards[g]);
        }
    }
    if(m.cardPage){
        int g=m.id[cursor];pickN=m.sizes[g];rewardSel=m.selection;
        memcpy(reward,m.cards[g],sizeof reward);page=CARDS_PICK;
    }
    pendingRewards=(PendingRewards){0};
}
static void leave_rewards(void){
    if(shop&&page==STORE){sound(S_RUG_CLOSE);enter_map();return;}
    if(returnPage){resume_room();return;}
    if(page==BOSS_ITEMS){skipBoss=true;return;}
    if(!bossLoot){exit_choice();return;}
    page=BOSS_ITEMS;cursor=0;feedback[0]=0;sceneTitle="Реликвия босса";
    for(int i=0;i<3;i++){
        bossItems[i]=relic_of_tier(&run,R_BOSS);
        if(bossItems[i]<0){complete_act();return;}
    }
}
static void reject(const char*s){ui_print(feedback,sizeof feedback,"%s",s);sound(S_REJECT);}
static void collect(void){
    sound(S_CARD);feedback[0]=0;page=LIST;rewardCompare=false;
    loot[cursor].sold=true;
    for(int i=1;i<=lootN;i++)if(!loot[(cursor+i)%lootN].sold){cursor=(cursor+i)%lootN;return;}
    cursor=lootN;
}
static void accept_offer(int replacement){
    Offer a=shop?merchant.stock[cursor]:loot[cursor];
    if(a.sold){reject("Уже забрали");return;}
    if(shop&&run.gold<price_of(&run,a)){reject("Не хватает золота");return;}
    if(a.type==GOODS_POTION){
        if(has_relic(&run,I_Sozu)){reject("Содзу не позволяет брать зелья");return;}
        if(replacement<0)replacement=empty_slot(&run);
        if(replacement<0){swapIndex=0;page=SWAP;return;}
    }
    if(a.type==GOODS_PURGE){
        if(run.deckN<=1){reject("Последнюю карту удалить нельзя");return;}
        open_browser(PURGE);return;
    }
    if(shop){
        int paid=price_of(&run,a);
        if(!purchase(&run,&merchant,cursor,replacement)){reject("Нет места");return;}
        gainSpent+=paid;thank_customer();
        if(a.type==GOODS_CARD)obtain_fx(egg(&run,a.id));
        page=STORE;sound(S_GOLD);sound(S_LAUGH);strcpy(feedback,"Покупка совершена");
        if(a.type==GOODS_RELIC)relic_followup(a.id);
        return;
    }
    if(a.type==GOODS_PICK){
        pickN=draftN[a.id];memcpy(reward,drafts[a.id],sizeof reward);
        rewardSel=0;page=CARDS_PICK;return;
    }
    if(a.type==GOODS_GOLD)gain_gold(&run,a.id);
    if(a.type==GOODS_POTION)*slot(&run,replacement)=a.id;
    if(a.type==GOODS_RELIC)take_relic(&run,a.id);
    collect();
    if(a.type==GOODS_RELIC)relic_followup(a.id);
}
static int offer_count(void){
    if(page==STORE)return 14;
    if(page==SWAP)return slots(&run);
    if(page==CARDS_PICK)return pickN;
    if(page==BOSS_ITEMS)return 3;
    return lootN+1;
}
// The rug has one long shelf and three independent groups beneath it.
static int shop_at(touchPosition p){
    if(p.py>=204)return p.px<94?14:p.px<205?15:16;
    if(p.py<93)return (int)clamp(((int)p.px-14)/56,0,4);
    if(p.px<119)return p.px<66?5:6;
    if(p.px>=227)return 13;
    return (p.py<145?7:10)+(p.px-119)/36;
}
static int shelf_next(int i,u32 k){
    static const unsigned char up[]={5,6,10,12,13,0,1,2,2,3,7,8,9,4};
    static const unsigned char down[]={5,6,7,9,13,0,1,10,11,12,2,2,3,4};
    if(k&KEY_DUP)return up[i];
    if(k&KEY_DDOWN)return down[i];
    // Traverse all items, including the short lower row.
    return (i+((k&KEY_DLEFT)?13:1))%14;
}
#include "coin_shop.inc"
static int loot_step(void){return lootN>5?200/lootN:40;}
static void reward_update(u32 k,touchPosition p){
    if(page==LIST&&mode==2){map_items(k,p);return;}
    if(page==LIST&&((k&KEY_X)||((k&KEY_TOUCH)&&in(p,224,200,95,39)))){
        open_items();return;
    }
    if(page==LIST&&(k&KEY_TOUCH)&&in(p,1,200,95,39)){open_browser(MASTER);return;}
    if(skipBoss){
        if((k&KEY_B)||((k&KEY_TOUCH)&&in(p,6,135,148,46)))skipBoss=false;
        else if((k&KEY_A)||((k&KEY_TOUCH)&&in(p,166,135,148,46))){
            skipBoss=false;complete_act();
        }
        return;
    }
    if(page==STORE&&!rewardCompare&&coin_input(k,p))return;
    bool tap=k&KEY_TOUCH,accept=k&KEY_A;
    int n=offer_count(),*selected=page==SWAP?&swapIndex:page==CARDS_PICK?&rewardSel:&cursor;
    bool cardPage=page==CARDS_PICK||(page==STORE&&cursor<7&&!merchant.stock[cursor].sold);
    if((page==CARDS_PICK||page==LIST||page==STORE)&&(k&(KEY_L|KEY_SELECT))){open_browser(MASTER);return;}
    if(page==CARDS_PICK&&tap&&p.py<29&&p.px<102){
        open_browser(MASTER);return;
    }
    if(page==CARDS_PICK&&tap&&p.py<29&&p.px>=193){rewardCompare=!rewardCompare;return;}
    if(cardPage&&(k&KEY_Y)){rewardCompare=!rewardCompare;return;}
    if(rewardCompare){if(k&(KEY_B|KEY_TOUCH|KEY_A|KEY_X))rewardCompare=false;return;}
    bool quickMap=page==CARDS_PICK&&can_revisit_loot();
    if(quickMap&&((k&KEY_R)||(tap&&in(p,99,192,99,48)))){leave_rewards();return;}
    if(k&KEY_B){
        feedback[0]=0;
        if(page==CARDS_PICK||page==SWAP)page=shop?STORE:LIST;
        else leave_rewards();
        return;
    }
    int d=(k&KEY_DLEFT)?-1:(k&KEY_DRIGHT)?1:0;
    if(k&KEY_DUP)d=-1;
    if(k&KEY_DDOWN)d=1;
    if(d){
        *selected=page==STORE?shelf_next(cursor,k):(*selected+n+d)%n;pointTick=tick;feedback[0]=0;sound(S_HOVER);
    }
    if(page==CARDS_PICK&&has_relic(&run,I_SingingBowl)&&((k&KEY_X)||(tap&&p.py<29&&p.px>=102&&p.px<193))){
        run.maxhp+=2;heal_run(&run,2);collect();return;
    }
    if(tap){
        int next=-1;
        if(page==STORE){
            next=shop_at(p);
            if(next==14){leave_rewards();return;}
            if(next==15){rewardCompare=cardPage;return;}
            if(next==16)accept=true;
        }else if(page==LIST){
            if(p.py>=200){if(in(p,97,200,126,39))leave_rewards();return;}
            next=p.py/loot_step();
            if(next>=lootN)return;
        }else if(p.py>=192){
            if(p.px<(quickMap?99:150)){
                if(page==BOSS_ITEMS)leave_rewards();else page=shop?STORE:LIST;
                return;
            }
            accept=true;
        }else if(page==CARDS_PICK&&p.py<29)return;
        else if(page==SWAP){if(in(p,11,28,298,32*n))next=(p.py-28)/32;}
        else if(page==BOSS_ITEMS){
            for(int i=0;i<3;i++)if(in(p,(int[]){120,36,204}[i],i?104:42,80,78))next=i;
        }else next=p.px*n/320;
        if(next>=0&&next<n){
            // Let the player inspect every occupied slot, including the preselected one.
            pointTick=tick;accept=page!=SWAP&&*selected==next;*selected=next;feedback[0]=0;sound(S_HOVER);
        }
    }
    if(!accept)return;
    if(page==LIST&&cursor==lootN){leave_rewards();return;}
    if(page==BOSS_ITEMS){
        int id=bossItems[cursor];take_relic(&run,id);relic_followup(id);
        if(!returnPage)complete_act();
        return;
    }
    if(page==CARDS_PICK){
        if(!acquire_card(&run,reward[rewardSel])){reject("Колода заполнена");return;}
        obtain_fx(reward[rewardSel]);collect();return;
    }
    accept_offer(page==SWAP?swapIndex:-1);
}
static Offer current_offer(void){
    if(page==CARDS_PICK)return (Offer){.type=GOODS_CARD,.id=reward[rewardSel]};
    if(page==BOSS_ITEMS)return (Offer){.type=GOODS_RELIC,.id=bossItems[cursor]};
    if(shop)return merchant.stock[cursor];
    if(cursor==lootN)return (Offer){.type=-1};
    return loot[cursor];
}
static int icon_of(Offer a){
    switch(a.type){
    case GOODS_RELIC:return relic_art(a.id);
    case GOODS_GOLD:return GOLD;
    case GOODS_POTION:return bottle_art(a.id);
    default:return DECK;
    }
}
static const char *label_of(Offer a){
    switch(a.type){
    case GOODS_RELIC:return relic_name(a.id);
    case GOODS_POTION:return hm_potion_name(a.id);
    case GOODS_GOLD:return "Золото";
    case GOODS_PURGE:return "Удаление карты";
    case GOODS_PICK:return "Добавить карту в колоду";
    default:return "Продолжить";
    }
}
static const tl_box swapTitle={301,21,10,17,1,1,TL_LEFT};
static const tl_box swapEffect={301,51,9,14,1,5,TL_LEFT};
static const tl_box swapLabel={231,18,9,15,1,1,TL_CENTER};
static void reward_details(void){
    Offer a=current_offer();
    if(a.type==GOODS_CARD)a.id=egg(&run,a.id);
    if(rewardCompare&&a.type==GOODS_CARD){compare_draw(a.id);return;}
    if(page==CARDS_PICK){glossary_draw(a.id);return;}
    backdrop(scene_bg());scene_depth(0);box(0,0,400,240,0x090e19,.56);header();
    if(page==STORE&&coinFocus){coin_details();return;}
    if(page==SWAP){
        for(int i=0;i<2;i++){
            int id=i?a.id:*potion_slot(swapIndex),y=49+93*i;
            panel(7,y,386,89);
            u32 sign=i?0x8bffaf:0xff9087;
            paint(GLOW,12,y+13,64,64,0,sign,.23f);
            art(bottle_art(id),20,y+25,48,48);
            box(37,y+15,14,3,sign,1);
            if(i)box(43,y+10,3,13,sign,1);
            fit_text(hm_potion_name(id),NULL,0,78,y+8,swapTitle,i?0x8bffaf:0xffaa92,true);
            fit_text(hm_potion_desc(id),NULL,0,78,y+31,swapEffect,WHITE,true);
        }
        return;
    }
    if(shop){
#ifndef UI_TEST
        if(!bonesOn||!rig_draw(RIG_MERCHANT,0,rig_idle(RIG_MERCHANT),-1,345,80,47,60,1))
#endif
        sprite(TRADER,347,82,66,62);
    }
    unsigned age=tick-speechTick,phase=age%1800;
    bool reply=buyLine>=0&&age>=replyDelay&&age-replyDelay<180;
    if(reply)phase=age-replyDelay;
    if(shop&&(reply||(age>=1800&&phase<180))){
        const char *line=scene_line(reply?8+buyLine:13+(age/1800+run.floor)%16);
        float opacity=clamp(fminf((phase+5)/10.f,(180-phase)/15.f),0,1);
        dialog_bubble(226,24,line,opacity,SHOP_TALK);
    }else if(!shop||buyLine<0||age>=replyDelay)center(200,47,17,AMBER,"%s",sceneTitle);
    panel(10,73,380,158);
    if(a.sold||a.type<0){
        center(200,120,20,WHITE,a.sold?(shop?"Продано":"Получено"):"Дальше");
        center(200,157,14,ICE,shop?"Можно выбрать другой товар":bossLoot?"Выберите реликвию босса":"Вернуться к карте");
        return;
    }
    if(a.type==GOODS_CARD){
        int id=a.id;char name[96];card_title(id,name,sizeof name);
        card_face(NULL,id,21,84,98,132,0);
        float size=18;while(size>11&&measure(name,size,false)>235)size--;
        lines(130,87,size,LEVEL(id)?0xb1ff77:AMBER,0,name,true);
        text(130,110,.45,ICE,0,"%s  /  %s  /  %s",card_type(id),tier_name(card_def(id)->rarity),owner_name(id));
        effect_text(NULL,id,0,130,132,245,60);
        art(PAD_Y,285,201,16,16);center(339,202,12,ICE,"Улучшение");
    }else{
        paint(GLOW,12,98,104,101,0,0xffc054,.55);
        sprite(a.type==GOODS_PURGE?SHOP_PURGE:icon_of(a),64,183,70,83);
        fit_text(label_of(a),NULL,0,115,89,(tl_box){256,28,11,18,1,2,TL_LEFT},AMBER,true);
        int rarity=a.type==GOODS_RELIC?RELICS[a.id].rarity:a.type==GOODS_POTION?POTIONS[a.id].rarity:-1;
        if(rarity>=0)text(115,119,.45,tier_color(rarity),0,"%s",tier_name(rarity));
        const char *desc=a.type==GOODS_POTION?hm_potion_desc(a.id):
            a.type==GOODS_PURGE?"Уберите одну карту из колоды. Один раз за визит.":
            a.type==GOODS_PICK?"Посмотрите карты и выберите одну. Можно вернуться к списку наград.":"Потратьте у торговца на пути к вершине.";
        tl_box info={257,58,10,15,1,5,TL_LEFT};
        if(a.type==GOODS_RELIC)relic_info(a.id,115,137,info);
        else fit_text(desc,NULL,0,115,137,info,WHITE,true);
        if(a.type==GOODS_GOLD)center(64,193,17,AMBER,"+%d",a.id);
    }
    if(*feedback)fit_text(feedback,NULL,0,119,198,(tl_box){162,26,10,13,1,2,TL_LEFT},0xffbb88,true);
    else if(shop){
        int price=price_of(&run,a);art(GOLD,126,198,19,19);
        char priceText[96];ui_print(priceText,sizeof priceText,"%d  %s",price,a.sale?" Скидка 50%":"");
        fit_text(priceText,NULL,0,149,199,(tl_box){131,20,10,14,1,1,TL_LEFT},price<=run.gold?AMBER:0xff8072,true);
    }
}
static void reward_draw_top(void){reward_details();draw_obtained();}
static void store_draw(void){
    art(scene_bg(),-40,-36,400,300);
    box(0,0,320,240,0x08060b,.7f);
    // Keep the stitched seam, the paper tag and a strip of floor visible.
    paint(RUG,9,7,310,199,0,0x050308,.82f);
    art(RUG,6,2,310,199);
    int fingerX=0,fingerY=0;
    for(int i=0;i<14;i++){
        Offer a=merchant.stock[i];
        bool selected=!coinFocus&&cursor==i,card=i<7,large=card||i==13;
        int x=i<5?42+i*56:i<7?39+(i-5)*53:i==13?265:137+(i-7)%3*36;
        int y=i<5?41:large?140:i<10?114:160;
        int w=card?49:large?45:21,h=card?66:large?63:21;
        if(selected){
            paint(GLOW,x-w*.88f,y-h*.74f,w*1.76f,h*1.48f,0,0x72fff8,.95f);
            if(!a.sold){w+=3;h+=4;fingerX=x;fingerY=y-h/2+(large?4:-9);}
            if(card)card_focus(x-w/2,y-h/2,w,h,ICE);
            else if(large)reticle(x,y,w-4,h-10,0x9bfff2);
            else reticle(x,y-1,21,15,0x9bfff2);
        }
        if(a.sold){
            if(selected)center(x,y-6,10,WHITE,"Куплено");
            continue;
        }
        if(card)card_face(NULL,egg(&run,a.id),x-w/2,y-h/2,w,h,0);
        else sprite(i==13?SHOP_PURGE:icon_of(a),x,y+h/2,w,h);
        if(a.sale)art(SHOP_SALE,x+3,y+10,25,22);
        int price=price_of(&run,a);
        int py=i<5?78:large?177:y+12;
        int dx=price>=100?15:12;
        art(GOLD,x-dx,py,12,12);
        center(x+6,py-1,12,run.gold>=price?0xffdc74:0xff8270,"%d",price);
    }
    unsigned age=tick-pointTick;
    if(!coinFocus&&fingerX&&age<38){
        float lift=1-clamp(fminf(age/9.f,(38-age)/12.f),0,1);
        float y=fingerY+17-lift*lift*(fingerY+18);
        float width=fmaxf(34,(fingerY+26)*.34f);
        float height=width*(202.f/68);
        art(SHOP_HAND,fingerX-width*.43f,y-height,width,height);
    }
    box(0,203,320,37,0x070e18,.78f);
    if(has_relic(&run,I_DimensionalCoin))coin_charm();
    if(coinFocus){
        if(coinConfirm){coin_prompt();return;}
        button(1,204,107,35,"B  Назад",false);
        button(166,204,153,35,"A  Обменять",coin_available());
        return;
    }
    keyed_button(1,204,92,35,'B',"Карта",false);
    if(cursor<7&&!merchant.stock[cursor].sold)button(94,204,110,35,"Y   Сравнить",false);
    Offer a=merchant.stock[cursor];
    button(205,204,114,35,a.sold?"Куплено":"A   Купить",!a.sold&&price_of(&run,a)<=run.gold);
}
static void reward_draw_bot(void){
    if(page==LIST&&mode==2){details();return;}
    if(skipBoss){
        panel(4,53,312,139);
        fit_text(PATCH_TEXT.skip,NULL,0,14,83,(tl_box){292,41,12,17,1,2,TL_CENTER},AMBER,true);
        button(6,135,148,46,"B   Назад",true);
        button(166,135,148,46,"A   Пропустить",false);
        return;
    }
    if(page==STORE){store_draw();return;}
    if(page==LIST){
        for(int i=0;i<lootN;i++){
            int step=loot_step(),y=i*step;Offer a=loot[i];
            char line[112];
            if(a.type==GOODS_GOLD)ui_print(line,sizeof line,"Получить %d золота",a.id);
            else ui_print(line,sizeof line,"%s",label_of(a));
            paint(UI_REWARD,11,y+1,298,step-2,0,a.sold?0x343845:i==cursor?0x46afbb:0x364f60,1);
            fit_text(a.sold?"Получено":line,NULL,0,63,y+step/2-9,(tl_box){226,20,11,16,1,1,TL_LEFT},i==cursor?AMBER:WHITE,true);
            art(icon_of(a),32,y+step/2-12,24,24);
            if(a.sold)box(11,y+5,298,step-10,0x101c29,.58);
        }
        keyed_button(1,200,95,39,'L',"Колода",false);
        if(can_revisit_loot())keyed_button(97,200,126,39,'B',"Карта",cursor==lootN);
        else button(97,200,126,39,"B   Дальше",cursor==lootN);
        button(224,200,95,39,"X  Вещи",false);return;
    }
    if(page==SWAP){
        center(160,4,16,AMBER,"Какое зелье заменить?");
        for(int i=0;i<slots(&run);i++){
            int id=*slot(&run,i);
            button(11,28+i*32,298,32,"",i==swapIndex);
            fit_text(hm_potion_name(id),NULL,0,59,36+i*32,swapLabel,WHITE,true);
            art(bottle_art(id),32,32+i*32,23,23);
        }
    }else if(page==BOSS_ITEMS){
        box(0,0,320,192,0x060918,.72f);
        paint(GLOW,6,-42,308,273,0,0x118675,.8f);
        for(int j=0;j<12;j++){
            float t=(tick%7200)*.039f+j*2.14f;
            float a=.4f+.32f*sinf(t);
            paint(FX_glowSpark2,6+j*26,39+(j*53)%133+4*cosf(t),10,12,0,0xe2beff,a);
        }
        art(WIDE_RIBBON,6,0,308,52);
        tl_box title={205,22,10,16,1,1,TL_CENTER};
        const char *prompt="Выберите одну реликвию";
        tl_result line=fit_text(prompt,NULL,0,0,0,title,0x263744,false);
        fit_text(prompt,NULL,0,58,20-line.height/2,title,0x263744,true);
        for(int i=0;i<3;i++){
            int x=(int[]){160,76,244}[i],y=i?135:75;
            if(i==cursor)paint(GLOW,x-47,y-45,94,90,0,0xffd044,1);
            sprite(relic_art(bossItems[i]),x,y+25,51,51);
            const char*name=relic_name(bossItems[i]);
            fit_text(name,NULL,0,x-56,y+26,(tl_box){112,31,9,14,1,2,TL_CENTER},i==cursor?AMBER:WHITE,true);
        }
    }else{
        keyed_button(1,0,101,30,'L',"Колода",false);
        if(has_relic(&run,I_SingingBowl)){
            art(PAD_X,108,7,16,16);
            art(HEART,129,7,16,16);center(163,7,14,WHITE,"+2");
        }
        keyed_button(193,0,126,30,'Y',rewardCompare?"Подробнее":"Улучшение",rewardCompare);
        for(int i=0;i<pickN;i++){
            int x=(2*i+1)*160/pickN,y=i==rewardSel?35:44,w=pickN>=5?60:pickN==4?72:91;
            int id=reward[i],r=card_def(id)->rarity;
            if(i==rewardSel)card_focus(x-w/2,y,w,w*1.36f,tier_color(r));
            card_face(NULL,id,x-w/2,y,w,w*1.36f,0);
            fit_text(tier_name(r),NULL,0,x-156/pickN,166,(tl_box){312/pickN,23,8,12,1,2,TL_CENTER},tier_color(r),true);
        }
    }
    if(page==CARDS_PICK&&can_revisit_loot()){
        keyed_button(1,193,97,45,'B',"Назад",false);
        keyed_button(99,193,99,45,'R',"Карта",false);
        keyed_button(199,193,121,45,'A',"Выбрать",true);
        return;
    }
    button(6,193,141,45,page==BOSS_ITEMS?"B   Пропустить":"B   Назад",false);
    button(150,193,164,45,page==SWAP?"A   Заменить":"A   Выбрать",true);
}
