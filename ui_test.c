#define UI_TEST
typedef unsigned u32;
typedef struct {unsigned short px,py;} touchPosition;
enum {KEY_TOUCH=1,KEY_DLEFT=2,KEY_DRIGHT=4,KEY_DUP=8,KEY_DDOWN=16,KEY_A=32,KEY_B=64,KEY_Y=128,KEY_X=256,KEY_L=512,KEY_R=1024,KEY_SELECT=2048,KEY_START=4096};
enum {KEY_CPAD_LEFT=1u<<29,KEY_CPAD_RIGHT=1u<<28,KEY_CPAD_UP=1u<<30,KEY_CPAD_DOWN=1u<<31,
      KEY_CSTICK_LEFT=1u<<25,KEY_CSTICK_RIGHT=1u<<24,KEY_CSTICK_UP=1u<<26,KEY_CSTICK_DOWN=1u<<27};
static unsigned heldKeys;
#define hidKeysHeld() heldKeys
#define C2D_Color32(r,g,b,a) 0
#ifdef CAMPAIGN_TEST
#include "source/game.h"
#include "save_memory.h"
#undef fopen
#undef fseek
#undef fread
#undef fwrite
#undef fclose
#undef ftell
#undef fflush
#undef remove
#undef rename
#undef used
#undef mkdir
#undef rewind
#else
#define save_run(r) 1
#define clear_run() ((void)0)
#endif
#ifdef ORB_DEMO
#include "source/sound.h"
#undef sound
static unsigned demoFrame;
static void sound(unsigned id){
    volatile u32*log=(volatile u32*)0x1900000;
    if(*log<256){unsigned k=++*log;log[k]=(demoFrame<<8)|id;}
}
#endif
#include "source/main.c"
#include "video_case.h"
typedef struct {int id;float x,y,w,h,a;unsigned c;float opacity;} Cmd;
static volatile Cmd *out=(Cmd*)0x200000;
void additive_blend(bool enabled){*out++=(Cmd){.id=enabled?-3:-4};}
void paint(int id,float x,float y,float w,float h,float a,unsigned c,float alpha){
    fit_bottle(id,&x,&y,&w,&h);
    *out++=(Cmd){id,x,y,w,h,a,c,alpha};
}
void art(int id,float x,float y,float w,float h){paint(id,x,y,w,h,0,0xffffff,1);}
void glyph_rot(int i,float x,float y,float k,unsigned c,float a,float alpha){paint(-10-i,x,y,32*k,36*k,a,c,alpha);}
void glyph(int i,float x,float y,float k,unsigned c){
#ifdef GROUP_HIT_TEST
    x+=testEye*testDepth;
#endif
    paint(-10-i,x,y,32*k,36*k,0,c,1);}
