// START is processed before every screen, including a pending card choice.
// Returning to the title keeps the live room and all queues in RAM.
enum Overlay { NO_MENU, PAUSED, OPTIONS, CONFIRM_NEW, CONFIRM_QUIT, HISTORY, SEED_ENTRY, HERO_PICK, COLLECTION, CONTROLS, MODES, CATALOG, PREFERENCES, ABOUT_GAME, RULES };
static enum Overlay overlay;
static bool heldRun,heldShop,quitGame;
static State heldState;
static int heldBrowser,heldIndex,menuSel,heldInspect,heldGrid;
static bool heldGlossary;
static unsigned heldTick,menuClock,selectedAt;
static int selectedSilent,chosenLevel,variant;
static unsigned panelAt;
static enum Overlay parent;
static int tutorial,sliderDrag;
static unsigned seenHints;
enum { HINT_MAP=1u, HINT_BATTLE=2u, HINT_POTION=4u, HINT_RELIC=8u,
       ITEM_HINTS=HINT_POTION|HINT_RELIC, ALL_HINTS=HINT_MAP|HINT_BATTLE|ITEM_HINTS, ITEM_TUTORIAL=5 };
typedef struct {unsigned flag;int id;} ItemHint;
static ItemHint pendingHints[2];
static int pendingHintN;
static const char *const diffLabels[]={"Обычный","Больше элит","Атаки обычных врагов сильнее","Атаки элиты сильнее","Атаки боссов сильнее","Меньше лечения между актами","Начните с потерей ОЗ",
    "У обычных врагов больше ОЗ",
    "У элиты больше ОЗ",
    "У боссов больше ОЗ",
    "В стартовой колоде есть проклятие",
    "На одно место для зелий меньше",
    "Улучшенные карты встречаются реже",
    "Боссы дают меньше золота",
    "Меньше максимальных ОЗ",
    "Более суровые события",
    "Цены в магазинах выше",
    "Новая тактика обычных врагов",
    "Новая тактика элиты",
    "Новая тактика боссов",
    "Два босса подряд в третьем акте"};
static unsigned day_number(void){
#ifdef UI_TEST
    return 45001u;
#else
    return (unsigned)(osGetTime()/86400000ULL);
#endif
}
static unsigned seed_for_day(unsigned day){return mix(day^0x53706972u);}
static unsigned daily_seed(void){return seed_for_day(day_number());}
static unsigned selectedDay;
static RuleMask customRules;
static int pausedRule;
static int ruleIndex,historyTab,profileHero,badgeIndex,detailPage,seedLevel;
static bool customEditor,useSeed,ascend;
static const char* hero_label(int id){
    return id==4?slot5_name():id==3?"Созерцательница":id==2?"Дефект":id==1?"Безмолвная":"Латоносец";
}
// compact the roster without changing the persistent hero IDs
static bool slot5_allowed(void){return slot5_present()&&!variant&&!useSeed;}
static int roster(int ids[5]){
    int n=0;
    for(int i=0;i<4;i++)if(hero_open(i))ids[n++]=i;
    if(slot5_allowed())ids[n++]=4;
    return n;
}
static int portrait_x(int n,int i){return 160+(2*i+1-n)*(n==5?31:35);}
static int levelPreview=1;
static void choose_hero(int id){
    if(id==4?!slot5_allowed():(variant!=1&&!hero_open(id)))id=0;
    selectedSilent=id;selectedAt=menuClock;chosenLevel=0;levelPreview=1;
    sound(id==4?S_HM_GUN:id==3?S_WATCHER:S_IRON+id);
}
static int level_cap(void){return useSeed?MAX_ASCENSION:hero_level(selectedSilent);}
static void preview_level(int level){
    chosenLevel=(int)clamp(level,0,level_cap());
    levelPreview=chosenLevel?chosenLevel:1;
}
static void level_check(int x,int y,bool checked){
    art(OPT_toggleButtonBase,x,y,24,20);
    if(checked)art(OPT_toggleButtonOverlay2,x,y,24,20);
}
static bool level_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    bool toggle=(k&KEY_X)||(tap&&in(p,25,111,24,20));
    int step=(k&KEY_DUP)||(tap&&in(p,264,108,32,26))?1:
             (k&KEY_DDOWN)||(tap&&in(p,175,108,29,26))?-1:0;
    if(!toggle&&!step)return false;
    int cap=level_cap();
    if(!cap){sound(S_REJECT);return true;}
    if(toggle)chosenLevel=chosenLevel?0:levelPreview;
    else{
        levelPreview=1+(levelPreview-1+step+cap)%cap;
        if(chosenLevel)chosenLevel=levelPreview;
    }
    sound(S_CLICK);
    return true;
}
#ifndef UI_TEST
#define OPTIONS_FILE RUN_DIR "/options.bin"
static int console_language(void){
    // Indices in languages.h, in libctru CFG_LANGUAGE order.
    static const u8 languages[]={20,1,3,2,5,4,23,22,10,6,0,24};
    u8 code=CFG_LANGUAGE_EN;
    if(R_SUCCEEDED(cfguInit())){
        if(R_FAILED(CFGU_GetSystemLanguage(&code)))code=CFG_LANGUAGE_EN;
        cfguExit();
    }
    return code<sizeof languages?languages[code]:1;
}
static void load_options(void){
    uiLang=console_language();
    FILE*f=fopen(OPTIONS_FILE,"rb");
    if(!f)return;
    unsigned char data[12]={0};
    size_t n=fread(data,1,sizeof data,f);
    if(((n==5&&data[0]==7)||(n==7&&data[0]==8)||(n==8&&data[0]==9)||(n==10&&data[0]==10)||(n==11&&data[0]==11)||(n==12&&data[0]==12))&&data[1]<3&&data[2]<6&&data[3]<2&&data[4]<2){
        tempo=data[1];volume=data[2];softFx=data[3];shake=data[4];
        wideBattle=n==12&&data[11]==1;
        if(n>=11)seenHints=data[10]&ALL_HINTS;
        if(n>=10){swapXY=data[8]==1;reverseLR=data[9]==1;}
        if(n>=8&&data[7]<6)musicVolume=data[7];
        if(n>=7&&data[5]<LANG_COUNT&&data[6]<2){uiLang=data[5];cardMotion=data[6];}
    }
    fclose(f);
}
static bool optionsError;
static void save_options(void){
    mkdir("sdmc:/3ds",0777);mkdir(RUN_DIR,0777);
    FILE*f=fopen(OPTIONS_FILE,"wb");
    optionsError=!f;
    if(f){
        unsigned char data[12]={12,tempo,volume,softFx,shake,uiLang,cardMotion,musicVolume,swapXY,reverseLR,seenHints,wideBattle};
        optionsError=fwrite(data,1,sizeof data,f)!=sizeof data;
        if(fclose(f))optionsError=true;
    }
}
#else
#define optionsError false
#define save_options() ((void)0)
#endif
#include "opening.inc"
static void change_menu(enum Overlay next){
    if((next==NO_MENU)!=(overlay==NO_MENU)){
        logoStart=title_opacity();logoAt=menuClock;
    }
    if(next==ABOUT_GAME)credits_begin();
    if(next==PAUSED&&run.modifiers)pausedRule=__builtin_ctzll(run.modifiers);
    overlay=next;menuSel=0;panelAt=menuClock;
    if(next==HISTORY)historyTab=profileHero=badgeIndex=detailPage=0;
    if(next==MODES){customRules=0;customEditor=false;variant=0;useSeed=false;}
    if(next>=MODES&&next<=PREFERENCES)parent=next;
    if(next==HERO_PICK)choose_hero(selectedSilent);else sound(S_CLICK);
}
static void return_title(void){
    heldRun=st!=ST_OVER;
    resume=heldRun;
    if(heldRun){
        heldState=st;heldShop=shop;heldTick=tick;
        heldBrowser=deckOpen?browserKind:-1;
        heldIndex=deckIndex;heldGlossary=glossaryOpen;heldInspect=inspectKind;heldGrid=gridY;
    }
    deckOpen=aiming=dragging=false;shop=false;
    st=ST_TITLE;change_menu(NO_MENU);
}
#include "draft33.inc"
static void continue_run(void){
    if(slot5_run(&run)&&!slot5_present()){sound(S_REJECT);return;}
    // Previous previews forced every ordinary DLC run into practice mode.
    if(slot5_run(&run)&&run.variant==2&&!run.modifiers){
        run.variant=0;progress_snapshot(&run);
    }
    if(run.draftTurn){heldRun=false;draft_open(false);return;}
    if(!heldRun){
        if(run.act==3&&run.floor==17)spire_start();
        else if(run.secondBoss)start_battle(ROOM_BOSS);
        else{
            open_map_checkpoint(pendingRewards.tag==LOOT_TAG||pendingRewards.tag==STORE_TAG);
            int lane=(int)run.resumeLane-1;
            run.resumeLane=0;
            if(lane>=0&&lane<choiceN&&available(lane)){
                mapSel=lane;saved=true;take_node(choice[lane]);
            }
        }
        return;
    }
    st=heldState;heldRun=false;tick=heldTick;
    if(st==ST_EVENT){if(resultPage)event_report();else event_options();}
    shop=st==ST_REWARD&&(page==STORE||(page==SWAP&&heldShop));
    if(heldBrowser>=0){open_browser(heldBrowser);deckIndex=heldIndex;gridY=clamp(heldGrid,0,grid_max());glossaryOpen=heldGlossary;inspectKind=heldInspect;}
}
static unsigned seedValue;

static int digit,historyIndex;
static int recent_count(void){return journal.total>HISTORY_LIMIT?HISTORY_LIMIT:(int)journal.total;}
// Added cards use a separate stream so opening the preview or changing an
// unrelated relic cannot reroll the opening deck or the next encounter.
static void starting_cards(int first,int end,int copies,int rolls,unsigned salt){
    int pool[CARD_TOTAL],n=0;
    bool neutral=first==C_APOTHEOSIS;
    for(int id=neutral?first:0;id<(neutral?end:W_BETA);id++){
        if(!neutral&&!colour_allowed(&run,id))continue;
        if(card_def(id)->rarity<=R_RARE&&card_def(id)->type!=T_STATUS&&pool_card(&run,id))pool[n++]=id;
    }
    for(int j=0;j<rolls&&n;j++){
        int at=mix(run.seed^salt^(j*0x9e3779b9u))%n;
        for(int k=0;k<copies;k++)add_opening_card(&run,pool[at]);
        if(first==C_APOTHEOSIS)pool[at]=pool[--n];
    }
}
static void apply_opening_rules(void){
    int first=color_first(&run),end=color_end(&run);
    // Ascender's Bane stays at index zero even in replacement decks.
    int keep=run.difficulty>=10;
    if(daily_has(&run,MOD_CHIMERA)){
        static const int chimera[]={C_BASH,G_SURVIVOR,D_ZAP,W_ERUPTION,
            C_STRIKE,G_STRIKE,D_STRIKE,C_DEFEND,G_DEFEND,W_DEFEND};
        run.deckN=keep;
        for(int j=0;j<10;j++)add_opening_card(&run,chimera[j]);
    }else if(daily_has(&run,MOD_INSANITY)){
        run.deckN=keep;
        starting_cards(first,end,1,50,0x513ac21bu);
    }else if(daily_has(&run,DAILY_SHINY)){
        run.deckN=keep;
        for(int i=first;i<end;i++)if(card_def(i)->rarity==R_RARE)add_opening_card(&run,i);
    }
    if(daily_has(&run,MOD_FAMILY)){
        int id=(int[]){C_ANGER,G_SLICE,D_CLAW,W_FLURRY_OF_BLOWS}[run.silent];
        for(int i=0;i<4;i++)add_opening_card(&run,id);
    }
    if(daily_has(&run,MOD_ALLSTAR))starting_cards(C_APOTHEOSIS,G_A_THOUSAND_CUTS,1,5,0xdb71084u);
    if(daily_has(&run,MOD_SPECIALIZED))starting_cards(first,end,5,1,0xaca623fu);
    if(daily_has(&run,MOD_RICH))run.gold+=250;
    if(daily_has(&run,MOD_CURSED)){
        run.relicN=0;
        take_relic(&run,I_CursedKey);take_relic(&run,I_DarkstonePeriapt);take_relic(&run,I_DuVuDoll);
    }
    if(daily_has(&run,MOD_CHAOS))take_relic(&run,I_FrozenEye);
    if(daily_has(&run,DAILY_HEIRLOOM)){
        int id=bell_relic(&run,R_RARE);
        if(id>=0)take_relic(&run,id);
    }
}
static void new_run(void){
    eventPending=false;
    if(resume)clear_run();
    heldRun=resume=deckOpen=shop=won=false;
    previewId=-1;unclaimed=skipBoss=false;pendingRewards=(PendingRewards){0};
    mode=stamp=returnPage=fxTime=enemyPhase=0;msg[0]=0;
    change_menu(NO_MENU);
    deck_release(&run);
    if(selectedSilent==4)slot5_start(&run);else if(selectedSilent==3)run_watcher(&run);else if(selectedSilent==2)run_defect(&run);else if(selectedSilent)run_silent(&run);else run_new(&run);
    run.variant=useSeed?(variant==1?1:2):0;
    run.difficulty=run.variant==1?0:chosenLevel;
    run.modifiers=slot5_run(&run)?0:run.variant==1?daily_mask(seedValue):run.variant==2?customRules:0;
    run.challengeDay=run.variant==1?selectedDay:0;
    if(run.difficulty)run.seenEvents|=ASCEND_ONE;
    run.maxhp=starting_max(hero_id(&run),run.difficulty);
    run.hp=starting_hp(run.maxhp,run.difficulty);
    if(run.difficulty>=10){
        memmove(DECK_OF(&run)+1,DECK_OF(&run),run.deckN*sizeof *DECK_OF(&run));
        DECK_OF(&run)[0]=K_ASCENDERS_BANE;run.deckN++;
    }
    if(!run.variant){
        progress_snapshot(&run);
        run.hints=3u&~seenHints;
    }
    variant=0;ascend=false;parent=NO_MENU;tutorial=0;pendingHintN=0;
    if(useSeed){
        run.seed=seedValue;
        plan_act(&run);srand(seedValue);
        useSeed=false;
    }
    campReward=campSpent=false;returnVisit=journal.total>0;
    customRules=0;customEditor=false;
    if(run.modifiers)apply_opening_rules();
    // Custom seed only. Apply last so Cursed Run cannot discard the set.
    if(run.variant==2 && seedValue==0x3D3D3D03u){
        run.dimReward=3;
        for(int id=I_DimensionalCoin;id<I_OldLocket;id++)take_relic(&run,id);
    }
    if(run.modifiers){
        if(daily_has(&run,MOD_DRAFT)||daily_has(&run,MOD_SEALED)){
            draft_open(true);return;
        }
        enter_map();
    }else{
        begin_event(true);
        neow_plan(run.variant==2||(journal.blessings&(1u<<hero_id(&run))));
    }
    act_begin();
}
static int title_step(void){return resume?36:42;}
static int title_top(void){return (240-(5+resume)*title_step())/2;}
static int menu_count(void){
    if(overlay==OPTIONS)return 9;
    if(overlay==PAUSED)return st==ST_OVER?3:4;
    if(overlay)return 2;
    return 5+resume;
}
#include "collection.inc"
#include "modes28.inc"
#include "submenu.inc"
static bool pause_has_map(void){
    return overlay==PAUSED&&!previewMap&&(st==ST_BATTLE||st==ST_EVENT||
        st==ST_MERCHANT||st==ST_REWARD||st==ST_CHEST||st==ST_CAMP);
}
static void menu_update(u32 k,touchPosition p){
    if(pauseMap){
        if(close_map_view(k,p)){
            pauseMap=false;
            if(k&KEY_START)change_menu(NO_MENU);
            else sound(S_CLICK);
        }
        return;
    }
    if(pause_has_map()&&((k&KEY_Y)||((k&KEY_TOUCH)&&in(p,74,193,172,43)))){
        // No map_view_init: a boss room has no next row. Preserve the
        // underlying room selection, browser cursor and battle queue.
        if(run.route&0x80000000u)generate_rooms();
        dragging=false;speed=0;
        goalY=scrollY=run.floor?-STEP_Y+(run.floor==last_floor()?BOSS_GAP:0):0;
        pauseMap=true;sound(S_MAP_OPEN);return;
    }
    if(st==ST_TITLE&&!overlay&&openingFrame<INTRO_DONE){
        if(k&(KEY_A|KEY_B|KEY_START|KEY_TOUCH))openingFrame=INTRO_DONE;
        else openingFrame++;
        return;
    }
    if(overlay==RULES){rules_input(k,p);return;}
    if(overlay==PAUSED&&run.modifiers){
        int dir=(k&KEY_L)?-1:(k&KEY_R)?1:0;
        if((k&KEY_TOUCH)&&p.py<45)dir=p.px<65?-1:p.px>=255?1:0;
        if(dir){pausedRule=next_rule(run.modifiers,pausedRule,dir);sound(S_HOVER);return;}
    }
    if(variant==1&&(overlay==HERO_PICK||overlay==CONFIRM_NEW)&&selectedDay!=day_number()){
        select_today();change_menu(HERO_PICK);return;
    }
    if(subpage()){sub_input(k,p);return;}
    if(overlay==COLLECTION){archive_input(k,p);if(!overlay&&parent==CATALOG)change_menu(CATALOG);return;}
    bool touch=k&KEY_TOUCH;
    if(overlay==OPTIONS||overlay==CONTROLS){
        if((k&(KEY_L|KEY_R))||(touch&&p.py<31)){
            bool control=touch?p.px>=160:(k&KEY_R)!=0;
            if(control==(overlay==CONTROLS))return;
            change_menu(control?CONTROLS:OPTIONS);return;
        }
        if(overlay==CONTROLS){
            if((k&(KEY_B|KEY_START))||(touch&&p.py>=204)){
                save_options();change_menu(st==ST_TITLE?(parent==PREFERENCES?PREFERENCES:NO_MENU):PAUSED);return;
            }
            if(k&(KEY_DUP|KEY_DDOWN)){menuSel^=1;sound(S_HOVER);}
            if(touch&&in(p,10,38,300,74)){
                menuSel=(p.py-38)/37;
                if(!in(p,257,46+37*menuSel,24,20))return;
            }
            else if(!(k&(KEY_A|KEY_DLEFT|KEY_DRIGHT)))return;
            if(menuSel)reverseLR=!reverseLR;else swapXY=!swapXY;
            sound(S_CLICK);return;
        }
    }
    if(overlay==HERO_PICK){
        if(variant==1&&daily_focus(k,p))return;
        if(selectedSilent==4&&slot5_allowed()&&((k&KEY_Y)||(touch&&in(p,191,160,128,29)))){
            change_menu(NO_MENU);parent=HERO_PICK;open_browser(LIBRARY);library_page(6);
            return;
        }
        if((k&(KEY_B|KEY_START))||(touch&&in(p,4,190,100,48))){
            if(customEditor)seedLevel=chosenLevel;
            change_menu(variant==1?MODES:customEditor?RULES:useSeed?SEED_ENTRY:parent==MODES?MODES:NO_MENU);useSeed=false;return;
        }
        if(variant!=1){
            if(level_input(k,p))return;
            int ids[5],n=roster(ids);
            for(int i=0;i<n;i++){
                if((k&(KEY_DLEFT|KEY_DRIGHT|KEY_L|KEY_R))&&ids[i]==selectedSilent){
                    if(n>1)choose_hero(ids[(i+((k&(KEY_L|KEY_DLEFT))?n-1:1))%n]);
                    return;
                }
                if(touch&&in(p,portrait_x(n,i)-31,33,62,68)){
                    if(ids[i]!=selectedSilent)choose_hero(ids[i]);
                    return;
                }
            }
        }
        if((k&KEY_A)||(touch&&in(p,107,190,209,48))){
            if(selectedSilent==4?!slot5_allowed():(variant!=1&&!hero_open(selectedSilent))){sound(S_REJECT);return;}
            if(resume)change_menu(CONFIRM_NEW);else new_run();
        }
        return;
    }
    if(overlay==HISTORY){records_input(k,p);return;}
    if(overlay==SEED_ENTRY){
        if((k&(KEY_B|KEY_START))||(touch&&in(p,4,190,100,48))){change_menu(customEditor?RULES:parent==MODES?MODES:HISTORY);return;}
        if(!customEditor&&((k&KEY_X)||(touch&&in(p,33,161,24,20))))ascend=!ascend;
        if(k&KEY_Y)seedValue=(menuClock+12345u)*2654435761u;
        if(k&KEY_DLEFT)digit=(digit+7)%8;
        if(k&KEY_DRIGHT)digit=(digit+1)%8;
        if(touch&&in(p,16,48,288,108))digit=(p.px-16)/36;
        int d=(k&KEY_DUP)||(touch&&in(p,16,48,288,36))?1:(k&KEY_DDOWN)||(touch&&in(p,16,120,288,36))?-1:0;
        int shift=28-4*digit;
        unsigned value=((seedValue>>shift)+d)&15;
        seedValue=(seedValue&~(15u<<shift))|(value<<shift);
        if((k&KEY_A)||(touch&&in(p,108,190,208,48))){
            useSeed=true;
            if(customEditor){useSeed=false;change_menu(RULES);return;}
            change_menu(HERO_PICK);preview_level(ascend?(seedLevel?seedLevel:1):0);
        }
        return;
    }
    if((k&KEY_START)&&st!=ST_TITLE&&overlay==NO_MENU){
        aiming=dragging=false;pressNode=-1;change_menu(PAUSED);return;
    }
    bool confirm=overlay==CONFIRM_NEW||overlay==CONFIRM_QUIT;
    bool tap=k&KEY_TOUCH;
    if(overlay!=OPTIONS||!(hidKeysHeld()&KEY_TOUCH))sliderDrag=false;
    if(overlay==OPTIONS&&tap)sliderDrag=in(p,146,56,158,21)?1:in(p,146,161,158,21)?6:0;
    if(sliderDrag&&!tap&&!(k&(KEY_B|KEY_START))){
        int v=(int)clamp((p.px-151)/24,0,5);
        if(sliderDrag==6)musicVolume=v;
        else if(volume!=v){volume=v;sound_level(v);sound(S_HOVER);}
        return;
    }
    if((k&(KEY_B|KEY_START))&&overlay){
        if(overlay==CONFIRM_NEW){useSeed=false;if(parent==MODES){change_menu(MODES);return;}}
        if(overlay==OPTIONS)save_options();
        change_menu(st==ST_TITLE&&parent==PREFERENCES?PREFERENCES:overlay==PAUSED||st==ST_TITLE?NO_MENU:PAUSED);return;
    }
    if(!overlay&&st==ST_TITLE){
        if(k&(KEY_B|KEY_START)){change_menu(CONFIRM_QUIT);return;}
        if(k&KEY_X){historyIndex=0;change_menu(HISTORY);return;}
        if(k&KEY_R){change_menu(COLLECTION);return;}
        if(k&KEY_SELECT){open_browser(LIBRARY);return;}
    }
    int n=menu_count(),top=overlay==OPTIONS?35:n==5?36:55,step=overlay==OPTIONS?21:n==5?39:43;
    if(pause_has_map()){top=47;step=36;}
    if(!overlay&&st==ST_TITLE){top=title_top();step=title_step();}
    int delta=(k&KEY_DUP)?-1:(k&KEY_DDOWN)?1:0;
    if(confirm)delta=(k&KEY_DLEFT)?-1:(k&KEY_DRIGHT)?1:delta;
    if(delta){menuSel=(menuSel+n+delta)%n;sound(S_HOVER);}
    if(tap){
        if(overlay==OPTIONS&&p.py>=203){
            if(!in(p,88,203,144,36))return;
            menuSel=8;
        }else if(confirm){
            if(!in(p,12,148,296,50))return;
            menuSel=p.px>=160;
        }else{
            if(p.py<top||p.py>=top+n*step||p.px<16||p.px>=304)return;
            menuSel=(p.py-top)/step;
        }
    }
    if(overlay==OPTIONS&&menuSel<8){
        if(!tap&&!(k&(KEY_A|KEY_DLEFT|KEY_DRIGHT)))return;
        if(tap){
            int y=35+21*menuSel;
            if((menuSel==0||menuSel==5)&&!in(p,158,y+4,16,16)&&!in(p,282,y+4,16,16))return;
            if(((menuSel>=2&&menuSel<=4)||menuSel==7)&&!in(p,257,y,24,20))return;
        }
        int dir=(k&KEY_DLEFT)||(tap&&p.px<228)?-1:1;
        if(menuSel==0)tempo=(tempo+dir+3)%3;
        if(menuSel==1||menuSel==6){
            if(tap&&p.px<146)return;
            int *level=menuSel==1?&volume:&musicVolume;
            *level=tap?(int)clamp((p.px-151)/24,0,5):k&KEY_A?(*level+1)%6:(int)clamp(*level+dir,0,5);
            if(menuSel==1)sound_level(volume);
        }
        if(menuSel==2)softFx=!softFx;
        if(menuSel==3)shake=!shake;
        if(menuSel==4)cardMotion=!cardMotion;
        if(menuSel==7)wideBattle=!wideBattle;
        if(menuSel==5){
            uiLang=(uiLang+LANG_COUNT+dir)%LANG_COUNT;
            if(!load_strings(uiLang)){uiLang=0;sound(S_REJECT);}
            if(st==ST_EVENT){
                storyPage=0;
                if(!resultPage)event_options();else event_report();
            }
        }
        sound(S_HOVER);return;
    }
    if(!tap&&!(k&KEY_A))return;
    if(confirm){
        if(!menuSel){useSeed=false;change_menu(st==ST_TITLE&&overlay==CONFIRM_NEW&&parent==MODES?MODES:st==ST_TITLE?NO_MENU:PAUSED);}
        else if(overlay==CONFIRM_NEW)new_run();
        else quitGame=true;
    }else if(overlay==OPTIONS){
        save_options();change_menu(st==ST_TITLE?(parent==PREFERENCES?PREFERENCES:NO_MENU):PAUSED);
    }else if(overlay==PAUSED){
        if(menuSel==0)change_menu(NO_MENU);
        else if(menuSel==1)change_menu(OPTIONS);
        else if(menuSel==2)return_title();
        else change_menu(CONFIRM_QUIT);
    }else if(resume&&menuSel==0)continue_run();
    else switch(menuSel-resume){
        case 0:change_menu(MODES);break;
        case 1:change_menu(CATALOG);break;
        case 2:historyIndex=0;change_menu(HISTORY);break;
        case 3:change_menu(PREFERENCES);break;
        case 4:change_menu(CONFIRM_QUIT);break;
    }
}
static const char *const optionTitle[]={
    "Темп боя","Звуки","Мягкие вспышки","Тряска экрана","Анимации карт","Язык","Музыка","","Назад"
};
static void settings_top(void){
    static const char *const help[]={
        "Меняет длительность ударов, срабатываний сфер и переходов между ходами.",
        "Громкость звуковых эффектов и голосов.",
        "Ослабляет яркие блики и уменьшает количество искр в бою.",
        "Лёгкое движение экрана при сильных ударах и выборе героя.",
        "Полёт полученных карт и эффекты сжигания, сброса и добавления карт в руку.",
        "Язык интерфейса, карт и событий. Для недостающих переводов используется английский.",
        "Громкость музыки в меню и во время забега.",
        "",
        "Сохранить настройки на SD-карту и вернуться в меню."
    };
    bool controls=overlay==CONTROLS;
    if(st==ST_TITLE)title_reveal();else art(TITLE,0,0,400,240);
    box(0,0,400,240,0x06111c,.68f);
    tooltip(22,37,356,173);
    art(OPT_gear,111,8,22,22);
    fit_text(controls?"Управление":"Настройки",NULL,0,137,9,(tl_box){152,22,11,18,1,1,TL_CENTER},AMBER,true);
    const char *label=controls?(menuSel?"Обратить L и R":"Поменять X и Y"):optionTitle[menuSel];
    const char *tip=controls?(menuSel?"Изменить направление выбора цели кнопками L и R.":"Поменять местами просмотр карты и завершение хода в бою."):help[menuSel];
    if(!controls&&menuSel==7){
        label=PATCH_TEXT.title;
        tip=wideBattle?PATCH_TEXT.wide:PATCH_TEXT.standard;
    }
    fit_text(label,NULL,0,43,57,(tl_box){314,23,12,18,1,1,TL_CENTER},ICE,true);
    paint(DAY29_DIV,53,82,294,7,0,0x90c0cd,.85f);
    fit_text(tip,NULL,0,52,101,(tl_box){296,61,11,16,2,4,TL_CENTER},WHITE,true);
    if(!controls&&menuSel==5)center(200,174,14,AMBER,"%s    %d / %d",langNames[uiLang],uiLang+1,LANG_COUNT);
    else if(!controls&&menuSel==8)center(200,174,14,AMBER,"Запуск игры    %u мс",startupMs);
    else if(!controls&&(menuSel<2||menuSel==6)){art(PAD_LEFT,107,173,16,16);art(PAD_RIGHT,277,173,16,16);center(200,174,13,AMBER,"Влево / вправо    Изменить");}
    else key_hint(200,174,322,14,AMBER,"A    Переключить");
    if(optionsError)center(200,219,13,0xffac86,"Не удалось сохранить настройки");
}
static void settings_row(int i,int y,int h,const char *label,bool toggle,bool value){
    bool active=menuSel==i;
    if(active){
        paint(DAY29_BAR,14,y,292,h,0,0x286074,.96f);
        paint(DAY29_DIV,36,y+h-3,248,3,0,0x8ce4ee,.74f);
        art(PAD_A,18,y+h/2-7,14,14);
    }
    fit_text(label,NULL,0,38,y+h/2-7,(tl_box){toggle?210:116,17,10,14,1,1,TL_LEFT},active?AMBER:WHITE,true);
    if(toggle){
        level_check(257,y+h/2-10,value);
    }
}
static void settings_bottom(void){
    bool controls=overlay==CONTROLS;
    art(SLATE,0,0,320,240);
    for(int j=0;j<2;j++){
        int x=4+157*j;
        bool current=controls==j;
        int base=current?ENABLED0:DISABLED0;
        u32 ink=current?0x86eff4:0xb1c3d2;
        paint(base,x,2,14,27,0,ink,1);
        paint(base+1,x+14,2,126,27,0,ink,1);
        paint(base+2,x+140,2,14,27,0,ink,1);
        art(j?PAD_RB:PAD_LB,x+14,7,17,16);
        fit_text(j?"Управление":"Общие",NULL,0,x+32,8,(tl_box){108,18,10,15,1,1,TL_CENTER},current?AMBER:WHITE,true);
    }
    tooltip(5,31,310,175);
    if(controls){
        settings_row(0,38,36,"Поменять X и Y",true,swapXY);
        settings_row(1,75,36,"Обратить L и R",true,reverseLR);
        box(22,113,276,1,0x427081,1);
        for(int i=0;i<4;i++){
            int x=21+(i%2)*144,y=126+(i/2)*35;
            int icon=i==0?PAD_A:i==1?PAD_B:i==2?(swapXY?PAD_X:PAD_Y):(swapXY?PAD_Y:PAD_X);
            art(icon,x,y,18,18);
            fit_text(((const char*[]){"Подтверждение","Отмена","Подробнее","Конец хода"})[i],NULL,0,x+22,y+2,(tl_box){114,18,10,14,1,1,TL_LEFT},WHITE,true);
        }
    }else for(int i=0;i<8;i++){
        int y=35+i*21;
        if(i)box(19,y-1,282,1,0x4b7783,.42f);
        settings_row(i,y,20,i==7?PATCH_TEXT.spacing:optionTitle[i],(i>=2&&i<=4)||i==7,i==2?softFx:i==3?shake:i==7?wideBattle:cardMotion);
        if(i==1||i==6){
            int level=i==1?volume:musicVolume;
            art(OPT_sliderBg,158,y+7,129,10);
            box(163,y+11,24*level,2,0x7bebeb,.92f);
            art(OPT_slider,156+24*level,y,12,20);
            center(298,y+5,12,WHITE,"%d",level);
        }else if(i==0||i==5){
            art(DAY29_LEFT,158,y+4,16,16);art(DAY29_RIGHT,282,y+4,16,16);
            fit_text(i?langNames[uiLang]:((const char*[]){"Спокойный","Обычный","Быстрый"})[tempo],NULL,0,176,y+5,(tl_box){104,17,9,14,1,1,TL_CENTER},AMBER,true);
        }
    }
    button(88,204,144,34,"B   Назад",!controls&&menuSel==8);
}
static void title_draw(void){
    if(openingFrame<INTRO_TEAM){opening_draw(true);return;}
    if(overlay==RULES||overlay==HISTORY){records_draw(true);return;}
    if(subpage()){sub_draw(true);return;}
    if(overlay==COLLECTION){archive_draw(true);return;}
    if(overlay==OPTIONS||overlay==CONTROLS){settings_top();return;}
    if(overlay==HERO_PICK){
        if(variant==1){daily_draw(true);return;}
        float age=(float)(menuClock-selectedAt);
        float fall=clamp(1-age/16,0,1);
        float kick=shake?fall*fall:0;
        int dx=roundf(5*kick*sinf(age*2.3f)),dy=roundf(3*kick*cosf(age*1.7f));
        int slide=roundf(-72*powf(clamp(1-age/32,0,1),3));
        scene_depth(2.2f);
        art(selectedSilent==4?HM_SELECT:selectedSilent==3?WATCH_PORTRAIT:selectedSilent==2?DEFECT_TITLE:selectedSilent?SILENT_TITLE:IRON_TITLE,dx-8,dy-3,416,246);
        scene_depth(0);
        if(fall>0)box(0,0,400,240,0x04060c,.40f*fall);
        u32 accent=selectedSilent==4?0xffc36c:selectedSilent==3?0xe0a1ff:selectedSilent==2?0x76e7ff:selectedSilent?0xa8fa86:0xffcb69;
        for(int i=0;i<30;i++){
            float opacity=.76f*(1-i/30.f);
            box(8*i,0,8,240,0x04060c,opacity);
        }
        for(int i=0;i<12;i++){
            float t=((menuClock+31*i)%226)/226.f;
            paint(GLOW,190+(i*47)%211+8*sinf(t*5),240-250*t,9,10,0,accent,.76f*sinf(3.14159f*t));
        }
        fit_text(selectedSilent==4?slot5_name():selectedSilent==3?"Созерцательница":selectedSilent==2?"Дефект":selectedSilent?"Безмолвная":"Латоносец",NULL,0,slide+15,31,(tl_box){194,32,12,24,1,0,TL_LEFT},accent,true);
        int level=variant==1?0:chosenLevel,max=starting_max(selectedSilent,level);
        art(HEART,slide+16,67,15,15);text(slide+36,67,.5,WHITE,0,"%d/%d",starting_hp(max,level),max);
        art(GOLD,slide+93,67,15,15);RuleMask active=variant==1?daily_mask(seedValue):variant==2?customRules:0;
        text(slide+113,67,.5,AMBER,0,"%d",active&RULE_BIT(MOD_RICH)?349:99);
        const char *bio=selectedSilent==4?S5_TXT_BIO:selectedSilent==3?"Слепая монахиня. Меняет стойки и предвидит, какие карты придут в руку.":selectedSilent==2?"Боевой автомат, который обрёл сознание. Управляет сферами Молнии, Льда, Тьмы и Плазмы.":selectedSilent?
            "Охотница из туманных земель. Ослабляет врагов ядами и наносит быстрые удары заточками.":
            "Последний из Латоносцев. Продал душу, чтобы обрести демоническую силу.";
        fit_text(bio,NULL,0,slide+16,89,(tl_box){186,74,10,14,1,6,TL_LEFT},WHITE,true);
        int relic=selectedSilent==4?I_OldLocket:selectedSilent==3?I_PureWater:selectedSilent==2?I_CrackedCore:selectedSilent?I_SnakeRing:I_BurningBlood;
        if(active&RULE_BIT(MOD_CURSED)){
            int ids[]={I_CursedKey,I_DarkstonePeriapt,I_DuVuDoll};
            for(int j=0;j<3;j++)art(relic_art(ids[j]),slide+13+j*38,165,35,35);
            fit_text(ruleNames[MOD_CURSED],NULL,0,slide+16,204,(tl_box){203,28,10,15,1,2,TL_LEFT},AMBER,true);
            return;
        }
        paint(relic_art(relic),slide+15,179,43,43,0,0x060814,.55f);
        art(relic_art(relic),slide+13,176,43,43);
        fit_text(relic_name(relic),NULL,0,slide+61,167,(tl_box){218,21,12,17,1,0,TL_LEFT},AMBER,true);
        fit_text(relic_desc(relic),NULL,0,slide+61,190,(tl_box){206,47,11,14,3,0,TL_LEFT},WHITE,true);
        return;
    }
    title_reveal();
    if(optionsError)text(12,219,.46,0xffac86,0,"Не удалось сохранить настройки");
    else if(overlay==SEED_ENTRY&&!customEditor){
        char prompts[210];snprintf(prompts,sizeof prompts,"%s",tr("Y   Случайный код     X   Сложность"));
        char *split=strstr(prompts," X ");
        if(split){*split=0;key_hint(106,217,174,13,WHITE,prompts);key_hint(295,217,174,13,WHITE,split+1);}
        else center(200,217,13,WHITE,"%s",prompts);
    }
    else if(historyError)text(12,219,.46,WHITE,0,"Ошибка записи истории на SD");
#ifdef OPEN_TEST
    if(!overlay)text(272,219,.44,AMBER,0,"OPEN TEST   1.0.4");
#else
    if(!overlay&&resume&&slot5_run(&run)&&!slot5_present())
        center(200,215,14,AMBER,S5_TXT_MISSING);
#if defined(UPDATE_ONLY) || defined(SLOT5_PROBE)
    else if(!overlay)text(199,219,.44,ICE,0,"3DS   1.0.4   Community Update");
#else
    else if(!overlay)text(272,219,.44,ICE,0,slot5_present()?"HERMIT   DLC":"LAB    /    NO PACK");
#endif
#endif
    if(overlay==SEED_ENTRY&&customEditor){
        tooltip(20,92,360,65);center(200,111,19,AMBER,"Правила %d / %d       Код %08X",__builtin_popcountll(customRules),RULE_COUNT,seedValue);
    }else if(overlay==SEED_ENTRY){
        tooltip(20,53,360,134);
        center(200,64,20,AMBER,"Забеги   %u       Победы   %u",journal.total,journal.wins);
        center(200,96,15,ICE,"Сердце побеждено   %u",journal.hearts);
        if(journal.total){
            RunResult r=journal.rows[historyIndex];
            center(200,126,15,WHITE,"Этаж %d    /    Карт %d    /    Реликвий %d    /    A%d",r.floor,r.deck,r.relics,r.ascension);
            center(200,152,15,AMBER,"Золото %d         Код %08X",r.gold,r.seed);
        }else center(200,143,15,WHITE,"Завершённых забегов пока нет");
    }
}
// Reuse the existing 25 language packs, including those on older base CIAs.
static const char *exit_destination(void){
    const char *key="Вернуться в Homebrew Launcher?";
#if defined(PORT_3DSX) || !defined(UPDATE_ONLY)
    return key;
#else
    if(!uiLang)return "Вернуться в главное меню Nintendo 3DS?";
    const char *line=tr(key);
    const char *where=strstr(line,"Homebrew Launcher");
    if(!where)return "Return to the HOME Menu?";
    const char *tail=where+strlen("Homebrew Launcher");
    if(!strcmp(tail,"iin?"))return "Takaisin HOME-valikkoon?";
    if(!strcmp(tail,"'a dönülsün mü?"))return "HOME menüsüne dönülsün mü?";
    static char text[192];
    snprintf(text,sizeof text,"%.*sHOME Menu%s",(int)(where-line),line,tail);
    return text;
#endif
}