void box(float x,float y,float w,float h,unsigned c,float alpha){paint(-1,x,y,w,h,0,c,alpha);}
void sprite(int id,float x,float y,float w,float h){if(id>=ELIXIR0&&id<=ELIXIR38){art(id,x-w/2,y-h,w,h);return;}paint(10000+id,x,y,w,h,0,0xffffff,1);}
#define CHECK(v) if(!(v))return __LINE__
static void screen(void){art(-2,0,0,0,0);}
#ifdef CAMPAIGN_TEST
#include "campaign27.inc"
#else
#ifdef GROUP_HIT_TEST
#include "group_encounters.inc"
#endif
#ifdef SLOT5_TEST
static void s5_setup(int card){
    start_battle(ROOM_NORMAL);intro=0;
    bt.paced=false;bt.eN=3;
    for(int j=0;j<3;j++){
        init_enemy(&bt,bt.e+j,0,0);
        bt.e[j].f.hp=bt.e[j].f.maxhp=80;
    }
    bt.handN=3;bt.hand[0]=H_Strike_Hermit;bt.hand[1]=card;bt.hand[2]=H_Defend_Hermit;
    bt.energy=10;bt.p.block=0;bt.drawN=4;bt.discN=0;
    for(int j=0;j<4;j++)DRAW_OF(&bt)[j]=H_Quickdraw;
}
#endif
int test(void){
#ifdef SLOT5_TEST
    #include "slot5/tests.inc"
    return 0;
#endif
#ifdef GROUP_HIT_TEST
    #include "group_hit_checks.inc"
    return 0;
#endif
#ifdef DIM_SCENES
    run_new(&run);run.seed=17;run.floor=4;tick=109;
    for(int i=I_DimensionalCoin;i<I_OldLocket;i++){take_relic(&run,i);discover(journal.seenRelics,i);}
    begin_shop();saved=true;coinBalance=14;coinFailed=false;pointTick=0;
    for(int j=0;j<3;j++){
        coinFocus=j>0;coinConfirm=j==2;
        reward_draw_top();screen();reward_draw_bot();screen();
    }
    archivePotions=false;archiveGroup=7;
    for(int j=0;j<3;j++){archiveIndex=j;archive_draw(true);screen();archive_draw(false);screen();}
    memset(journal.seenCards,255,sizeof journal.seenCards);
    open_browser(LIBRARY);
    for(int i=4;i<6;i++){
        library_page(i);glossary_draw(browserIds[0]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    }
    return 0;
#endif
#ifdef SCENE_TEST
    {
        touchPosition p={0};
        #include "scene_checks.inc"
        return 0;
    }
#endif
#ifdef TOUR
    run_new(&run);run.seed=19;enter_city(&run);enter_map();act_begin();
    for(demoFrame=0;demoFrame<480;demoFrame++){
        tick++;unsigned f=demoFrame;
        if(f==240){begin_shop();shop=false;st=ST_MERCHANT;}
        if(f==371)merchant_update(KEY_A,(touchPosition){0});
        if(f==438)reward_update(KEY_DRIGHT,(touchPosition){0});
        if(f==222||f==232){map_update(KEY_DRIGHT,(touchPosition){0});sound(S_MAP_HOVER);}
        if(actTime)actTime--;
        if(f%2)continue;
        if(st==ST_MAP){
            map_layer(true);if(actTime)act_banner(true);screen();
            map_layer(false);if(actTime)act_banner(false);screen();
        }else if(st==ST_MERCHANT){
            merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();
        }else{reward_draw_top();screen();reward_draw_bot();screen();}
    }
    return 0;
#endif
#ifdef ORB_DEMO
    run_defect(&run);run.seed=38;run.floor=16;run.boss=SLIME_BOSS;
    start_battle(ROOM_BOSS);intro=0;add_slots(&bt,1);channel(&bt,O_PLASMA);
    sel=0;bt.hand[0]=D_DUALCAST;bt.hand[1]=D_RAINBOW;
    bt.hand[2]=D_DEFEND;bt.hand[3]=D_STRIKE;bt.hand[4]=D_ZAP;
    for(demoFrame=0;demoFrame<480;demoFrame++){
        tick++;if(pulse)pulse--;if(impact)impact--;if(flash)flash--;
        unsigned f=demoFrame;
        battle_update(f==40||f==61||f==144||f==165?KEY_A:f==250?KEY_X:0,(touchPosition){0});
        volatile Cmd *mark=out;
        battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
        if(f%2)out=mark;
    }
    CHECK(bt.turn==2&&bt.orbN==4&&bt.orbs[3].charge==12);
    return 0;
#endif
    CHECK(sizeof eventName/sizeof *eventName==EVENT_COUNT);
    CardText txt;
    int supported=0;
    for(int id=0;id<CARD_TOTAL;id++){
        if(generated_description(&txt,NULL,id,0,false)){
            supported++;
            CHECK(generated_description(&txt,NULL,upgraded(id),0,false));
            tl_result area=prepare_text(&txt,NULL,upgraded(id),0,(tl_box){185,97,11,16,2,0,TL_LEFT});
            CHECK(area.consumed==strlen(txt.s));
        }
    }
    CHECK(supported==31);
    CHECK(generated_description(&txt,NULL,upgraded(C_POMMEL_STRIKE),0,false));
    CHECK(strstr(txt.s,"2 карты")!=NULL);
    CHECK(generated_description(&txt,NULL,upgraded(C_BLIND),0,false));
    CHECK(strstr(txt.s,"всех врагов")!=NULL);
    CHECK(generated_description(&txt,NULL,upgraded(C_PUMMEL),0,false));
    CHECK(strstr(txt.s,"5 раз")!=NULL);
    tick=30;run_new(&run);run.seed=19;run.potions[0]=1;run.potions[1]=2;
    enter_map();
    touchPosition p={nx(1,1),120};
    heldKeys=1;map_update(KEY_TOUCH,p);
    p.py=165;map_update(0,p);heldKeys=0;map_update(0,p);
    CHECK(st==ST_MAP&&run.floor==0);
    enter_map();p.py=120;
    heldKeys=1;map_update(KEY_TOUCH,p);heldKeys=0;map_update(0,p);
    CHECK(stamp==9&&st==ST_MAP);
    for(int i=0;i<9;i++)map_update(0,p);
    CHECK(st==ST_BATTLE&&run.floor==1&&intro);battle_update(KEY_A,p);CHECK(!intro&&!bt.cardsThisTurn);
    bt.eN=2;
    bt.e[0]=(Enemy){.alive=true,.kind=0,.f={12,12}};
    bt.e[1]=(Enemy){.alive=true,.kind=1,.f={15,15}};
    int hand[]={0,1,0,1,5};memcpy(bt.hand,hand,sizeof hand);sel=2;
    for(int i=0;i<25;i++){out=(Cmd*)0x200000;battle_draw_bot();}
    out=(Cmd*)0x200000;battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    // Tap selects only. Returning from the play zone must never arm the card.
    heldKeys=1;battle_update(KEY_TOUCH,(touchPosition){160,120});
    heldKeys=0;battle_update(0,p);CHECK(!aiming&&!cardReady&&bt.energy==3);
    heldKeys=1;battle_update(KEY_TOUCH,(touchPosition){160,120});
    battle_update(0,(touchPosition){270,34});CHECK(drag_live());
    battle_update(0,(touchPosition){160,120});heldKeys=0;battle_update(0,p);
    CHECK(!cardReady&&!aiming&&!intentN&&bt.energy==3&&bt.handN==5);
    heldKeys=1;battle_update(KEY_TOUCH,(touchPosition){(unsigned short)handX[1],(unsigned short)handY[1]});
    CHECK(aiming&&sel==1);heldKeys=0;battle_update(0,p);
    heldKeys=1;battle_update(KEY_TOUCH,(touchPosition){160,120});
    battle_update(0,(touchPosition){270,34});heldKeys=0;battle_update(0,p);
    CHECK(!cardReady&&!aiming&&!intentN);
    CHECK(bt.e[1].f.hp==9&&bt.energy==2&&bt.handN==4);
    battle_update(KEY_DDOWN,p);item=run.relicN;battle_update(KEY_A,p);
    CHECK(bt.energy==4&&!run.potions[0]);
    battle_update(KEY_DUP,p);CHECK(mode==1&&inspectIndex==-1);
    battle_update(KEY_R,p);CHECK(inspectIndex==0);battle_update(KEY_B,p);
    int hp=bt.p.hp,turn=bt.turn;
    CHECK(play_busy());battle_update(KEY_X,p);CHECK(!endWarning&&!enemyPhase);
    for(int i=0;i<100&&play_busy();i++)battle_update(0,p);
    battle_update(KEY_X,p);CHECK(endWarning&&!enemyPhase);battle_update(KEY_B,p);CHECK(!endWarning&&!enemyPhase);
    battle_update(KEY_X,p);battle_update(KEY_A,p);CHECK(enemyPhase&&bt.p.hp==hp);
    for(int t=0;t<300&&enemyPhase;t++)battle_update(KEY_X,p);
    CHECK(!enemyPhase&&bt.p.hp==hp-9&&bt.turn==turn+1);
    run.floor=4;run.route=0x80000000u|(1<<2)|(1<<4)|(1<<6);enter_map();scrollY=0;
    map_layer(true);screen();map_layer(false);screen();
    for(int seed=0;seed<100;seed++){
        run.seed=seed;
        CHECK(count_at(1)>=2);
        for(int row=1;row<=15;row++){
            CHECK(count_at(row)>=1&&count_at(row)<=6);
            for(int x=0;x<count_at(row);x++){
                int exits=0;
                for(int z=0;z<count_at(row+1);z++)if(linked(row,x,z)){
                    exits++;
                    if(row<15){CHECK(abs(column[row][x]-column[row+1][z])<=1);}
                }
                CHECK(exits>0);
            }
        }
        for(int f=1;f<16;f++)for(int i=0;i<count_at(f);i++){
            run.path[f-1]=i;run.floor=f;enter_map();scrollY=0;
            CHECK(available(mapSel));
            for(int j=0;j<choiceN;j++){
                int incoming=0;
                for(int a=0;a<count_at(f);a++){
                    if(!linked(f,a,j))continue;
                    incoming++;
                    for(int b=a+1;b<count_at(f);b++)for(int c=0;c<j;c++)CHECK(!linked(f,b,c));
                }
                CHECK(incoming);
                if(f==8)CHECK(choice[j]==N_TREASURE);
                if(f==14)CHECK(choice[j]==N_REST);
                if(f==15)CHECK(choice[j]==N_BOSS);
                int h=node_hit(nx(f+1,j),120);
                CHECK(h==(available(j)?j:-1));
            }
        }
    }
    run.boss=4;run.floor=15;enter_map();scrollY=0;
    map_layer(true);screen();map_layer(false);screen();
    start_battle(ROOM_BOSS);intro=0;battle_draw_top();screen();art(SLATE,0,0,320,240);mode=1;inspectIndex=-1;bt.p.str=3;bt.p.weak=2;bt.p.vuln=1;bt.metal=3;details();screen();
    run.floor=8;take_node(N_TREASURE);int gold=run.gold;
    CHECK(st==ST_CHEST&&chestTime==-1);chest_update(KEY_TOUCH,(touchPosition){160,80});
    for(int i=0;i<42;i++)chest_update(0,p);
    CHECK(run.gold==gold);
    chest_draw(true);screen();art(SLATE,0,0,320,240);chest_draw(false);screen();
    chest_update(KEY_A,p);CHECK(st==ST_REWARD&&run.gold==gold);
    for(int j=0;j<lootN;j++)reward_update(KEY_A,p);
    reward_update(KEY_B,p);CHECK(st==ST_MAP&&run.gold>=gold);
    reset_page(CARDS_PICK,"Победа");pickN=3;reward[0]=4;reward[1]=28;reward[2]=32;rewardSel=2;
    reward_draw_top();screen();art(SLATE,0,0,320,240);reward_draw_bot();screen();
    reward_update(KEY_TOUCH,(touchPosition){230,14});CHECK(rewardCompare);
    reward_update(KEY_TOUCH,(touchPosition){230,14});CHECK(!rewardCompare);
    reward_update(KEY_Y,p);CHECK(rewardCompare&&reward[2]==C_REAPER);
    reward_update(KEY_B,p);CHECK(!rewardCompare&&st==ST_REWARD);
    run_new(&run);run.deck[1]=C_SEARING_BLOW;run.floor=6;run.hp=51;st=ST_CAMP;campSel=0;
    camp_draw(true);screen();art(SLATE,0,0,320,240);camp_draw(false);screen();
    camp_update(KEY_DRIGHT,p);camp_update(KEY_A,p);CHECK(deckOpen);
    browser_update(KEY_Y,p);CHECK(deckOpen&&glossaryOpen&&!LEVEL(run.deck[0]));browser_update(KEY_Y,p);CHECK(!glossaryOpen);
    browser_update(KEY_DDOWN,p);CHECK(deckIndex==5);browser_update(KEY_DUP,p);browser_update(KEY_DRIGHT,p);compare_draw(browserIds[deckIndex]);screen();
    art(SLATE,0,0,320,240);deck_draw();screen();
    browser_update(KEY_A,p);CHECK(LEVEL(run.deck[1])==1&&st==ST_CAMP&&campSpent);
    camp_update(KEY_A,p);CHECK(st==ST_CAMP);tick+=64;camp_update(KEY_A,p);CHECK(st==ST_MAP);
    CHECK(!deckOpen);
    open_browser(LIBRARY);CHECK(browserN==75);
    deckIndex=C_TRUE_GRIT;CHECK(glossaryOpen);
    if(library_hidden(C_TRUE_GRIT)){browser_update(KEY_Y,p);CHECK(glossaryOpen);}
    discover(journal.seenCards,C_TRUE_GRIT);CHECK(!library_hidden(C_TRUE_GRIT));
    browser_update(KEY_Y,p);CHECK(!glossaryOpen);
    browser_update(KEY_Y,p);CHECK(deckOpen&&glossaryOpen);
    compare_draw(browserIds[deckIndex]);screen();art(SLATE,0,0,320,240);deck_draw();screen();
    browser_update(KEY_B,p);CHECK(!deckOpen);
    start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);sel=target=mode=0;
    battle_update(KEY_A,p);CHECK(cardReady);battle_update(KEY_A,p);CHECK(bt.e[0].f.hp==41);
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(intentN==1&&bt.e[0].f.hp==41&&!bt.pick);
    for(int t=0;t<100&&intentN;t++)battle_update(0,p);
    CHECK(!intentN&&bt.pick==PICK_HEAD&&bt.optionN==6&&bt.e[0].f.hp==32);
    fxTime=fxSpan-15;
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_R,p);battle_update(KEY_TOUCH,(touchPosition){120,92});
    battle_update(KEY_A,p);CHECK(!bt.pick&&bt.draw[bt.drawN-1]==C_PERFECTED_STRIKE);
    set_mode(1);bt.p.str=2;bt.dark=bt.jugger=bt.fire=bt.feel=bt.rage=bt.corruption=1;
    details();CHECK(effectPages==2);battle_update(KEY_A,p);CHECK(effectPage==1);
    details();battle_update(KEY_R,p);CHECK(effectPage==0&&inspectIndex==0);
    for(int i=0;i<CARD_TOTAL;i++)for(int lv=0;lv<=1;lv++){
        int id=lv?upgraded(i):i;
        char d[384];describe_card(NULL,id,0,d,sizeof d);
        if(lines(0,0,11,WHITE,173,d,false)>5)return 1000+i;
        if(lines(0,0,11,WHITE,242,d,false)>3)return 2000+i;
        describe_card(&bt,id,0,d,sizeof d);
        if(lines(0,0,12,WHITE,218,d,false)>3)return 3000+i;
        if(lines(0,0,11,WHITE,300,d,false)>3)return 4000+i;
        const char *title=card_def(id)->name;
        if(i<W_ALPHA&&measure(title,16,false)>180)return 10000+i;
        if(fit_text(title,NULL,0,84,9,(tl_box){172,19,10,16,2,1,TL_LEFT},WHITE,false).consumed!=strlen(title))return 10000+i;
    }
    run_new(&run);run.thirdPotion=2;set_mode(2);item=run.relicN+2;bt.p.block=0;
    battle_update(KEY_A,p);CHECK(!run.thirdPotion&&bt.p.block==12);
    run_new(&run);begin_event(true);gifts[0]=NW_HP;event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_A,p);CHECK(st==ST_EVENT&&optionCount==4);
    event_update(KEY_A,p);CHECK(run.maxhp==88&&st==ST_EVENT&&optionCount==1);
    event_update(KEY_A,p);CHECK(run.maxhp==88&&st==ST_MAP);
    run.floor=16;run.boss=HEXA;start_battle(ROOM_BOSS);intro=0;bt.e[0].move=1;bt.e[0].divider=8;
    bt.handN=3;bt.hand[0]=C_BASH;bt.hand[1]=C_DOUBLE_TAP;bt.hand[2]=C_DEMON_FORM;
    sel=1;for(int j=0;j<10;j++){handX[j]=102+j*58;handY[j]=140;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    run.boss=SLIME_BOSS;start_battle(ROOM_BOSS);intro=0;bt.hand[0]=C_TWIN_STRIKE;sel=0;
    int baseHP=bt.e[0].f.hp;battle_update(KEY_A,p);CHECK(cardReady);
    battle_update(KEY_A,p);CHECK(bt.waves==2&&bt.e[0].f.hp==baseHP);
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(intentN==1);
    battle_update(KEY_B,p);CHECK(!intentN);
    for(int i=3;i<14;i++)battle_update(0,p);
    CHECK(bt.waves==1&&bt.e[0].f.hp==baseHP-5&&trail[1].left>0);
    for(int i=0;i<27;i++)battle_update(0,p);
    CHECK(!bt.waves&&bt.e[0].f.hp==baseHP-10);fxTime=fxSpan-19;
    battle_draw_top();screen();art(SLATE,0,0,320,240);set_mode(1);inspectIndex=0;details();screen();
    run.floor=6;run.lastShop=0;begin_event(false);eventId=WALL;event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_A,p);CHECK(deckOpen&&browserKind==PURGE);browser_update(KEY_A,p);
    CHECK(!deckOpen&&run.deckN==9&&resultPage);event_update(KEY_A,p);CHECK(st==ST_MAP);
    for(int j=0;j<3;j++){
        run_new(&run);run.boss=(int[]){4,HEXA,SLIME_BOSS}[j];run.floor=16;
        start_battle(ROOM_BOSS);intro=0;bt.e[0].f.hp=1;bt.hand[0]=C_STRIKE;sel=0;
        battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(st==ST_BATTLE&&fxTime);
        for(int f=0;f<160&&st==ST_BATTLE;f++)battle_update(0,p);
        CHECK(st==ST_REWARD&&rewardGold>=95&&rewardGold<=105);
        cursor=lootN-1;reward_update(KEY_A,p);CHECK(page==CARDS_PICK);
        for(int i=0;i<3;i++){CHECK(CARDS[reward[i]].rarity==R_RARE);}
        reward_update(KEY_A,p);reward_update(KEY_B,p);CHECK(page==BOSS_ITEMS);
        bossItems[cursor]=I_CursedKey;
        reward_update(KEY_A,p);CHECK(has_relic(&run,I_CursedKey)&&run.act==2&&st==ST_MAP&&!run.floor&&run.deckN==11&&run.hp==run.maxhp);
    }
    run_new(&run);run.floor=7;st=ST_CAMP;campSel=0;
    camp_update(KEY_TOUCH,(touchPosition){229,105});CHECK(!deckOpen&&campSel==1);
    camp_update(KEY_TOUCH,(touchPosition){229,105});CHECK(deckOpen&&browserKind==SMITH);
    browser_update(KEY_B,p);CHECK(!deckOpen&&st==ST_CAMP);
    #define SHOW_REWARD() reward_draw_top();screen();art(SLATE,0,0,320,240);reward_draw_bot();screen()
    run_new(&run);begin_event(true);gifts[0]=NW_HP;event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    run.floor=6;run.gold=199;run.potions[0]=P_FirePotion;run.potions[1]=P_EnergyPotion;run.thirdPotion=P_SwiftPotion;
    begin_shop();cursor=2;tick+=17;SHOW_REWARD();
    reward_update(KEY_DDOWN,p);CHECK(cursor==7);
    reward_update(KEY_DDOWN,p);CHECK(cursor==10);
    reward_update(KEY_TOUCH,(touchPosition){276,144});CHECK(cursor==13&&!deckOpen);
    reward_update(KEY_TOUCH,(touchPosition){166,34});CHECK(cursor==2);
    reward_update(KEY_TOUCH,(touchPosition){146,220});CHECK(rewardCompare);
    reward_update(KEY_B,p);CHECK(!rewardCompare);
    menu_update(KEY_START,p);CHECK(overlay==PAUSED);
    menuSel=2;menu_update(KEY_A,p);CHECK(heldRun&&resume&&st==ST_TITLE);
    menu_update(KEY_SELECT,p);CHECK(deckOpen&&browserKind==LIBRARY);
    browser_update(KEY_B,p);CHECK(!deckOpen&&heldRun);
    menu_update(KEY_A,p);CHECK(st==ST_REWARD&&shop&&page==STORE&&cursor==2);
    run.gold=1000;reward_update(KEY_A,p);CHECK(merchant.stock[2].sold&&run.deckN==11&&st==ST_REWARD);
    cursor=13;reward_update(KEY_A,p);CHECK(deckOpen);browser_update(KEY_B,p);CHECK(run.purges==0);
    reward_update(KEY_A,p);browser_update(KEY_A,p);CHECK(st==ST_REWARD&&run.purges==1&&run.deckN==10);
    cursor=10;reward_update(KEY_A,p);CHECK(page==SWAP);int balance=run.gold;
    reward_update(KEY_B,p);CHECK(page==STORE&&balance==run.gold);
    reward_update(KEY_A,p);reward_update(KEY_A,p);CHECK(run.gold<balance&&run.potions[0]==merchant.stock[10].id);
    run.gold=132;begin_loot(ROOM_ELITE);cursor=1;SHOW_REWARD();
    cursor=lootN-1;reward_update(KEY_A,p);reward_update(KEY_B,p);CHECK(page==LIST&&!loot[cursor].sold);
    begin_loot(ROOM_BOSS);reward_update(KEY_B,p);SHOW_REWARD();
    run_new(&run);run.gold=2000;begin_shop();
    int chain[]={I_DollysMirror,I_Cauldron,I_Orrery,I_BottledFlame};
    for(int j=0;j<4;j++){
        cursor=9;merchant.stock[9]=(Offer){.type=GOODS_RELIC,.price=150,.id=chain[j]};
        reward_update(KEY_A,p);
        if(j==0||j==3){
            CHECK(deckOpen);browser_update(KEY_A,p);CHECK(!deckOpen&&run.deckN==11);
        }else{
            CHECK(page==LIST&&lootN==5);
            reward_update(KEY_A,p);if(j==2){CHECK(page==CARDS_PICK);reward_update(KEY_B,p);}
            reward_update(KEY_B,p);
        }
        CHECK(page==STORE&&shop&&merchant.stock[9].sold&&run.gold==2000-150*(j+1));
    }
    CHECK(run.bottled[0]==1);
    reward_update(KEY_B,p);CHECK(st==ST_MAP&&unclaimed&&pendingRewards.tag==STORE_TAG);
    int oldgold=run.gold;
    map_update(KEY_B,p);CHECK(st==ST_REWARD&&merchant.stock[9].sold&&run.gold==oldgold);
    reward_update(KEY_B,p);CHECK(st==ST_MAP);
    run.potions[0]=P_FruitJuice;map_update(KEY_X,p);CHECK(mode==2);
    map_update(KEY_A,p);CHECK(!run.potions[0]&&run.maxhp==85);map_update(KEY_B,p);
    run_new(&run);run.floor=16;begin_loot(ROOM_BOSS);reward_update(KEY_B,p);
    bossItems[0]=I_Astrolabe;reward_update(KEY_A,p);CHECK(deckOpen);
    for(int j=0;j<3;j++)browser_update(KEY_A,p);
    CHECK(run.act==2&&st==ST_MAP&&!deckOpen&&LEVEL(run.deck[0])&&LEVEL(run.deck[1])&&LEVEL(run.deck[2]));
    #undef SHOW_REWARD
    run.floor=16;begin_loot(ROOM_BOSS);reward_update(KEY_B,p);reward_update(KEY_B,p);CHECK(skipBoss);reward_update(KEY_A,p);
    CHECK(run.act==3&&st==ST_MAP&&!run.floor&&run.boss>=TIME_EATER&&run.boss<=DONU);
    run.floor=16;start_battle(ROOM_BOSS);intro=0;
    for(int i=0;i<bt.eN;i++)bt.e[i].alive=false;
    after_battle();battle_update(KEY_A,p);CHECK(outro>0);for(int delay=0;delay<180&&outro;delay++){battle_update(KEY_A,p);}
    CHECK(st==ST_SPIRE&&!spire.passage&&floor_number(&run)==51);
    for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
    CHECK(won&&st==ST_OVER);return_title();CHECK(!resume);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    run_new(&run);run.floor=6;
    start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);sel=target=mode=0;
    bt.p.block=17;bt.e[0].f.block=8;bt.p.str=2;bt.p.weak=2;bt.metal=3;bt.feel=2;bt.rage=3;bt.fire=6;bt.dark=1;
    set_mode(1);battle_draw_top();screen();art(SLATE,0,0,320,240);details();screen();
    battle_update(KEY_R,p);CHECK(inspectIndex==0);
    Fighter clean=bt.e[0].f;
    bt.e[0].f.str=bt.e[0].f.weak=bt.e[0].f.vuln=bt.e[0].f.artifact=bt.e[0].f.frail=1;
    volatile Cmd *anchor=out;details();out=anchor;
    CHECK(effectPages==2);battle_update(KEY_A,p);CHECK(effectPage==1);
    battle_update(KEY_TOUCH,(touchPosition){267,168});CHECK(!effectPage);
    bt.e[0].f=clean;set_mode(0);bt.e[0].f.block=0;
    for(int t=0;t<25;t++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    battle_update(KEY_A,p);battle_update(KEY_A,p);
    for(int t=0;t<15;t++){
        tick++;if(pulse)pulse--;if(impact)impact--;
        battle_update(0,p);volatile Cmd *mark=out;battle_draw_bot();out=mark;
    }
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    menu_update(KEY_START,p);CHECK(overlay==PAUSED);
    int frozen=fxTime;
    battle_draw_top();pause_draw_top();screen();menu_draw();screen();
    menu_update(KEY_DDOWN,p);menu_update(KEY_A,p);CHECK(overlay==OPTIONS);
    menu_update(KEY_DRIGHT,p);CHECK(tempo==2);
    menu_update(KEY_DLEFT,p);menu_update(KEY_B,p);CHECK(overlay==PAUSED&&tempo==1);
    menu_update(KEY_START,p);CHECK(!overlay&&fxTime==frozen&&st==ST_BATTLE);
    run_new(&run);run.hp=12;run.gold=332;run.potions[0]=P_EnergyPotion;run.floor=16;
    begin_loot(ROOM_BOSS);reward_update(KEY_B,p);reward_update(KEY_B,p);CHECK(skipBoss);reward_update(KEY_A,p);
    CHECK(run.act==2&&run.hp==run.maxhp&&run.gold==332&&run.potions[0]==P_EnergyPotion);
    CHECK(st==ST_MAP&&run.floor==0&&run.boss>=CHAMP&&run.boss<=COLLECTOR);
    run.floor=5;run.normal[0]=10;run.hp=55;start_battle(ROOM_NORMAL);intro=0;bt.p.block=8;bt.p.str=2;
    for(int t=0;t<36;t++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    begin_shop();cursor=1;tick+=50;
    reward_draw_top();screen();reward_draw_bot();screen();
    run.floor=16;run.boss=CHAMP;start_battle(ROOM_BOSS);intro=0;
    for(int t=0;t<36;t++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    run.floor=8;begin_event(false);eventId=BANDITS;event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_A,p);CHECK(st==ST_BATTLE&&bt.eN==3&&bt.e[2].kind==BEAR);
    run_new(&run);enter_city(&run);run.floor=16;run.boss=COLLECTOR;
    start_battle(ROOM_BOSS);intro=0;CHECK(foe_x(0)==330);
    end_turn(&bt);CHECK(bt.eN==3&&bt.e[1].kind==TORCH&&foe_x(1)<foe_x(2)&&foe_x(2)<foe_x(0));
    CHECK(visual_slot(0)==2&&visual_slot(1)==0);
    bt.handN=5;bt.hand[0]=C_STRIKE;bt.hand[1]=C_BASH|FREE_TURN;
    bt.hand[2]=upgraded(C_BODY_SLAM);bt.hand[3]=C_DEFEND;bt.hand[4]=C_STRIKE|(4<<28);
    sel=2;target=0;bt.p.block=12;
    CHECK(card_cost(&bt,bt.hand[1])==0&&card_cost(&bt,bt.hand[2])==0&&card_cost(&bt,bt.hand[4])==3);
    for(int j=0;j<35;j++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    run.floor=3;run.gold=299;begin_shop();cursor=1;tick+=45;
    reward_draw_top();screen();reward_draw_bot();screen();
    run.floor=5;begin_event(false);eventId=BOOK_HALL;event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    int deckBefore=run.deckN;
    event_update(KEY_A,p);CHECK(deckOpen&&browserKind==BOOKS&&browserN==20);
    for(int j=0;j<20;j++)for(int l=0;l<j;l++)CHECK(BASE(books[j])!=BASE(books[l]));
    int book=books[0];browser_update(KEY_B,p);CHECK(!deckOpen&&run.deckN==deckBefore);
    event_update(KEY_A,p);CHECK(books[0]==book);browser_update(KEY_A,p);
    CHECK(resultPage);event_update(KEY_A,p);
    CHECK(st==ST_MAP&&run.deckN==deckBefore+1&&run.deck[deckBefore]==book);
    run_new(&run);run.seed=19;enter_map();notice=0;
    map_layer(true);screen();map_layer(false);screen();
    for(int f=1;f<=15;f++)for(int j=0;j<count_at(f);j++)CHECK(nx(f,j)>=25&&nx(f,j)<=295);
    run.floor=3;begin_event(false);eventId=GOLD_WING;event_options();
    event_update(KEY_A,p);CHECK(deckOpen);browser_update(KEY_B,p);CHECK(run.hp==80);
    event_update(KEY_A,p);browser_update(KEY_A,p);CHECK(run.hp==73&&run.deckN==9);
    begin_event(false);eventId=DUP_POOL;event_options();event_update(KEY_A,p);browser_update(KEY_A,p);CHECK(run.deckN==10);
    begin_event(false);eventId=BLUE_LADY;event_options();eventSel=2;event_update(KEY_A,p);CHECK(st==ST_REWARD&&lootN==3&&run.gold==59);
    begin_event(false);eventId=ALCHEMY;event_options();event_update(KEY_A,p);CHECK(lootN==3&&run.gold==59);
    begin_event(false);eventId=BOOK_HALL;event_options();eventSel=1;event_update(KEY_A,p);CHECK(run.hp==80&&resultPage);event_update(KEY_A,p);CHECK(st==ST_MAP);
#ifndef RECORD_DEMO
    Journal beforeHeart=journal;journal.level[0]=journal.level[1]=journal.level[2]=1;
    run_new(&run);run.difficulty=1;enter_act(&run,3);enter_map();scrollY=0;notice=0;
    CHECK(fireFloor>=6&&node(fireFloor,fireLane)==N_ELITE);
    run.floor=fireFloor-1;
    for(int j=0;j<count_at(run.floor);j++)if(linked(run.floor,j,fireLane))run.path[run.floor-1]=j;
    msg[0]=0;enter_map();mapSel=fireLane;scrollY=0;CHECK(available(mapSel));
    map_layer(true);screen();map_layer(false);screen();
    take_node(N_ELITE);intro=0;CHECK(fire_battle);
    for(int i=0;i<bt.eN;i++)bt.e[i].alive=false;
    after_battle();battle_update(KEY_A,p);CHECK(outro>0);for(int delay=0;delay<180&&outro;delay++){battle_update(KEY_A,p);}CHECK(run.seenEvents&EMERALD);
    run.floor=8;take_node(N_TREASURE);chestTime=42;
    int relics=run.relicN;
    chest_update(KEY_X,p);CHECK((run.seenEvents&SAPPHIRE)&&run.relicN==relics);
    run.floor=14;take_node(N_REST);campSel=2;
    camp_draw(true);screen();camp_draw(false);screen();
    camp_update(KEY_A,p);CHECK((run.seenEvents&ALL_KEYS)==ALL_KEYS&&st==ST_CAMP&&campSpent);
    tick+=64;camp_update(KEY_A,p);CHECK(st==ST_MAP);
    run.boss=TIME_EATER;take_node(N_BOSS);intro=0;
    for(int j=0;j<56;j++){tick++;volatile Cmd*old=out;battle_draw_bot();out=old;}
    bt.hand[sel]=C_TWIN_STRIKE;try_play();fxTime=fxSpan-18;flight=0;
    for(int j=0;j<24;j++){tick++;volatile Cmd*old=out;battle_draw_bot();out=old;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    bt.e[0].alive=false;after_battle();battle_update(KEY_A,p);CHECK(outro>0);for(int delay=0;delay<180&&outro;delay++){battle_update(KEY_A,p);}
    CHECK(st==ST_SPIRE&&spire.passage&&floor_number(&run)==51);
    for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
    CHECK(run.act==4&&st==ST_MAP&&choiceN==1&&choice[0]==N_REST);
    journal=beforeHeart;
    for(int j=0;j<4;j++){
        run.floor=j;enter_map();CHECK(choiceN==1&&available(0)&&nx(j+1,0)==160);
        CHECK(choice[0]==((Node[]){N_REST,N_SHOP,N_ELITE,N_BOSS})[j]);
    }
    take_node(N_BOSS);intro=0;CHECK(bt.e[0].kind==HEART_BOSS&&floor_number(&run)==55);
    for(int j=0;j<42;j++){tick++;volatile Cmd*old=out;battle_draw_bot();out=old;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    bt.e[0].alive=false;after_battle();battle_update(KEY_A,p);CHECK(outro>0);for(int delay=0;delay<180&&outro;delay++){battle_update(KEY_A,p);}CHECK(won&&st==ST_OVER);
    log_result(&run,true);return_title();menu_update(KEY_X,p);CHECK(overlay==HISTORY);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(overlay==SEED_ENTRY&&seedValue==journal.rows[0].seed);
    CHECK(ascend);menu_update(KEY_X,p);CHECK(!ascend);menu_update(KEY_X,p);CHECK(ascend);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_DUP,p);menu_update(KEY_DRIGHT,p);menu_update(KEY_DDOWN,p);
    menu_update(KEY_A,p);CHECK(overlay==HERO_PICK);menu_update(KEY_A,p);CHECK(st==ST_EVENT&&run.seed==seedValue&&!useSeed&&run.act==0);
    CHECK(run.seenEvents&ASCEND_ONE);
    Run repeat=run;
    enter_act(&run,2);enter_act(&run,3);CHECK((run.seenEvents&ASCEND_ONE)&&start_seed(&run)==repeat.seed);
    enter_map();int elites=0,normal=0;
    for(int f=1;f<=15;f++)for(int j=0;j<count_at(f);j++)elites+=node(f,j)==N_ELITE;
    run.seenEvents&=~ASCEND_ONE;enter_map();
    for(int f=1;f<=15;f++)for(int j=0;j<count_at(f);j++)normal+=node(f,j)==N_ELITE;
    CHECK(elites>normal);
    run.floor=5;begin_event(false);eventId=SPHERE_EVENT;event_options();
    event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();
    event_update(KEY_A,p);CHECK(st==ST_EVENT&&roomStep==1);event_update(KEY_A,p);CHECK(bt.eN==2&&bt.e[0].kind==WALKER&&bt.e[1].kind==WALKER);
    run.floor=16;run.boss=DONU;start_battle(ROOM_BOSS);intro=0;
    CHECK(bt.eN==2&&bt.e[0].kind==DECA&&bt.e[1].kind==DONU);
    for(int j=0;j<54;j++){tick++;volatile Cmd*old=out;battle_draw_bot();out=old;}
    bt.hand[sel]=C_THUNDER_CLAP;try_play();fxTime=fxSpan-17;flight=0;
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    for(int i=0;i<8;i++){
        if(i==7){run.seenEvents|=ALL_KEYS;enter_act(&run,4);run.floor=3;start_battle(ROOM_ELITE);intro=0;}
        else{run.boss=TIME_EATER;start_battle(ROOM_BOSS);intro=0;}
        int id=(int[]){C_BLUDGEON,C_FEED,C_DEFEND,C_SEVER_SOUL,C_CLEAVE,C_TWIN_STRIKE,C_SEEING_RED,C_STRIKE}[i];
        bt.hand[sel]=id;try_play();CHECK(fxTime&&BASE(played)==id);
        fxTime=fxSpan-(i==5?34:i==6?32:i==2?27:17);
        if(i==7){CHECK(surrounded()&&bt.facing==0);fxTime=0;impact=0;}
        battle_draw_top();screen();screen();
    }
    run=repeat;plan_act(&run);CHECK(!memcmp(run.normal,repeat.normal,sizeof run.normal)&&run.boss==repeat.boss);
    return_title();menu_update(KEY_X,p);menu_update(KEY_A,p);menu_update(KEY_A,p);
    CHECK(overlay==HERO_PICK);menu_update(KEY_A,p);CHECK(overlay==CONFIRM_NEW);menu_update(KEY_B,p);CHECK(!useSeed&&resume);
    resume=false;change_menu(NO_MENU);selectedSilent=false;
    menu_update(KEY_A,p);CHECK(overlay==MODES);menu_update(KEY_A,p);menu_update(KEY_DRIGHT,p);CHECK(selectedSilent&&overlay==HERO_PICK);
    menuClock+=40;title_draw();screen();menu_draw();screen();
    menu_update(KEY_A,p);CHECK(run.silent&&run.hp==70&&run.deckN==12);
    run.floor=2;start_battle(ROOM_NORMAL);
    bt.eN=1;init_enemy(&bt,bt.e,6,49);
    intro=duration(96);
    for(int j=0;j<duration(96)&&intro;j++){
        tick++;battle_update(0,p);
        volatile Cmd*old=out; battle_draw_bot();out=old;
    }
    CHECK(!intro&&bt.handN==7);
    bt.hand[sel]=G_DEADLY_POISON;bt.hand[0]=G_NEUTRALIZE;bt.hand[1]=G_BLADE_DANCE;
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(bt.e[0].poison==5&&poison_forecast(bt.e)==5);
    fxTime=fxSpan-25;flight=0;
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    take_node(N_SHOP);CHECK(st==ST_MERCHANT);
    tick+=45;merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();
    merchant_update(KEY_TOUCH,(touchPosition){157,106});CHECK(st==ST_REWARD);
    reward_draw_top();screen();art(SLATE,0,0,320,240);reward_draw_bot();screen();
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;bt.eN=1;init_enemy(&bt,bt.e,6,10);
    bt.e[0].f.maxhp=49;bt.e[0].f.vuln=2;bt.p.str=2;bt.hand[sel]=C_STRIKE;try_play();CHECK(bt.hitDamage[0]==12&&bt.e[0].f.hp==0);
    for(int j=0;j<18;j++){
        tick++;fxTime=fxSpan-9-j;pulse=24-j;
        battle_draw_top();screen();screen();
    }
#include "visual_checks.inc"
#endif
#ifdef RECORD_DEMO
    run_new(&run);run.floor=6;run.maxhp=85;run.gold=164;
    start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);bt.p.hp=51;bt.p.maxhp=85;
    sel=target=0;
    for(int frame=0;frame<360;frame++){
        tick++;
        if(pulse)pulse--;
        if(fail)fail--;

        if(flash)flash--;
        if(impact)impact--;
        if(frame==301){st=ST_CAMP;campSel=0;}
        if(frame==333)campSel=1;
        if(st==ST_BATTLE)battle_update(frame==71||frame==155||frame==255?KEY_A:frame==209?KEY_R:frame==229?KEY_DRIGHT:0,p);
        volatile Cmd *before=out;
        if(st==ST_BATTLE)battle_draw_top();else camp_draw(true);
        screen();art(SLATE,0,0,320,240);
        if(st==ST_BATTLE)battle_draw_bot();else camp_draw(false);
        screen();
        if(frame%2==0)out=before;
    }
    CHECK(bt.e[0].f.hp==32&&!bt.pick&&bt.draw[bt.drawN-1]==C_PERFECTED_STRIKE);
    // Second reel: normal speed, one buffered frame pair per two game ticks.
    st=ST_TITLE;resume=false;menuSel=0;
    for(int f=0;f<600;f++){
        volatile Cmd *mark=out;
        menuClock++;
        if(f==60){
            run_new(&run);run.floor=6;run.gold=179;
            start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);
            bt.drawPerTurn=5;bt.p.block=14;bt.p.str=2;bt.feel=3;bt.metal=3;
            sel=4;target=0;
        }
        if(f==395)begin_shop();
        if(f==520||f==599)menu_update(KEY_START,p);
        if(!overlay&&st!=ST_TITLE){
            tick++;
            if(pulse)pulse--;
            if(fail)fail--;

            if(flash)flash--;
            if(impact)impact--;
            if(st==ST_BATTLE)battle_update(f==102?KEY_A:f==165?KEY_X:f==341?KEY_DUP:0,p);
            else if(f==423||f==452)reward_update(KEY_DRIGHT,p);
            else if(f==476||f==501)reward_update(KEY_DDOWN,p);
        }
        if(st==ST_TITLE)title_draw();
        else if(st==ST_BATTLE)battle_draw_top();else reward_draw_top();
        if(overlay)pause_draw_top();
        screen();art(SLATE,0,0,320,240);
        if(overlay||st==ST_TITLE)menu_draw();
        else if(st==ST_BATTLE)battle_draw_bot();else reward_draw_bot();
        screen();
        if(f%2==0)out=mark;
        if(f==256){CHECK(blocked==18&&bt.p.hp==80);}
    }
    CHECK(!overlay&&st==ST_REWARD&&shop&&cursor==10);
    run_new(&run);enter_city(&run);run.hp=53;run.gold=332;
    for(int f=0;f<600;f++){
        volatile Cmd *mark=out;
        tick++;if(pulse)pulse--;if(impact)impact--;if(flash)flash--;
        if(f==0){
            run.floor=5;run.normal[0]=10;start_battle(ROOM_NORMAL);intro=0;
            bt.p.block=8;bt.p.str=2;sel=2;bt.hand[sel]=C_BASH;
        }
        if(f==155){run.floor=8;begin_shop();}
        if(f==284){
            run.floor=16;run.boss=CHAMP;start_battle(ROOM_BOSS);intro=0;
            bt.e[0].move=0;bt.p.block=17;
            sel=2;bt.hand[sel]=C_STRIKE;
        }
        if(st==ST_BATTLE)battle_update(f==72||f==340?KEY_A:f==399?KEY_X:0,p);
        else if(f==175||f==199)reward_update(KEY_DRIGHT,p);
        else if(f==224||f==252)reward_update(KEY_DDOWN,p);
        if(st==ST_BATTLE)battle_draw_top();else reward_draw_top();
        screen();art(SLATE,0,0,320,240);
        if(st==ST_BATTLE)battle_draw_bot();else reward_draw_bot();
        screen();if(!(f%2))out=mark;
    }
    CHECK(bt.p.hp==53&&bt.turn==2&&bt.e[0].f.hp==414);
    run_new(&run);enter_city(&run);run.floor=16;run.boss=COLLECTOR;run.gold=388;
    start_battle(ROOM_BOSS);intro=0;
    for(int f=0;f<480;f++){
        volatile Cmd *mark=out;
        tick++;if(pulse)pulse--;if(impact)impact--;if(flash)flash--;
        if(f==302){run.floor=7;begin_shop();}
        if(f==390){begin_event(false);eventId=BOOK_HALL;event_options();}
        if(st==ST_BATTLE){
            if(f==235){sel=2;bt.hand[2]=upgraded(C_BODY_SLAM);bt.p.block=12;}
            battle_update(f==52?KEY_X:f==221?KEY_R:f==250?KEY_A:0,p);
            battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();
        }else if(st==ST_REWARD){
            if(f==325||f==355)reward_update(KEY_DRIGHT,p);
            reward_draw_top();screen();reward_draw_bot();
        }else{event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);}
        screen();if(!(f%2))out=mark;
    }
#endif
    {
        run_new(&run);take_relic(&run,I_CursedKey);
        st=ST_CHEST;chestTime=-1;chest_update(KEY_B,(touchPosition){0});
        CHECK(run.deckN==10);
        st=ST_CHEST;chestTime=-1;chest_update(KEY_A,(touchPosition){0});
        CHECK(run.deckN==11&&is_curse(run.deck[10]));
        chest_update(KEY_A,(touchPosition){0});CHECK(run.deckN==11);
        reset_page(BOSS_ITEMS,"");bossItems[0]=I_CallingBell;cursor=0;
        reward_update(KEY_A,(touchPosition){0});
        CHECK(page==LIST&&lootN==3&&run.deckN==12&&returnPage==BACK_WIN);
        for(int k=0;k<3;k++)CHECK(loot[k].type==GOODS_RELIC&&RELICS[loot[k].id].rarity==k);
        for(int k=0;k<3;k++)reward_update(KEY_A,(touchPosition){0});
        CHECK(run.relicN==6&&bottled(&run,11));
        returnPage=0;obtainedId=-1;
    }
    run_new(&run);tempo=1;reverseLR=false;
    CHECK(battle_line(COLLECTOR,3,4)==SayTheCollector0);
    CHECK(battle_line(11,4,5)==SayLooter3&&battle_line(11,1,2)==-1);
    for(int lang=0;lang<LANG_COUNT;lang++)for(int j=0;j<SayCount;j++)CHECK(*enemyLines[lang][j]);
    CHECK(thrust(-14)==0&&thrust(0)==1&&thrust(18)==0&&thrust(-4)>0);
    start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);sel=target=mode=0;
    for(int i=0;i<5;i++)bt.hand[i]=C_STRIKE;
    for(int i=0;i<4;i++){battle_update(KEY_A,p);battle_update(KEY_A,p);}
    CHECK(intentN==3&&bt.energy==2&&bt.handN==4&&bt.e[0].f.hp==55);
    // Allow even the last staggered deal to reach its slot.
    for(int i=0;i<60;i++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    CHECK(queued_at(0)==1&&queued_at(1)==2&&queued_at(2)==3&&sel==3);
    CHECK(handX[0]<handX[1]&&handX[1]<handX[2]&&handX[2]<handX[sel]);
    for(int i=0;i<sel;i++){
        CHECK(fabsf(handScale[i]-handScale[sel])<.01f&&handScale[i]>1);
        CHECK(fabsf(handTilt[i])<.01f&&fabsf(handY[i]-handY[sel])<26);
    }
    CHECK(card_hit((touchPosition){handX[0],handY[0]})==-1);
    battle_update(KEY_X,p);battle_update(KEY_TOUCH,(touchPosition){262,219});
    CHECK(intentN==3&&!enemyPhase&&!endWarning);
    battle_update(KEY_B,p);CHECK(intentN==2);
    for(int i=0;i<200&&intentN;i++)battle_update(0,p);
    CHECK(!intentN&&bt.energy==0&&bt.handN==2&&bt.e[0].f.hp==43);
    // The final card has left the queue but its animation is still playing.
    CHECK(turn_locked()&&fxTime>2);
    battle_update(KEY_TOUCH,(touchPosition){262,219});battle_update(KEY_X,p);
    CHECK(!endWarning&&!enemyPhase&&!intentN&&turn_locked());
    battle_update(KEY_A,p);battle_update(KEY_A,p);CHECK(intentN==1);
    for(int i=0;i<100&&intentN;i++)battle_update(0,p);
    CHECK(!intentN&&fail&&bt.handN==2&&bt.e[0].f.hp==43);
    CHECK(!turn_locked());battle_update(KEY_X,p);CHECK(enemyPhase);
    // In a full hand, only the badges follow confirmation order.
    start_battle(ROOM_NORMAL);intro=0;bt.handN=MAX_HAND;bt.energy=9;
    for(int i=0;i<MAX_HAND;i++)bt.hand[i]=C_STRIKE;
    fxTime=44;sel=9;confirm_card();sel=0;confirm_card();sel=4;confirm_card();
    for(int i=0;i<70;i++){volatile Cmd *mark=out;battle_draw_bot();out=mark;}
    CHECK(queued_at(9)==1&&queued_at(0)==2&&queued_at(4)==3&&sel==5);
    for(int i=0;i<MAX_HAND;i++){
        CHECK(fabsf(handX[i]-(41+i*238.f/9))<1);
        bool raised=queued_at(i)||i==sel;
        CHECK(fabsf(handScale[i]-(raised?1.045f:.965f))<.01f);
        if(raised)CHECK(fabsf(handTilt[i])<.01f);
        // Tap the exposed part, including the edges adjacent to queued cards.
        int side=i==sel?0:i<sel?-1:1;
        touchPosition pt={roundf(handX[i]+side*21),roundf(handY[i]+21)};
        CHECK(card_hit(pt)==(queued_at(i)?-1:i));
    }
    CHECK(handY[0]<handY[1]&&handY[9]<handY[8]);
    CHECK(handY[4]<handY[3]-10&&fabsf(handY[4]-handY[5])<1);
    heldKeys=1;battle_update(KEY_TOUCH,(touchPosition){handX[6]+21,handY[6]});
    CHECK(aiming&&sel==6);
    heldKeys=0;battle_update(0,p);CHECK(!aiming&&intentN==3);
    battle_update(KEY_TOUCH,(touchPosition){43,219});CHECK(intentN==2&&!queued_at(4));
    battle_update(KEY_B,p);battle_update(KEY_B,p);CHECK(!intentN&&turn_locked());
    swapXY=true;battle_update(KEY_Y,p);CHECK(!endWarning&&!enemyPhase);swapXY=false;
    fxTime=1;battle_update(KEY_X,p);CHECK(!fxTime&&!endWarning&&!enemyPhase);
    fxTime=1;battle_update(KEY_TOUCH,(touchPosition){258,216});CHECK(!fxTime&&!endWarning&&!enemyPhase);
    // Spamming End Turn must not starve a ready play, even with one card left.
    bt.handN=1;bt.hand[0]=C_DEFEND;sel=0;fxTime=2;bt.energy=1;
    confirm_card();CHECK(intentN==1&&queued_at(0));
    battle_update(KEY_X,p);battle_update(KEY_X,p);
    CHECK(bt.handN==0&&!intentN&&turn_locked()&&!endWarning&&!enemyPhase);
    for(int i=0;i<100&&turn_locked();i++)battle_update(KEY_X,p);
    CHECK(!turn_locked()&&!enemyPhase);
    battle_update(KEY_TOUCH,(touchPosition){258,216});CHECK(enemyPhase);
    for(int k=0;k<MONSTER_COUNT;k++){
        if(k==HEXA||k==COLLECTOR||k==DAGGER||k==BRONZE_ORB)continue;
        for(int form=0;form<=3;form+=3){
            GroundContact g=foe_contact(k,form);
            CHECK(g.span>0&&abs(g.center)+g.stance<50&&g.landing<10);
        }
    }
    // A fading card no longer holds the queue, but every pending strike does.
    {
        unsigned previousTick=tick;
        int oldTempo=tempo;
        for(tempo=0;tempo<3;tempo++){
            start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
            bt.paced=true;bt.handN=1;bt.hand[0]=C_STRIKE;tick=0;
            confirm_card();
            CHECK(turn_locked()&&fxTime==54);
            int frames=0;
            while(turn_locked()&&frames<100){tick++;frames++;battle_update(KEY_X,p);}
            CHECK(!enemyPhase&&!endWarning&&cardTail.left>=11&&cardTail.left<=12);
            CHECK(frames==(tempo==0?52:tempo==1?42:28));
            battle_update(KEY_X,p);CHECK(enemyPhase==ROUND_END);
            start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
            bt.paced=true;bt.handN=1;bt.hand[0]=C_TWIN_STRIKE;
            confirm_card();CHECK(pending_strikes(&bt));
            for(int f=0;turn_locked()&&f<180;f++){
                tick++;battle_update(KEY_X,p);
                CHECK(!endWarning&&!enemyPhase&&(!pending_strikes(&bt)||turn_locked()));
            }
            CHECK(!turn_locked()&&bt.e[0].f.hp==51&&cardTail.left);
        }
        tempo=oldTempo;tick=previousTick;
        int ids[]={C_BLOODLETTING,C_OFFERING,C_HEMOKINESIS,S_JAX};
        int costs[]={3,6,2,3};
        for(int i=0;i<4;i++){
            start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
            bt.p.block=10;bt.hand[0]=ids[i];bt.handN=1;attach_card_animation();
            cardReady=true;battle_update(KEY_A,p);
            CHECK(harm.n==1&&harm.source[0].id==ids[i]&&harm.lost==costs[i]);
            CHECK(!nextWound&&!harm.blocked&&bt.p.hp==80-costs[i]&&bt.p.block==10);
        }
        start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
        bt.handN=3;bt.hand[0]=C_BURN+UPGRADE;bt.hand[1]=bt.hand[2]=C_BURN;
        bt.p.block=3;attach_card_animation();battle_update(KEY_X,p);
        CHECK(show_end_harm()&&harm.n==2&&harm.fire&&harm.lost==5&&harm.blocked==3&&!nextWound);
        CHECK(harm.source[0].copies==2&&harm.source[1].lost==4&&bt.p.hp==75);
        start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
        CHECK(!harm.n&&!fires[0].count);
        bt.hand[0]=C_SHRUG_IT_OFF;bt.handN=1;bt.draw[1]=K_INJURY;
        bt.fire=10;bt.e[0].f.block=3;attach_card_animation();
        cardReady=true;battle_update(KEY_A,p);
        CHECK(fires[0].source==C_FIRE_BREATHING&&fires[0].loss==7&&bt.e[0].f.hp==54&&!damage[1]);
        for(int i=0;i<40;i++)battle_update(0,p);
        CHECK(!fires[0].count);
        start_battle(ROOM_NORMAL);intro=0;video_case(&bt,&run);sel=target=0;
        bt.hand[0]=C_STRIKE;bt.handN=1;bt.e[0].f.hp=1;confirm_card();
        for(int f=0;f<42;f++)battle_update(KEY_X,p);
        CHECK(!cardTail.left&&turn_locked()&&fxTime==12&&!outro);
    }
    // No hold on contact for consecutive attacks, even at fast speed.
    {
        int oldTempo=tempo;
        for(tempo=0;tempo<=2;tempo++){
            set_phase(REPEAT_HIT,24);
            CHECK(fabsf(foe_action_phase(.53f)-.53f)<.001f);
            phaseTime=phaseLength*3/4;
            CHECK(foe_action_phase(.53f)>.7f);
            phaseTime=phaseLength/2;
            CHECK(foe_action_phase(.53f)<.1f);
            phaseTime=phaseLength/4;
            CHECK(foe_action_phase(.53f)>.2f&&foe_action_phase(.53f)<.4f);
            phaseTime=0;
            CHECK(fabsf(foe_action_phase(.53f)-.53f)<.001f);
        }
        tempo=oldTempo;
        bt.eN=3;
        for(int k=6;k<=7;k++){
            Enemy e={.kind=k};
            int w,h;enemy_size(&e,&w,&h);
            CHECK(w==46&&h==71);
        }
    }
    start_battle(ROOM_ELITE);intro=0;video_case(&bt,&run);sel=target=mode=0;
    bt.eN=2;bt.e[1]=bt.e[0];bt.hand[0]=bt.hand[1]=C_STRIKE;
    battle_update(KEY_A,p);battle_update(KEY_A,p);
    battle_update(KEY_A,p);battle_update(KEY_R,p);battle_update(KEY_A,p);
    CHECK(intentN==1&&intents[0].foe==1);
    bt.e[1].alive=false;bt.e[1].f.hp=0;
    for(int i=0;i<100&&intentN;i++)battle_update(0,p);
    CHECK(!intentN&&bt.energy==2&&bt.handN==4&&bt.e[0].f.hp==55);
#ifndef RECORD_DEMO
    run_new(&run);uiLang=0;run.floor=4;enter_map();actTime=0;notice=0;
    scrollY=goalY;map_layer(true);screen();map_layer(false);screen();
    begin_shop();st=ST_MERCHANT;tick=pointTick+45;
    merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();
    start_battle(ROOM_NORMAL);intro=0;bt.eN=1;init_enemy(&bt,bt.e,2,0);
    sel=target=0;bt.hand[0]=C_STRIKE;cardReady=true;
    for(int j=0;j<50;j++){tick++;volatile Cmd*old=out;battle_draw_bot();out=old;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    cardReady=false;bt.hand[0]=C_DEFEND;grab_card(0,(touchPosition){50,140});
    lastTouch=(touchPosition){160,79};aimSince=tick-11;
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    CHECK(drag_live());heldKeys=0;battle_update(0,p);CHECK(!aiming&&!cardReady&&bt.energy==2&&bt.p.block==5);
    enemyIndex=0;actionMove=0;set_phase(WINDUP,38);phaseTime=21;strcpy(eventLine,"Культист   /   Усиление");
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    for(int stage=1;stage<=4;stage++){
        run_new(&run);run.act=stage;run.floor=5;
        begin_shop();st=ST_MERCHANT;tick=pointTick+47;
        merchant_draw(true);screen();art(SLATE,0,0,320,240);merchant_draw(false);screen();
        run.boss=(int[]){0,4,COLLECTOR,REPTOMANCER,HEART_BOSS}[stage];
        start_battle(ROOM_BOSS);intro=0;
        if(stage==3){bt.eN=1;init_enemy(&bt,bt.e,GIANT,0);}
        bt.p.block=8;
        volatile Cmd *first=out;
        battle_draw_top();
        int fronts=0,lifeAfter=0;
        for(volatile Cmd *q=first;q<out;q++){
            if(q->id>=FRONT_BOTTOM&&q->id<=FRONT_BEYOND){
                CHECK(q->id==FRONT_BOTTOM+stage-1&&q->y+q->h==240);fronts++;
            }
            if(fronts&&q->y>=190&&q->y<=205)lifeAfter++;
        }
        CHECK(stage==4?!fronts:fronts==1&&lifeAfter>0);
        screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    }
    run_new(&run);uiLang=0;tempo=1;cardMotion=true;softFx=false;
    start_battle(ROOM_NORMAL);intro=0;bt.burntN=1;sel=mode=0;
    for(int j=0;j<55;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    grab_card(0,(touchPosition){100,147});lastTouch=(touchPosition){45,20};aimSince=tick-10;
    CHECK(drag_live()&&drag_x()==45&&drag_y()==50);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    aiming=false;
    GainBefore inv;
    gain_before(&inv);
    gain_gold(&run,32);take_relic(&run,I_Anchor);*potion_slot(0)=P_PoisonPotion;
    gain_after(&inv,st);
    CHECK(shown_gold()==inv.gold&&arriving(GAIN_ITEM,run.relicN-1)&&arriving(GAIN_BOTTLE,0));
    for(int j=0;j<72;j++){
        tick++;battle_draw_top();draw_gains();screen();screen();
        gain_before(&inv);gain_after(&inv,st);
    }
    CHECK(shown_gold()==run.gold&&!arriving(GAIN_ITEM,run.relicN-1)&&!arriving(GAIN_BOTTLE,0));
    gain_before(&inv);run.gold-=12;*potion_slot(0)=0;gain_after(&inv,st);
    for(int j=0;j<16;j++)CHECK(!gains[j].kind);
    // At zero energy X cards should neither dim End Turn nor cause a prompt.
    // Test both inputs with a mixture of X and unaffordable fixed costs.
    for(int tap=0;tap<2;tap++){
        run_new(&run);start_battle(ROOM_NORMAL);intro=mode=sel=0;swapXY=false;
        bt.energy=0;bt.handN=3;
        bt.hand[0]=C_WHIRLWIND;bt.hand[1]=upgraded(G_SKEWER);bt.hand[2]=C_BASH;
        CHECK(first_playable(&bt)<0);
        bt.energy=1;
        CHECK(first_playable(&bt)==0);
        battle_update(KEY_X,p);CHECK(endWarning&&!enemyPhase);
        battle_update(KEY_B,p);CHECK(!endWarning&&!enemyPhase);
        bt.energy=0;bt.hand[2]=C_ANGER;
        CHECK(first_playable(&bt)==2);
        bt.hand[2]=C_DEFEND|FREE_TURN;CHECK(first_playable(&bt)==2);
        bt.hand[2]=upgraded(W_COLLECT);
        CHECK(first_playable(&bt)<0);
        battle_update(tap?KEY_TOUCH:KEY_X,(touchPosition){260,218});
        CHECK(!endWarning&&enemyPhase);
    }
    // Chemical X still contributes to an explicitly played X card.
    run_new(&run);take_relic(&run,I_ChemicalX);start_battle(ROOM_NORMAL);intro=0;
    bt.energy=0;bt.handN=1;bt.hand[0]=D_REINFORCED_BODY;
    CHECK(first_playable(&bt)<0);
    CHECK(play_card(&bt,0,0)&&bt.p.block==2*card_def(D_REINFORCED_BODY)->block);
    // Confirm only when at least one non-X card is legal at zero energy.
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;mode=0;sel=0;swapXY=false;
    bt.energy=1;bt.handN=2;bt.hand[0]=C_BASH;bt.hand[1]=C_WOUND;
    CHECK(first_playable(&bt)<0);
    for(int j=0;j<60;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_TOUCH,(touchPosition){260,218});CHECK(!endWarning&&enemyPhase);
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;mode=sel=0;
    bt.energy=0;bt.handN=2;bt.hand[0]=C_BASH;bt.hand[1]=C_ANGER;
    CHECK(first_playable(&bt)==1);
    for(int j=0;j<60;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_X,p);CHECK(endWarning&&!enemyPhase);
    screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    battle_update(KEY_B,p);CHECK(!endWarning&&!enemyPhase);
    bt.p.net=1;CHECK(first_playable(&bt)<0);bt.p.net=0;
    bt.hand[1]=C_DEFEND|FREE_TURN;CHECK(first_playable(&bt)==1);
    bt.hand[0]=C_CLASH;bt.hand[1]=C_DEFEND;CHECK(first_playable(&bt)<0);
    bt.hand[0]=G_GRAND_FINALE;bt.drawN=2;CHECK(first_playable(&bt)<0);
    bt.drawN=0;CHECK(first_playable(&bt)==0);
    bt.hand[0]=C_ANGER;bt.hand[1]=K_NORMALITY;bt.cardsThisTurn=3;CHECK(first_playable(&bt)<0);
    bt.handN=1;bt.cardsThisTurn=6;take_relic(&run,I_VelvetChoker);CHECK(first_playable(&bt)<0);
    bt.handN=0;bt.energy=3;swapXY=true;battle_update(KEY_Y,p);CHECK(!endWarning&&enemyPhase);
    seenHints=0;selectedSilent=0;variant=useSeed=0;new_run();CHECK(run.hints==3);
    tutorial=1;hint_update(KEY_A,p);new_run();CHECK(run.hints==2);
    tutorial=2;for(int i=0;i<3;i++)hint_update(KEY_A,p);
    selectedSilent=1;new_run();CHECK(!run.hints&&!tutorial);
    seenHints=0;tutorial=1;run.hints=3;hint_update(KEY_B,p);new_run();CHECK(!run.hints&&!tutorial);
    run_new(&run);start_battle(ROOM_NORMAL);intro=0;uiLang=0;mode=0;deckOpen=false;
    bt.eN=1;init_enemy(&bt,bt.e,6,40);target=0;sel=0;bt.hand[0]=C_ANGER;
    glossary_draw(C_ANGER);screen();screen();
    uiLang=1;CardText colored;
    bt.p.str=3;printed_text(&colored,&bt,C_STRIKE,0);
    CHECK(colored.count==1&&colored.span[0].color==0xaaff61);
    bt.p.str=-2;printed_text(&colored,&bt,C_STRIKE+UPGRADE,0);
    CHECK(colored.count==1&&colored.span[0].color==0xff8980);
    CHECK(strchr(tr(RELICS[I_Lantern].desc),'@'));
    take_relic(&run,I_Lantern);item=run.relicN-1;mode=2;
    gain_before(&inv);bt.p.hp-=7;gain_after(&inv,st);
    CHECK(hpFlash&&hpTint==0xff554c);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    gain_before(&inv);bt.p.hp+=4;gain_after(&inv,st);
    CHECK(hpFlash&&hpTint==0x74ff87);mode=0;swapXY=false;
    for(int j=0;j<60;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    uiLang=0;take_relic(&run,I_PotionBelt);CHECK(slots(&run)==5);
    reset_page(LIST,"");give(GOODS_POTION,P_PoisonPotion);
    for(int j=0;j<5;j++)*potion_slot(j)=1+j;
    reward_update(KEY_A,p);CHECK(page==SWAP);
    reward_update(KEY_TOUCH,(touchPosition){102,170});CHECK(swapIndex==4&&page==SWAP);
    reward_update(KEY_TOUCH,(touchPosition){102,170});CHECK(page==SWAP&&*potion_slot(4)==5);
    hpFlash=0;reward_draw_top();screen();art(SLATE,0,0,320,240);reward_draw_bot();screen();
    reward_update(KEY_A,p);CHECK(*potion_slot(4)==P_PoisonPotion&&*potion_slot(0)==1);
    open_browser(LIBRARY);library_page(0);CHECK(grid_max()>0);
    browser_update(KEY_TOUCH,(touchPosition){315,34});CHECK(thumbDrag&&!gridY);
    heldKeys=KEY_TOUCH;browser_update(0,(touchPosition){286,192});CHECK(gridY==grid_max());
    browser_update(0,(touchPosition){315,30});CHECK(!gridY);
    heldKeys=0;browser_update(0,p);CHECK(!gridDrag&&!thumbDrag);
    browser_update(KEY_TOUCH,(touchPosition){315,34});heldKeys=KEY_TOUCH;
    browser_update(0,(touchPosition){310,104});CHECK(gridY>0&&gridY<grid_max());
    screen();art(SLATE,0,0,320,240);deck_draw();screen();
    heldKeys=0;browser_update(0,p);deckOpen=false;
    // Measure all potion names and effects with the on-device wrapping algorithm.
    for(int lang=0;lang<LANG_COUNT;lang++){
        uiLang=lang;
        {
            char base[384],plus[384];
            localized_card(NULL,C_BURN,0,base,sizeof base);
            localized_card(NULL,C_BURN+UPGRADE,0,plus,sizeof plus);
            CHECK(strcmp(base,plus)&&strcmp(tr(card_def(C_BURN)->name),tr(card_def(C_BURN+UPGRADE)->name)));
            localized_card(NULL,C_FIRE_BREATHING,0,base,sizeof base);
            localized_card(NULL,C_FIRE_BREATHING+UPGRADE,0,plus,sizeof plus);
            CHECK(strstr(base,"6")&&strstr(plus,"10"));
        }
        for(int j=1;j<P_END;j++){
            const char *name=POTIONS[j].name,*desc=POTIONS[j].desc;
            size_t len=strlen(tr(name));
            if(fit_text(name,NULL,0,0,0,swapLabel,WHITE,false).consumed!=len)return 10000+100*lang+j;
            if(fit_text(name,NULL,0,0,0,swapTitle,WHITE,false).consumed!=len)return 20000+100*lang+j;
            if(fit_text(desc,NULL,0,0,0,swapEffect,WHITE,false).consumed!=strlen(tr(desc)))return 30000+100*lang+j;
        }
        CHECK(uiLang==lang);
        if(lang){
            bt.p.str=2;printed_text(&colored,&bt,C_STRIKE,0);
            CHECK(colored.count&&colored.span[0].color==0xaaff61);
            bt.p.str=-2;printed_text(&colored,&bt,C_STRIKE,0);
            CHECK(colored.count&&colored.span[0].color==0xff8980);
        }
    }
    uiLang=1;glossary_draw(C_SEEING_RED);screen();screen();
    uiLang=0;run_new(&run);take_relic(&run,I_Lantern);take_relic(&run,I_PotionBelt);
    run.floor=2;enter_map();notice=actTime=mode=0;saved=true;deckOpen=false;
    map_layer(true);screen();map_layer(false);screen();
    run.act=2;cardMotion=true;softFx=false;start_battle(ROOM_NORMAL);intro=0;target=sel=0;bt.eN=3;
    init_enemy(&bt,bt.e,COLLECTOR,282);
    for(int j=1;j<3;j++)init_enemy(&bt,bt.e+j,TORCH,40);
    for(int j=0;j<15;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    for(int j=0;j<35;j++){volatile Cmd *mark=out;tick++;battle_draw_bot();out=mark;}
    bt.pick=PICK_DISCARD;bt.options[0]=2;bt.optionN=bt.remaining=1;
    int tossed=bt.hand[2];CHECK(choose_card(&bt,0));CHECK(tosses[0].span&&tosses[0].id==tossed);
    for(int j=0;j<10;j++)tick_cards();
    run.act=4;bt.eN=1;init_enemy(&bt,bt.e,HEART_BOSS,750);
    battle_draw_top();screen();art(SLATE,0,0,320,240);battle_draw_bot();screen();
    run.act=1;init_enemy(&bt,bt.e,4,240);bt.e[0].move=0;
    FoePose prevPose[MAX_ENEMIES]={foe_pose(0)};int prevHP[MAX_ENEMIES+1]={0,240};
    bt.e[0].f.hp=230;bt.shift=20;observe_foes(prevPose,1,prevHP);CHECK(motion[0].guard>0);
    battle_draw_top();screen();screen();
    bt.e[0].move=4;observe_foes(prevPose,1,prevHP);CHECK(motion[0].change>0);
    bt.e[0].alive=false;bt.e[0].f.hp=0;observe_foes(prevPose,1,prevHP);
    CHECK(motion[0].death>0);trail[1]=(HealthTrail){230,duration(37)};
    for(int j=0;j<19;j++){tick_foes();advance_notices();}
    battle_draw_top();screen();screen();
    for(int j=0;j<60;j++)tick_foes();CHECK(!motion[0].death);
    init_enemy(&bt,bt.e,SLIME_BOSS,67);prevPose[0]=foe_pose(0);
    init_enemy(&bt,bt.e,SPIKE_L,67);init_enemy(&bt,bt.e+1,13,67);
    bt.e[0].newborn=bt.e[1].newborn=true;bt.eN=2;
    observe_foes(prevPose,1,prevHP);CHECK(motion[0].parent&&motion[1].split&&!motion[1].parent);
    for(int j=0;j<duration(19);j++)tick_foes();
    battle_draw_top();screen();screen();
    // Exercise presentation independently of damage, cost and RNG tests.
    // Draw into scratch space after the last captured screen.
    run_new(&run);start_battle(ROOM_NORMAL);intro=outro=0;bt.eN=1;
    init_enemy(&bt,bt.e,6,50);
    int attacksDrawn=0,enemyHits=0;
    for(int card=0;card<CARD_TOTAL;card++){
        if(CARDS[card].type==T_STATUS)continue;
        if(CARDS[card].type==T_ATTACK)attacksDrawn++;
        for(int level=0;level<2;level++){
            played=card+level*UPGRADE;playedCost=card_def(played)->cost;
            bt.hitCount=1;bt.hitCard[0]=card;bt.hitTarget[0]=CARDS[card].targeted||CARDS[card].all?0:-1;bt.hitDamage[0]=0;
            fxSpan=54;fxStep=0;waveAge=2;
            for(int age=8;age<=40;age+=16){
                volatile Cmd *mark=out;
                fxTime=fxSpan-age-9;card_fx(113);
                CHECK(out>mark&&out-mark<256);
                for(volatile Cmd *c=mark;c<out;c++){
                    CHECK(c->id<ART_COUNT&&isfinite(c->x)&&isfinite(c->y)&&isfinite(c->opacity));
                }
                out=mark;
            }
        }
    }
    CHECK(attacksDrawn==122);
    bt.electro=bt.constrict=bt.lessDraw=bt.hex=bt.dup=bt.tempDex=1;
    Condition iconList[64];int iconCount=conditions(NULL,iconList);
    const int expectedIcons[]={POW_mastery,POW_constricted,POW_lessdraw,POW_hex,POW_doubleTap,POW_flex};
    for(int j=0;j<6;j++){
        bool found=false;
        for(int z=0;z<iconCount;z++)if(iconList[z].icon==expectedIcons[j])found=true;
        CHECK(found);
    }
    fxTime=0;enemyIndex=0;hitIndex=1;phaseLength=38;
    for(int kind=0;kind<MONSTER_COUNT;kind++){
        bt.e[0].kind=kind;bt.e[0].alive=true;
        for(int j=0;j<ENEMIES[kind].moveN;j++){
            if(ENEMIES[kind].moves[j].type!=M_ATTACK)continue;
            enemyHits++;actionMove=bt.e[0].move=j;
            volatile Cmd *mark=out;
            enemyPhase=WINDUP;phaseTime=3;incoming_fx(113);
            enemyPhase=RECOVER;phaseTime=33;incoming_fx(113);
            CHECK(out>mark&&out-mark<256);
            for(volatile Cmd *c=mark;c<out;c++){
                CHECK(c->id<ART_COUNT&&isfinite(c->x)&&isfinite(c->y)&&isfinite(c->opacity));
            }
            out=mark;
        }
    }
    CHECK(enemyHits==122);
    run_defect(&run);start_battle(ROOM_NORMAL);intro=0;bt.eN=1;
    init_enemy(&bt,bt.e,3,86);sel=target=0;
    for(int sample=0;sample<4;sample++){
        played=((int[]){D_HYPER_BEAM,D_BLIZZARD,D_RAINBOW,D_CLAW})[sample];
        bt.hitCount=1;bt.hitCard[0]=played;bt.hitTarget[0]=sample==2?-1:0;bt.hitDamage[0]=0;
        fxTime=33;fxSpan=54;fxStep=0;waveAge=2;enemyPhase=PLAYER;
        battle_draw_top();screen();screen();
    }
    {
        uiLang=0;cardMotion=true;gainPaused=false;
        run_new(&run);run.floor=4;run.potions[0]=P_FairyPotion;run.potions[1]=P_BlockPotion;
        take_relic(&run,I_PotionBelt);
        for(int i=3;i<15;i++)take_relic(&run,i);
        start_battle(ROOM_NORMAL);intro=enemyPhase=0;open_items();
        CHECK(item==run.relicN+1&&run.potions[1]==P_BlockPotion);
        screen();art(SLATE,0,0,320,240);details();screen();
        battle_update(KEY_DDOWN,p);CHECK(item==0);
        for(int i=0;i<10;i++)battle_update(KEY_DRIGHT,p);
        CHECK(item==10&&relic_start()==9);
        screen();art(SLATE,0,0,320,240);details();screen();
        battle_update(KEY_DUP,p);CHECK(item==run.relicN+1);
        battle_update(KEY_A,p);CHECK(!run.potions[1]&&!mode);
        run_new(&run);run.floor=5;begin_event(false);
        eventId=FORGE;prepare_extra();event_options();event_update(KEY_A,p);
        GainBefore snap;gain_before(&snap);browser_update(KEY_A,p);gain_after(&snap,ST_EVENT);
        CHECK(upgradeFx.n==1&&LEVEL(run.deck[0])==1);
        upgradeFx.age=upgradeFx.len/2;
        event_draw(true);draw_upgrade();screen();screen();
        #define VISIT(id) do{begin_event(false);eventId=(id);prepare_extra();event_options();}while(0)
        #define ROOM_SHOT() do{event_draw(true);screen();art(SLATE,0,0,320,240);event_draw(false);screen();}while(0)
        VISIT(MATCH_GAME);
        event_update(KEY_A,p);CHECK(!mini.playing&&extraField==0);event_update(KEY_A,p);CHECK(mini.playing&&mini.attempts==5);
        event_update(KEY_TOUCH,(touchPosition){36,27});CHECK(mini.first==0);
        ROOM_SHOT();
        int second=1;while(second<12&&mini.cards[second]!=mini.cards[0])second++;
        CHECK(second<12);
        mini.cursor=second;event_update(KEY_A,p);int deckBefore=run.deckN;
        for(int i=0;i<mini.span;i++)event_update(0,p);
        CHECK(mini.attempts==4&&mini.gone&&run.deckN==deckBefore+1);
        VISIT(WHEEL_GAME);CHECK(mini.playing&&!mini.spinning);ROOM_SHOT();
        heldKeys=KEY_TOUCH;event_update(KEY_TOUCH,(touchPosition){160,20});
        event_update(0,(touchPosition){161,21});heldKeys=0;event_update(0,p);
        CHECK(!mini.spinning&&!mini.drag);
        heldKeys=KEY_TOUCH;event_update(KEY_TOUCH,(touchPosition){160,20});
        event_update(0,(touchPosition){213,44});heldKeys=0;event_update(0,p);
        CHECK(mini.spinning&&mini.sweep>0);
        VISIT(WHEEL_GAME);heldKeys=KEY_TOUCH;event_update(KEY_TOUCH,(touchPosition){160,20});
        event_update(0,(touchPosition){107,44});heldKeys=0;event_update(0,p);
        CHECK(mini.spinning&&mini.sweep<0);
        VISIT(WHEEL_GAME);mini.prize=0;event_update(KEY_A,p);
        for(int i=0;i<mini.span;i++)event_update(KEY_A,p);
        CHECK(mini.landed&&mini.playing);
        ROOM_SHOT();
        int money=run.gold;event_update(KEY_A,p);
        CHECK(run.gold==money+100&&resultPage);
        VISIT(SHROOMS);event_update(KEY_A,p);CHECK(roomStep==1);event_update(KEY_A,p);CHECK(st==ST_BATTLE&&bt.eN==3&&bt.e[2].kind==10);
        VISIT(ARENA);event_update(KEY_A,p);event_update(KEY_A,p);
        CHECK(st==ST_BATTLE&&room==ROOM_SLAVERS&&bt.eN==2);
        bt.e[0].alive=bt.e[1].alive=false;settle_battle();
        CHECK(st==ST_EVENT&&roomStep==2&&optionCount==2);
        ROOM_SHOT();eventSel=1;event_update(KEY_A,p);CHECK(room==ROOM_ARENA&&bt.e[0].kind==TASKMASTER);
        VISIT(SKULL);event_update(KEY_A,p);eventSel=2;int health=run.hp;
        event_update(KEY_A,p);CHECK(skullPrice[2]==7&&run.hp==health-6);eventSel=3;
        event_update(KEY_A,p);CHECK(resultPage&&run.hp==health-12);
        VISIT(STONE);event_update(KEY_A,p);eventSel=2;event_update(KEY_A,p);CHECK(st==ST_REWARD&&lootN==3);
        VISIT(DESIGNER);event_update(KEY_A,p);money=run.gold;eventSel=2;
        event_update(KEY_A,p);CHECK(deckOpen);browser_update(KEY_B,p);CHECK(run.gold==money&&!deckOpen);
        event_update(KEY_A,p);browser_update(KEY_A,p);CHECK(run.gold==money-deal_price(2)&&resultPage);
        run_new(&run);run.floor=6;run.hp=70;
        VISIT(GHOSTS);event_update(KEY_A,p);CHECK(run.deckN==15&&run.maxhp==40&&run.hp==40&&run.deck[10]==S_APPARITION);
        run_new(&run);run.floor=7;VISIT(VAMPIRES);event_update(KEY_A,p);
        CHECK(run.maxhp==56&&run.deckN==10&&run.deck[5]==S_BITE);
        run_new(&run);run.floor=8;VISIT(AUGMENTER);eventSel=1;event_update(KEY_A,p);
        browser_update(KEY_A,p);browser_update(KEY_B,p);CHECK(run.deck[0]==C_STRIKE);
        event_update(KEY_A,p);browser_update(KEY_A,p);browser_update(KEY_A,p);
        CHECK(run.deck[0]!=C_STRIKE&&run.deck[1]!=C_STRIKE&&resultPage);
        VISIT(TOME);for(int j=0;j<5;j++)event_update(KEY_A,p);
        CHECK(run.hp==64&&run.relicN==2&&resultPage);
        run_new(&run);run.floor=4;VISIT(BLOOM);eventSel=1;event_update(KEY_A,p);
        CHECK(LEVEL(run.deck[9])&&has_relic(&run,I_MarkOfBloom));
        start_battle(ROOM_NORMAL);bt.p.hp=10;heal_battle(&bt,8);CHECK(bt.p.hp==10);
        // A stored card may have been left by another character in a seeded run.
        run_new(&run);run.floor=3;
        int giftsByHero[]={C_IMMOLATE,G_CATALYST,D_ECHO_FORM,W_ALPHA};
        for(int h=0;h<4;h++){
            int id=giftsByHero[h]+UPGRADE;
            run.variant=2;CHECK(write_note(id));
            run.variant=0;run.unlocks[h]=1;
            CHECK(!extra_allowed(NOTE)&&read_note()==id);
            run.unlocks[h]=6;CHECK(extra_allowed(NOTE)&&read_note()==id);
        }
        CHECK(write_note(C_IRON_WAVE));
        run_watcher(&run);run.unlocks[3]=1;
        int exclude[CARD_TOTAL];
        for(int j=0;j<CARD_TOTAL;j++)exclude[j]=j;
        int fallback=room_card(W_ALPHA,W_BETA,R_RARE,exclude,CARD_TOTAL,0);
        CHECK(pool_card(&run,fallback)&&fallback>=W_ALPHA&&fallback<W_BETA&&CARDS[fallback].rarity==R_RARE);
        run_new(&run);run.floor=3;VISIT(NOTE);event_update(KEY_A,p);event_update(KEY_A,p);
        browser_update(KEY_A,p);CHECK(run.deckN==10&&run.deck[9]==C_IRON_WAVE&&noteCard==C_STRIKE);
        run_new(&run);run.hp=38;run.floor=4;start_battle(ROOM_NORMAL);
        bt.eN=1;init_enemy(&bt,bt.e,3,80);bt.handN=3;
        bt.hand[0]=S_BITE;bt.hand[1]=S_APPARITION;bt.hand[2]=upgraded(S_JAX);
        CHECK(play_card(&bt,0,0)&&bt.p.hp==40&&bt.e[0].f.hp==73);
        CHECK(play_card(&bt,0,0)&&bt.intangible==1);
        CHECK(play_card(&bt,0,0)&&bt.p.str==3);
        take_relic(&run,I_Nilry);take_relic(&run,I_Necronomicon);take_relic(&run,I_Enchiridion);
        start_battle(ROOM_NORMAL);bt.eN=1;init_enemy(&bt,bt.e,3,80);
        CHECK(bt.handN==6&&card_def(bt.hand[5])->type==T_POWER&&card_cost(&bt,bt.hand[5])==0);
        bt.hand[0]=C_BLUDGEON;bt.paced=false;CHECK(play_card(&bt,0,0)&&bt.e[0].f.hp==16);
        CHECK(request_retain(&bt)&&bt.pick==PICK_DRAFT);int remain=bt.drawN;
        CHECK(choose_card(&bt,0)&&bt.drawN==remain+1&&!request_retain(&bt));
        run_new(&run);run.floor=7;run.act=2;run.potions[0]=P_BlockPotion;take_relic(&run,I_PotionBelt);
        for(int i=MATCH_GAME;i<EVENT_COUNT;i++){
            VISIT(i);CHECK(optionCount>=1&&optionCount<=4);
            CHECK(*event_line(-1)&&*event_line(extraField));
        }
        for(int floor=1;floor<16;floor++){
            for(int j=0;j<count_at(floor);j++)CHECK(nx(floor,j)>=71&&nx(floor,j)<=249);
        }
        for(int sector=0;sector<6;sector++){
            run_new(&run);run.floor=4;run.hp=50;
            VISIT(WHEEL_GAME);mini.prize=sector;spin_wheel(sector%2?-.25f:.32f);
            for(int j=0;j<mini.span;j++)event_update(0,p);
            CHECK(mini.landed&&fabsf(mini.angle+sector*1.04719755f)<.001f);
            event_update(KEY_A,p);
            if(sector==0){CHECK(run.gold==199);}
            if(sector==1){CHECK(st==ST_REWARD&&lootN==1&&loot[0].type==GOODS_RELIC);reward_update(KEY_A,p);CHECK(run.relicN==2);}
            if(sector==2){CHECK(run.hp==run.maxhp);}
            if(sector==3){CHECK(run.deck[10]==K_DECAY);}
            if(sector==4){CHECK(deckOpen);browser_update(KEY_A,p);CHECK(run.deckN==9);}
            if(sector==5){CHECK(run.hp==42);}
        }
        #include "event_checks.inc"
        #include "scene_checks.inc"
        #undef VISIT
        #undef ROOM_SHOT
    }
#endif
    #include "dimension_checks.inc"
    // First clears in a non-roster order. Partial runs, repeats, Watcher and
    // custom games may not award another piece of the permanent sigil.
    journal=(Journal){0};uiLang=0;
    for(int trial=0;trial<7;trial++){
        int hero=((int[]){2,2,3,0,1,1,0})[trial];
        unsigned expected=((unsigned[]){4,0,0,1,0,2,0})[trial];
        run_new(&run);run.silent=hero;run.variant=trial==4?2:0;
        run.seenEvents|=trial%2?RUBY|SAPPHIRE:0;
        enter_act(&run,3);run.floor=16;run.boss=TIME_EATER;
        int gold=run.gold,n=run.deckN,relics=run.relicN;
        start_battle(ROOM_BOSS);intro=0;bt.e[0].alive=false;
        after_battle();settle_battle();
        CHECK(st==ST_SPIRE&&!spire.passage&&run.floor==17);
        CHECK(gold==run.gold&&n==run.deckN&&relics==run.relicN);
        int points=spire.score;
        heldRun=false;continue_run();CHECK(st==ST_SPIRE&&spire.score==points);
        for(int f=0;f<600&&st==ST_SPIRE;f++)spire_update(KEY_A,p);
        CHECK(won&&st==ST_OVER);
        begin_result(ST_SPIRE);
        CHECK(finalPoints==points&&points>0&&spireNewKey==expected);
        CHECK(keys_enabled()==(trial>=5));
        if(expected){
            CHECK(unlockedLevel==1);
            for(int f=0;f<67;f++)result_input(KEY_A,p);
            CHECK(spireNewKey==expected);
            for(int f=0;f<90;f++)if(spireNewKey)result_input(0,p);
            CHECK(!spireNewKey&&st==ST_OVER);
        }
    }
    return 0;
}
void sprite_fade(int id,float x,float y,float w,float h,float alpha){paint(10000+id,x,y,fabsf(w),h,w<0?100:0,0xffffff,alpha);}

#endif