static void menu_draw(void){
    if(pauseMap){map_layer(false);return;}
    if(st==ST_TITLE&&openingFrame<INTRO_TEAM){opening_draw(false);return;}
    if(overlay==RULES||overlay==HISTORY){records_draw(false);return;}
    if(subpage()){sub_draw(false);return;}
    if(overlay==COLLECTION){archive_draw(false);return;}
    if(overlay==OPTIONS||overlay==CONTROLS){settings_bottom();return;}
    int n=menu_count();
    if(st==ST_TITLE&&!overlay){
        art(MENU_GROUND,0,0,320,240);
        for(int i=0;i<32;i++)box(i*9,0,9,240,0x030813,.68f*(1-i/32.f));
        int t=openingFrame-INTRO_TEAM;
        int step=title_step();
        for(int i=0;i<n;i++){
            bool active=menuSel==i;
            int shift=(int)(-18*(1-reveal((t-12-i*5)/45.f)));
            int y=title_top()+i*step+step/2;
            const char *label=resume&&!i?"Продолжить":((const char*[]){"Играть","Справочник","История забегов","Настройки","Выход"})[i-resume];
            if(active){
                paint(UI_FOCUS,4+shift,y-19,224,38,0,0xf9bc6a,.48f);
                
                paint(GLOW,-8+shift,y-29,179,58,0,0xffad46,.33f+.08f*sinf(menuClock*.055f));
                art(PAD_A,24+shift,y-9,18,18);
            }
            tl_box row={resume&&!i?162:253,26,12,20,1,1,TL_LEFT};
            tl_result size=fit_text(label,NULL,0,0,0,row,WHITE,false);
            fit_text(label,NULL,0,51+shift,y-size.height/2,row,active?AMBER:WHITE,true);
            if(resume&&!i)text(221+shift,y-7,.46,WHITE,0,"Этаж %d",floor_number(&run));
        }
        if(t<58)box(0,0,320,240,0x040710,1-reveal((t-8)/50.f));
        return;
    }
    art(SLATE,0,0,320,240);
    paint(GLOW,12,-99,296,235,0,0x4187ac,.22f);
    if(overlay==HERO_PICK){
        if(variant==1){daily_draw(false);return;}
        center(160,7,18,AMBER,"Выберите героя");
        int ids[5],n=roster(ids);
        for(int j=0;j<n;j++){
            int i=ids[j];
            bool focus=i==selectedSilent;
            int x=portrait_x(n,j),y=69-5*focus,d=n==5?(focus?56:50):(focus?60:53);
            if(focus){
                paint(GLOW,x-61,y-61,122,122,0,0xffc85b,.79f+.12f*sinf(menuClock*.08f));
                paint(SELECT_highlightButton2,x-34,y-34,68,68,0,0xffb233,1);
                paint(SELECT_highlight,x-32,y-32,64,64,0,0xffec93,1);
            }
            art(i==4?HM_BUTTON:i==3?WATCH_BUTTON:i==2?SELECT_defect:i?SELECT_silent:SELECT_ironclad,x-d/2,y-d/2,d,d);
        }
        button(5,194,95,39,"B  Назад",false);
        bool ready=selectedSilent==4?slot5_allowed():hero_open(selectedSilent);
        {
            int cap=level_cap();
            tooltip(13,101,294,60);
            if(cap){
                level_check(25,111,chosenLevel!=0);
                art(PAD_X,52,113,16,16);
                fit_text("Возвышение",NULL,0,71,112,(tl_box){104,18,9,15,1,1,TL_CENTER},chosenLevel?AMBER:ICE,true);
                art(PAD_DOWN,181,113,17,17);art(PAD_UP,272,113,17,17);
                center(234,113,14,chosenLevel?0xffaa79:0x9bb6c6,"%d / %d",chosenLevel?chosenLevel:levelPreview,cap);
            }else{
                art(SELECT_locked,53,110,20,20);
                center(160,111,15,ICE,"Возвышение");
            }
            const char *desc=cap?diffLabels[chosenLevel]:"Победите этим героем";
            tl_box description={268,24,9,14,1,2,TL_CENTER};
            tl_result layout=fit_text(desc,NULL,0,0,0,description,WHITE,false);
            fit_text(desc,NULL,0,26,130+(24-layout.height)/2,description,WHITE,true);
            if(selectedSilent==4){
                char line[96];
                snprintf(line,sizeof line,"%s %u   %s %u/5",tr("Очки"),hermit.points,tr("Открыто"),track_rank(hermit.points));
                fit_text(line,NULL,0,13,163,(tl_box){180,17,9,14,1,1,TL_LEFT},ICE,true);
                art(swapXY?PAD_X:PAD_Y,195,163,15,15);
                fit_text(S5_TXT_BROWSE,NULL,0,213,164,(tl_box){98,17,10,14,1,1,TL_LEFT},ICE,true);
            }else if(useSeed)center(160,164,13,ICE,"Забег без прогрессии");
            else center(160,164,13,ICE,"%s   %u    /    %s   %u / 5",tr("Очки"),journal.points[selectedSilent],tr("Открыто"),track_rank(journal.points[selectedSilent]));
        }
        button(107,194,208,39,"A  Начать забег",ready);
        return;
    }
    if(overlay==SEED_ENTRY){
        {
            center(160,11,18,AMBER,"Код забега");
            for(int i=0;i<8;i++){
                int x=16+i*36;
                box(x,48,34,108,i==digit?0x267587:0x112636,.94f);
                center(x+17,54,19,ICE,"+");
                center(x+17,89,22,i==digit?AMBER:WHITE,"%X",(seedValue>>(28-i*4))&15);
                center(x+17,123,19,ICE,"-");
            }
            if(customEditor)key_hint(160,164,292,14,ICE,"Y   Случайный код");
            else{
                level_check(33,161,ascend);art(PAD_X,65,164,15,15);
                if(ascend)center(187,164,14,AMBER,"%s    %d / %d",tr("Возвышение"),seedLevel?seedLevel:1,MAX_ASCENSION);
                else center(187,164,14,ICE,diffLabels[0]);
            }
        }
        button(5,192,98,42,"B   Назад",false);
        button(109,192,205,42,customEditor?"A   Выбрать":"A   Начать",true);return;
    }
    if(overlay==CONFIRM_NEW||overlay==CONFIRM_QUIT){
        bool start=overlay==CONFIRM_NEW;
        center(160,38,21,AMBER,start?"Начать заново?":"Выйти из игры?");
        const char *message;
        if(start)message="Текущий забег и его сохранение будут заменены.";
        else if((st==ST_REWARD&&bossLoot)||(st==ST_TITLE&&heldRun&&heldState==ST_REWARD&&bossLoot))
            message="Награда босса не сохранится.";
        else if(st==ST_OVER||st==ST_TITLE)message=exit_destination();
        else message="После выхода продолжить можно с последнего сохранения на карте.";
        tooltip(16,69,288,78);fit_text(message,NULL,0,34,83,(tl_box){252,56,11,16,1,3,TL_CENTER},WHITE,true);
        button(11,150,143,44,"B  Отмена",!menuSel);
        button(166,150,143,44,start?"Новый забег":"Выйти",menuSel);return;
    }
    if(overlay==PAUSED&&run.modifiers){
        art(PAD_LB,14,15,23,22);art(PAD_RB,283,15,23,22);
    }
    bool mapButton=pause_has_map();
    int y=mapButton?47:55,step=mapButton?36:43;
    if(mapButton)keyed_button(74,193,172,43,'Y',"Карта",false);
    art(UI_SCROLL,41,6,238,41);center(160,15,20,AMBER,"Пауза");
    for(int i=0;i<n;i++){
        const char *label=((const char*[]){"Продолжить","Настройки","В главное меню","Выйти из игры"})[i];
        if(i==menuSel){
            paint(GLOW,19,y-8,282,step+16,0,0x59e5ef,.22f);
            art(PAD_A,4,y+step/2-8,16,16);
        }
        button(22,y,276,step,label,i==menuSel);y+=step;
    }
}

static void pause_draw_top(void){
    if(overlay==OPTIONS||overlay==CONTROLS){settings_top();return;}
    box(0,0,400,240,0x060c17,.56);
    if(overlay==PAUSED&&run.modifiers){
        center(200,16,19,AMBER,"Игра приостановлена");
        center(200,46,14,WHITE,"Этаж %d     ОЗ %d / %d     Золото %d",floor_number(&run),st==ST_BATTLE?bt.p.hp:run.hp,run.maxhp,run.gold);
        int n=__builtin_popcountll(run.modifiers),size=n>12?22:32,cols=n>12?(n+1)/2:n,pos=0;
        for(int j=0;j<RULE_COUNT;j++)if(run.modifiers&RULE_BIT(j)){
            int width=pos<cols?cols:n-cols;
            int x=200-width*size/2+pos%cols*size,y=n>12?76+pos/cols*29:91;
            if(j==pausedRule)paint(GLOW,x-9,y-9,size+18,size+18,0,0xffcc59,1);
            paint(rule_art(j),x,y,size,size,0,0xffffff,j==pausedRule?1:.56f);
            pos++;
        }
        rule_detail(pausedRule,148);
        return;
    }
    box(0,90,400,60,0x08131b,.79);
    center(200,97,21,AMBER,"Игра приостановлена");
    if(optionsError)center(200,126,14,0xffac86,"Не удалось сохранить настройки");
    else center(200,126,14,WHITE,"Этаж %d     ОЗ %d / %d     Золото %d",floor_number(&run),st==ST_BATTLE?bt.p.hp:run.hp,run.maxhp,run.gold);
}

#include "defeat.inc"
#include "slot5_ending.inc"
static void result_draw(bool top){
    if(hermitEnding){hermit_victory(top);return;}
    if(spireNewKey){spire_key_draw(top);return;}
    if(!won&&defeatIntro){defeat_scene(top);return;}
    if(top){
        if(!won)defeat_scene(true);
        else{
            backdrop(scene_bg());scene_depth(0);
            box(0,0,400,240,0x070d19,.59f);
            header();
            paint(GLOW,30,-28,340,250,0,0xf7af3a,.45f);
            center(200,38,21,AMBER,"%s",run.act==4?tr("Сердце побеждено"):spire_line(14));
        }
        if(unlockedPack){
            center(200,67,15,ICE,"%s    %d / 5",tr("Открыто"),unlockedPack);
            Run before={.silent=run.silent},after={.silent=run.silent};
            before.unlocks[run.silent]=unlockedPack;after.unlocks[run.silent]=unlockedPack+1;
            int ids[3],n=0;bool relic=false;
            if(slot5_run(&run)){
                for(int i=0;i<3;i++)ids[n++]=hermitUnlocks[unlockedPack-1][i];
                relic=!(unlockedPack&1);
            }
            for(int i=color_first(&before);i<color_end(&before)&&n<3;i++)
                if(!pool_card(&before,i)&&pool_card(&after,i))ids[n++]=i;
            if(!n){
                relic=true;
                for(int i=0;i<I_END&&n<3;i++)if(!pool_relic(&before,i)&&pool_relic(&after,i))ids[n++]=i;
            }
            for(int j=0;j<n;j++){
                int x=200+59*(2*j+1-n),id=ids[j];
                paint(GLOW,x-46,81,92,92,0,0xffcd6f,.4f);
                if(relic)art(relic_art(id),x-32,98,64,64);
                else card_face(NULL,id,x-30,87,60,84,0);
                fit_text(relic?relic_name(id):card_def(id)->name,NULL,0,x-56,173,(tl_box){112,32,10,14,1,2,TL_CENTER},WHITE,true);
            }
        }else{
            const char *labels[]={"Пройдено этажей","Враги","Элиты","Боссы","Возвышение","Бонусы"};
            int scores[6];run_scores(&run,won,scores);
            for(int i=0;i<6;i++){
                fit_text(labels[i],NULL,0,84,64+17*i,(tl_box){177,17,10,14,1,1,TL_LEFT},WHITE,true);
                center(290,64+17*i,15,AMBER,"%d",scores[i]);
            }
            box(84,170,219,1,0xe8d6b3,.7f);
            text(84,175,.56f,WHITE,176,"Очки");
            center(290,175,15,AMBER,"%d",finalPoints);
        }
        center(200,210,14,ICE,"Код забега   %08X    /    A%d",start_seed(&run),run.difficulty);
    }else{
        center(160,8,17,AMBER,"%s   %d",tr("Очки"),finalPoints);
        int h=hero_id(&run);
        unsigned xp=hero_points(h),rank=track_rank(xp),limit=rank==5?2000:trackSteps[rank+1]-trackSteps[rank],v=rank==5?limit:xp-trackSteps[rank];
        if(!run.variant){
            box(26,36,268,7,0x344452,1);
            if(v)box(26,36,268*v/limit,7,0xffce52,1);
        }
        if(run.challengeDay)day_title(160,52,run.challengeDay);
        else if(run.variant)center(160,53,14,ICE,"Забег без прогрессии");
        else center(160,53,14,ICE,"%u / %u     %s   %u / 5",v,limit,tr("Открыто"),rank);
        if(newBadges&&!run.variant){
            int first=0;while(first<BADGE_COUNT&&!(newBadges&(1u<<first)))first++;
            if(first<BADGE_COUNT){
                art(BADGE29_12+first,28,182,19,19);
                center(164,184,12,AMBER,"%s   %s",tr("Достижение"),tr(badgeNames[first]));
            }
        }
        if(unlockedHero)center(160,198,15,AMBER,"%s   %s",tr("Открыт герой"),tr(unlockedHero==3?"Созерцательница":unlockedHero==1?"Безмолвная":"Дефект"));
        if(unlockedLevel)center(160,218,14,ICE,"%s   %d",tr("Возвышение"),unlockedLevel);
        button(23,82,274,46,"A   Новый забег",true);
        button(23,136,won?166:274,46,"B   В главное меню",false);
        if(won)button(193,136,104,46,"X  Титры",false);
    }
}

static void result_input(u32 k,touchPosition p){
    if(hermitEnding){
        if(tick-defeatTick>12&&((k&(KEY_A|KEY_B))||((k&KEY_TOUCH)&&in(p,61,175,198,43)))){
            hermitEnding=false;sound(S_CLICK);
        }
        return;
    }
    if(spireNewKey){spire_key_input(k,p);return;}
    if(defeat_input(k,p))return;
    if(won&&((k&KEY_X)||((k&KEY_TOUCH)&&in(p,193,136,104,46))))change_menu(ABOUT_GAME);
    else if((k&KEY_A)||((k&KEY_TOUCH)&&in(p,23,82,274,46))){return_title();change_menu(MODES);}
    else if((k&KEY_B)||((k&KEY_TOUCH)&&in(p,23,136,won?166:274,46)))return_title();
}
