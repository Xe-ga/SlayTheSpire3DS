#pragma once
#include <stdint.h>
#include <stdbool.h>

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define DECK_INLINE 64
typedef uint64_t RuleMask;
#define MAX_HAND    10
#define MAX_ENEMIES 5
#define MAX_PILE 128
#define MAX_RELICS  64
#include "items.h"

typedef enum { R_COMMON, R_UNCOMMON, R_RARE, R_STARTER, R_SPECIAL,R_SHOP,R_BOSS } Rarity;
typedef enum { T_ATTACK, T_SKILL, T_POWER, T_STATUS } CardType;
typedef enum { ROOM_NORMAL, ROOM_ELITE, ROOM_BOSS, ROOM_BANDITS, ROOM_SPHERE, ROOM_FUNGI, ROOM_SLAVERS, ROOM_ARENA, ROOM_AMBUSH, ROOM_WAR } RoomType;
typedef enum { RH_BATTLE_START, RH_TURN_START, RH_CARD_PLAYED, RH_ENEMY_KILLED, RH_BATTLE_END } RelicHook;
typedef enum { M_ATTACK, M_BLOCK, M_BUFF, M_WEAK, M_VULN, M_DAZE, M_FRAIL, M_SLEEP, M_WAKE, M_DRAIN, M_NET, M_ESCAPE, M_SPLIT, M_CHARGE, M_SLIME } MoveType;

struct Battle;

#include "card_ids.h"
#include "hermit_ids.h"
typedef struct CardDef {
    const char *name, *desc;
    int8_t cost;
    uint8_t type, rarity, targeted, all, exhaust, ethereal, innate, strike;
    int damage, block, magic;
} CardDef;

// Master deck keeps the low 17 bits. The remaining bits live only in combat.
#define BASE(id) ((id)&511)
#define LEVEL(id) (((id)>>9)&((BASE(id)==D_GENETIC_ALGORITHM||BASE(id)==S_RITUAL_DAGGER||BASE(id)==H_GoldenBullet)?1:255))
#define UPGRADE 512
#define GENETIC_BONUS(id) (((id)>>10)&127)
#define FREE_TURN (1<<17)
#define RAMP_STEP (1<<18)
enum CardDestination { TO_HAND,TO_DRAW,TO_DISCARD,TO_EXHAUST,TO_DEAL,TO_TOSS=TO_DEAL+MAX_HAND };
enum Pick { PICK_NONE,PICK_ARM,PICK_PACT,PICK_DUAL,PICK_EXHUME,PICK_HEAD,PICK_GRIT,PICK_WAR,PICK_DRAFT,PICK_FETCH,PICK_MEMORY,PICK_DISCARD,PICK_SETUP,PICK_NIGHT,PICK_HOLO,PICK_RECYCLE,PICK_SEEK,PICK_HERM_DISCARD,PICK_HERM_CHEAT,PICK_HERM_VOID,PICK_PURGE,PICK_GAMBLE,PICK_BOTTOM,PICK_RETAIN,PICK_SCRY,PICK_WISH,PICK_STANCE,PICK_FOREIGN,PICK_OMNI,PICK_MEDITATE,PICK_HERM_ADAPT };
static inline bool pick_optional(enum Pick p){return p==PICK_HERM_ADAPT||p==PICK_DRAFT||(p>=PICK_PURGE&&p<=PICK_SCRY);}
enum Stance { STANCE_NONE, CALM, WRATH, DIVINITY };
typedef struct {int card,target,energy;bool replay,keep;} AutoPlay;


typedef struct {
    const char *name, *desc;
    uint8_t rarity;
    void (*hook)(struct Battle *, RelicHook ev, int arg);
} RelicDef;

typedef struct { uint8_t type; int8_t val, hits; } Move;
typedef struct {
    const char *name; int hpMin, hpMax; uint32_t color;
    int moveN; Move moves[10];
} EnemyDef;

typedef struct { int hp, maxhp, block, str, weak, vuln, artifact, frail, dex, net, hDetermined, hShoe; } Fighter;
typedef struct { Fighter f; int kind, move; bool alive;
    int previous,turns,bite,curl,stolen,netUsed,divider,burnPlus;
    bool newborn;
    uint8_t difficulty;
    int mark,talk;
    int wings,armor,guard,prison,phase;
    int regen,metal,cap,slow,poison,corpse,choke,tickLoss,lockOn,s5Mark,holdMark,hStunned;
} Enemy;
enum { GREEN_LOUSE=20, SPIKE_L, WIZARD, SLIME_BOSS, HEXA,
    BYRD,CHOSEN,SPHERE,MUGGER,PARASITE,CENTURION,MYSTIC,SNAKE_PLANT,SNECKO,STAB_BOOK,
    GREMLIN_LEADER,TASKMASTER,CHAMP,AUTOMATON,COLLECTOR,TORCH,BYRD_DOWN,BEAR,POINTY,ROMEO,BRONZE_ORB,
    WALKER,SPIKER,EXPLODER,REPULSOR,DARKLING,GROWTH,TRANSIENT,MAW,MASS,GIANT,NEMESIS,
    REPTOMANCER,DAGGER,TIME_EATER,AWAKENED,DONU,DECA,SPIRE_SHIELD,SPIRE_SPEAR,HEART_BOSS,MONSTER_COUNT };
// During rebirth the boss still owns a turn and prevents victory, but attacks
// and orbs must look for a different target.
static inline bool awakening(const Enemy*e){return e->kind==AWAKENED&&e->phase==1;}
static inline bool targetable(const Enemy*e){return e->alive&&!awakening(e);}
#define MAX_ASCENSION 20
#define ACT5 0x35414354u

typedef struct {
    int hp, maxhp, gold, floor;
    unsigned seed;
    int deck[DECK_INLINE], deckN;
    int relics[MAX_RELICS], relicN;
    int rareOffset;                    /* растёт с каждой обычной картой, сбрасывается на редкой */
    unsigned route;
    int potions[2];
    int fights, prev, prev2, lastElite, potionMod;
    unsigned version,seenEvents; // Low 28 bits for events, bit 28 for A1, high three for keys.
    int boss,eliteN,thirdPotion;
    uint8_t path[16],normal[16],elite[16],unknown[3],lastShop;
    int purges,extra[2],bottled[3];
    uint8_t spent[I_DimensionalCoin],count[I_DimensionalCoin]; // Keep the schema 6 layout.
    int act,silent; /* 0 Ironclad, 1 Silent, 2 Defect */
    unsigned moreEvents,playMs;
    int difficulty,variant;
    // Keep the layout of the three legacy little-endian counters.
    uint8_t foesKilled,mysteries;
    uint16_t goldEarned;
    uint8_t eliteWins,eliteUnits,champions,perfects;
    uint8_t bossWins,combo,overkill,unknownElite; // Former reserved byte, no change to save layout.
    unsigned hints;
    uint8_t unlocks[4];
    uint8_t secondBoss; // 0 until the second Act III boss at A20.

    // v5mods is zero following schema 5 migration. Reuse those four bytes.
    union {
        unsigned v5mods;
        struct { uint8_t dimReward,dimFlags; uint16_t coinBefore; };
    };
    unsigned challengeDay,resumeLane;
    RuleMask modifiers;
    int draftTurn;
    // Drafts and the optional class are mutually exclusive. Keep the 1.0.3/4
    // wire layout and do not store extra IDs in the base item arrays.
    union {
        int draftPicks[15];
        struct { unsigned addon,hWeapon; uint8_t hSpent[I_END-I_OldLocket],hUnlock; };
    };
    int capacity;
    int *extended; // Memory only. The wire format stores card IDs, never a pointer.
} Run;
#define DECK_OF(r) ((r)->extended ? (r)->extended : (r)->deck)
static inline void deck_release(Run*r){
    free(r->extended);r->extended=NULL;r->capacity=0;
}
static inline bool deck_reserve(Run*r,int n){
    if(n<0||n>INT_MAX/(int)sizeof(int))return false;
    if(n<=DECK_INLINE||n<=r->capacity)return true;
    int cap=r->capacity?r->capacity:DECK_INLINE;
    while(cap<n)cap=cap>INT_MAX/8?n:cap*2;
    int *p=realloc(r->extended,(size_t)cap*sizeof *p);
    if(!p)return false;
    if(!r->extended)memcpy(p,r->deck,sizeof r->deck);
    r->extended=p;r->capacity=cap;
    return true;
}
// Shared scratch indices, consumed before the next inventory operation.
static inline int *index_pool(int n){
    static int *pool;static int cap;
    if(n>cap){
        int *p=realloc(pool,sizeof *p*(size_t)n);
        if(!p)abort();
        pool=p;cap=n;
    }
    return pool;
}
static inline void deck_snapshot(Run*dst,const Run*src){
    if(dst==src)return;
    int *p=dst->extended,cap=dst->capacity;
    *dst=*src;dst->extended=p;dst->capacity=cap;
    if(!deck_reserve(dst,src->deckN))abort();
    memcpy(DECK_OF(dst),DECK_OF(src),src->deckN*sizeof(int));
}
static inline unsigned start_seed(const Run*r){
    unsigned seed=r->seed;
    // Undo the 32-bit LCG step performed once on each chapter transition.
    for(int i=r->act;i>=2;i--)seed=(seed-1013904223u)*4276115653u;
    return seed;
}
static inline bool is_curse(int id){return (BASE(id)>=K_INJURY&&BASE(id)<W_ALPHA)||BASE(id)==K_CURSE_OF_THE_BELL||BASE(id)==K_PRIDE||BASE(id)==H_ImpendingDoom||BASE(id)==H_MementoCard;}
static inline int curse_count(const Run*r){
    int n=0;
    for(int i=0;i<r->deckN;i++)n+=is_curse(DECK_OF(r)[i]);
    return n;
}
static inline int starting_max(int hero,int level){
    return ((int[]){80,70,75,72,75})[hero]-(level>=14?(hero?4:5):0);
}
static inline int starting_hp(int full,int level){return level<6?full:(full*9+5)/10;}
// One rule per category. The date seed is frozen for the entire run, including resumes.
enum { DAILY_HEIRLOOM, DAILY_SHINY, DAILY_FLIGHT, DAILY_LETHALITY, DAILY_BINARY, DAILY_TERMINAL,
       MOD_RICH, MOD_FAMILY, MOD_DIVERSE, MOD_DRAW, MOD_BRUTAL, MOD_FRAIL,
       MOD_ALLSTAR, MOD_SPECIALIZED, MOD_CHIMERA, MOD_INSANITY,
       MOD_COLORLESS, MOD_DILATION, MOD_SINGLE_PATH, MOD_VINTAGE,
       MOD_CURSED, MOD_DEADLY, MOD_MIDAS, MOD_NIGHT,
       MOD_RED, MOD_GREEN, MOD_BLUE, MOD_PURPLE, MOD_HOARDER, MOD_CHAOS,
       MOD_HUNTER, MOD_DRAFT, MOD_SEALED, RULE_COUNT };
#define RULE_BIT(id) (UINT64_C(1)<<(id))
#define VALID_RULES (RULE_BIT(RULE_COUNT)-1u)
// The desktop daily pools have 9 starts, 12 general rules and 7 challenges.
// Exclude the hero's own colour before rolling. The five port-specific
// choices remain available in custom runs and older saves.
enum { START_RULES=9, GENERAL_RULES=11, CHALLENGE_RULES=7, DAILY_TRIPLES=9*11*7 };
static const uint8_t ruleGroups[3][12]={
    {DAILY_SHINY,MOD_ALLSTAR,MOD_DRAFT,MOD_SEALED,MOD_INSANITY,DAILY_HEIRLOOM,MOD_SPECIALIZED,MOD_CHIMERA,MOD_CURSED},
    {MOD_DIVERSE,MOD_RED,MOD_GREEN,MOD_BLUE,MOD_PURPLE,MOD_COLORLESS,MOD_DILATION,MOD_VINTAGE,MOD_HOARDER,DAILY_FLIGHT,MOD_SINGLE_PATH,MOD_CHAOS},
    {MOD_HUNTER,DAILY_LETHALITY,MOD_NIGHT,DAILY_BINARY,MOD_MIDAS,DAILY_TERMINAL,MOD_DEADLY}
};
static inline int daily_rule(unsigned seed,int category){
    unsigned v=seed>>2;
    int index=category==0?v%START_RULES:category==1?v/START_RULES%GENERAL_RULES:v/(START_RULES*GENERAL_RULES)%CHALLENGE_RULES;
    if(category==1&&index>=1+(int)(seed%4))index++;
    return ruleGroups[category][index];
}
static inline RuleMask previous_mask(unsigned seed,int bits){
    static const uint8_t old[3][8]={
        {DAILY_HEIRLOOM,DAILY_SHINY,MOD_RICH,MOD_FAMILY,MOD_ALLSTAR,MOD_SPECIALIZED,MOD_CHIMERA,MOD_INSANITY},
        {DAILY_FLIGHT,DAILY_LETHALITY,MOD_DIVERSE,MOD_DRAW,MOD_COLORLESS,MOD_DILATION,MOD_SINGLE_PATH,MOD_VINTAGE},
        {DAILY_BINARY,DAILY_TERMINAL,MOD_BRUTAL,MOD_FRAIL,MOD_CURSED,MOD_DEADLY,MOD_MIDAS,MOD_NIGHT}
    };
    RuleMask mask=0;
    for(int j=0;j<3;j++)mask|=RULE_BIT(old[j][(seed>>(8+bits*j))&((1<<bits)-1)]);
    return mask;
}
static inline RuleMask daily_mask(unsigned seed){
    return RULE_BIT(daily_rule(seed,0))|RULE_BIT(daily_rule(seed,1))|RULE_BIT(daily_rule(seed,2));
}
static inline bool daily_has(const Run*r,int rule){
    if(!r||!r->variant)return false;
    if(r->modifiers)return (r->modifiers&RULE_BIT(rule))!=0;
    // Before 0.9.28 a daily had no stored rule mask. Keep those rules on resume.
    return r->variant==1&&rule<6&&((start_seed(r)>>(8+rule/2))&1)==(unsigned)(rule%2);
}
static inline bool slot5_card(int id){return BASE(id)>=S5_FIRST&&BASE(id)<S5_END;}
static inline bool slot5_run(const Run*r){return r&&r->addon==SLOT5_ID;}
static inline bool relic_used(const Run*r,int id){
    return id>=I_OldLocket?r->hSpent[id-I_OldLocket]:id>=I_DimensionalCoin||r->spent[id];
}
static inline void mark_relic_used(Run*r,int id){
    if(id>=I_OldLocket)r->hSpent[id-I_OldLocket]=1;
    else if(id<I_DimensionalCoin)r->spent[id]=1;
}
void slot5_install(void);
const char *slot5_name(void);
bool slot5_present(void);
int slot5_health(void);
void slot5_start(Run*r);
const CardDef *slot5_def(int id);
void slot5_language(bool en);
// Snapshot all four tracks at run creation. Zero means an unrestricted practice run.
static inline int hero_id(const Run*r){return slot5_run(r)?4:r->silent;}
// Match HermitMod.receiveSetUnlocks / registerUnlockSuiteAlternating.
// Card and relic IDs live in different namespaces. Each row awards three.
static const int hermitUnlocks[5][3]={
    {H_LoneWolf,H_FullyLoaded,H_Showdown},
    {I_BartenderGlass,I_Spyglass,I_RedScarf},
    {H_CursedWeapon,H_BlackWind,H_Purgatory},
    {I_Horseshoe,I_CharredGlove,I_PetGhost},
    {H_Reprieve,H_FromBeyond,H_DeadMansHand}
};
static inline int hermit_tier(int id,bool relic){
    for(int i=relic?1:0;i<5;i+=2)
        for(int j=0;j<3;j++)if(hermitUnlocks[i][j]==id)return i+1;
    return 0;
}
static inline bool pool_card(const Run*r,int id){
    if(slot5_card(id))return slot5_run(r)&&slot5_present()&&!is_curse(id)&&r->hUnlock>=hermit_tier(BASE(id),false);
    static const int packs[4][9]={
        {C_HEAVY_BLADE,C_SPOT_WEAKNESS,C_LIMIT_BREAK,C_WILD_STRIKE,C_EVOLVE,C_IMMOLATE,C_HAVOC,C_SENTINEL,C_EXHUME},
        {G_BANE,G_CATALYST,G_CORPSE_EXPLOSION,G_CLOAK_AND_DAGGER,G_ACCURACY,G_STORM_OF_STEEL,G_CONCENTRATE,G_SETUP,G_GRAND_FINALE},
        {D_REBOUND,D_EQUILIBRIUM,D_ECHO_FORM,D_TURBO,D_SUNDER,D_METEOR_STRIKE,D_HYPER_BEAM,D_RECYCLE,D_CORE_SURGE},
        {W_PROSTRATE,W_BLASPHEMY,W_DEVOTION,W_FOREIGN_INFLUENCE,W_ALPHA,W_MENTAL_FORTRESS,W_SPIRIT_SHIELD,W_WISH,W_FORESIGHT}
    };
    static const int stage[4][3]={{1,3,4},{1,3,5},{1,2,3},{1,2,3}};
    int h=BASE(id)>=W_ALPHA?3:BASE(id)>=D_AGGREGATE?2:BASE(id)>=G_A_THOUSAND_CUTS?1:0;
    if(!r->unlocks[h])return true;
    for(int i=0;i<9;i++)if(packs[h][i]==BASE(id))return r->unlocks[h]>stage[h][i/3];
    return true;
}
static inline bool pool_relic(const Run*r,int id){
    if(id>=I_OldLocket)return slot5_run(r)&&slot5_present()&&id<I_END&&r->hUnlock>=hermit_tier(id,true);
    if(id>=I_DimensionalCoin)return false;
    static const int entries[][3]={
        {I_Omamori,0,2},{I_BlueCandle,0,5},{I_DuVuDoll,1,2},
        {I_PrayerWheel,0,2},{I_Shovel,0,2},{I_DeadBranch,0,5},{I_SingingBowl,0,5},
        {I_SmilingMask,1,2},{I_TinyChest,1,2},{I_ArtOfWar,1,4},{I_Courier,1,4},{I_PandorasBox,1,4},
        {I_GoldPlatedCables,2,4},{I_Turnip,2,4},{I_RunicCapacitor,2,4},
        {I_EmotionChip,2,5},{I_SymbioticVirus,2,5},{I_DataDisk,2,5},
        {I_Akabeko,3,4},{I_Duality,3,4},{I_CeramicFish,3,4},
        {I_StrikeDummy,3,5},{I_TeardropLocket,3,5},{I_CloakClasp,3,5}
    };
    for(unsigned i=0;i<sizeof entries/sizeof *entries;i++)if(entries[i][0]==id){
        int level=r->unlocks[entries[i][1]];return !level||level>entries[i][2];
    }
    return true;
}
static inline int color_first(const Run*r){return slot5_run(r)?S5_FIRST:r->silent==3?W_ALPHA:r->silent==2?D_AGGREGATE:r->silent?G_A_THOUSAND_CUTS:0;}
static inline int color_end(const Run*r){return slot5_run(r)?S5_END:r->silent==3?W_BETA:r->silent==2?S_RITUAL_DAGGER:r->silent?G_SHIV:C_WOUND;}
static inline bool basic_card(int id){return BASE(id)==H_Strike_Hermit||BASE(id)==H_Defend_Hermit||BASE(id)==W_STRIKE||BASE(id)==W_DEFEND||BASE(id)<=1||BASE(id)==G_STRIKE||BASE(id)==G_DEFEND||BASE(id)==D_DEFEND||BASE(id)==D_STRIKE;}
static inline bool colour_allowed(const Run*r,int id){
    if(id<0||id>=W_BETA||id==G_SHIV||(id>=C_WOUND&&id<G_A_THOUSAND_CUTS)||(id>=S_RITUAL_DAGGER&&id<W_ALPHA))return false;
    int owner=id>=W_ALPHA?3:id>=D_AGGREGATE?2:id>=G_A_THOUSAND_CUTS?1:0;
    return owner==r->silent||daily_has(r,MOD_DIVERSE)||daily_has(r,MOD_RED+owner);
}
int random_coloured(const Run*r,int type);
bool add_opening_card(Run*r,int id);
static inline const char*owner_name(int id){return slot5_card(id)?slot5_name():is_curse(id)?"Проклятие":BASE(id)>=W_BETA?"Бесцветная":BASE(id)>=W_ALPHA?"Созерцательница":BASE(id)>=S_RITUAL_DAGGER?"Бесцветная":BASE(id)>=D_AGGREGATE?"Дефект":BASE(id)>=G_A_THOUSAND_CUTS&&BASE(id)!=G_SHIV?"Безмолвная":BASE(id)>=C_APOTHEOSIS?"Бесцветная":"Латоносец";}
#define ASCEND_ONE (1u<<28)
#define RUBY (1u<<29)
#define EMERALD (1u<<30)
#define SAPPHIRE (1u<<31)
#define ALL_KEYS (RUBY|EMERALD|SAPPHIRE)
static inline int floor_number(const Run*r){return r->floor+(r->act==4?51+(r->difficulty==20):r->act==3?34+(r->secondBoss!=0):r->act==2?17:0);}
void enter_city(Run*r);
void enter_act(Run*r,int act);

enum { WAVE_CHANNEL=-5, WAVE_FISSION=-4, WAVE_EVOKE=-3, WAVE_ALL=-2, WAVE_RANDOM=-1 };
enum OrbPhase { ORB_IDLE, ORB_START, ORB_END, ORB_DARKEN };
enum OrbKind { O_EMPTY, O_LIGHTNING, O_FROST, O_DARK, O_PLASMA };
typedef struct {int kind,charge;} Orb;
typedef struct Battle {
    int aim,ward,aimBlock,aimTurn,s5Draw;
    int hDouble,hTriggered,hReturn,hPrevious,hBasic,hDesire,hBig,hBonus;
    int hCombo,hBrawl,hStrike,hNoon,hPower,hEternal,hAdapt,hCoalesce;
    int hAmount,hFatal,hCounter,hForced,hComboSpent,hBonusHit;
    int hAdaptPending,hGhost,hGlass,hLocket,hEnemyTurn,hDrained;

    int stance,stanceSerial,mantra,mantraTotal,devotion,fortress,rushdown,nirvana,likeWater;
    int hymn,collect,study,omega,foresee,establish,master,fasting,deva,devaGain,fury;
    int blasphemy,swivel,waveHand,lastType,vault,scryN,scryDraw,scryStart,scryPending,scryHit,scryBlock;
    Orb orbs[10];
    int slots,orbN,focus,lightning,frost,bias,loop,electro,staticShock;
    int echo,echoUsed,amplify,storm,heatsinks,learning,hello,creative,repair;
    int equilibrium,rebound,topDeck,powers,claw,chip;
    int orbSerial,orbKind,orbSlot,orbEvoke,orbValue,orbLoss[MAX_ENEMIES];
    unsigned orbTargets;
    int channelSerial,channelKind,playChannel;
    // Counts are per slot so Loop never needs an unbounded action queue.
    int orbRepeats[10],orbPhase,orbDraw,channelLeft,channelNext;

    Run *run;
    unsigned ai;
    RoomType room;
    int plate,regen,thorns,dup,ritual,tempDex,buffer,intangible,clay,skull,escaped;
    int attacks,skills,firstAttack,playedTypes,confused,toolbox,handLimit,chosen,copies;
    int noBlock,magnet,mayhem,bomb[3],sadist,panache,restore[MAX_ENEMIES];
    int recovered,decayVuln,hex;
    int timeStop,constrict,lessDraw,beat,facing;
    int accuracy,envenom,fumes,blades,blur,nextBlock,nextDraw,nextEnergy,doubleNext,doubleNow;
    int cuts,afterImage,burst,retain,tools,dexLoss,discards,remaining,retainMask,ending;
    int night[MAX_HAND],nightN;
    // Interactive battles yield between waves. Simulations drain the same sequence synchronously.
    bool paced,waitingReplay,poisonPending;
    void (*cardMoved)(int id,int destination);
    // Actual loss before revival or healing. Absorbed is spent Block only.
    void (*cardHurt)(int id,int loss,int absorbed);
    void (*fireHit)(int source,int target,int loss);
    uint8_t relicGlow[I_END];
    int waves,waveTarget,waveDamage,waveCard,flaskFrom,flaskTo;
    int hitCount,hitTarget[40],hitCard[40],hitDamage[40];
    Fighter p;
    int energy, maxEnergy, drawPerTurn, metal, demon, enrage, shift, threshold;
    int flex,noDraw,encounter,bookTurn,codexTurn;
    int barricade,berserk,brutality,combust,combustHP,corruption,dark,twice,evolve;
    int feel,fire,flame,jugger,rage,rupture,hpLoss;
    int burnt[MAX_PILE],burntN;
    enum Pick pick;
    int options[MAX_PILE],optionN,active,activeTarget,forceBurn,replay;
    AutoPlay queue[16];
    int queueN,autoBudget;
    // Triggers queued behind a card's own actions. A pending choice pauses the queue.
    struct {int kind,amount;} triggers[MAX_PILE];
    int triggerN,resolving;
    int drawPending,drawing;
    char error[96];
    int draw[MAX_PILE], drawN, hand[MAX_HAND], handN, disc[MAX_PILE], discN;
    Enemy e[MAX_ENEMIES]; int eN;
    int turn, cardsThisTurn;
    char log[96];
    int *piles,pileCap;
} Battle;
// Four equal lanes for the draw, discard, exhaust and choice lists.
#define PILE(b,field,lane) ((b)->piles?(b)->piles+(b)->pileCap*(lane):(b)->field)
#define DRAW_OF(b) PILE(b,draw,0)
#define DISC_OF(b) PILE(b,disc,1)
#define BURNT_OF(b) PILE(b,burnt,2)
#define OPTIONS_OF(b) PILE(b,options,3)
static inline int pile_capacity(const Battle*b){return b->pileCap?b->pileCap:MAX_PILE;}
static inline bool reserve_piles(Battle*b,int n){
    int cap=pile_capacity(b);
    if(n<=cap)return true;
    if(n>INT_MAX/16)return false;
    while(cap<n)cap=cap>INT_MAX/32?n:cap*2;
    int *p=malloc((size_t)cap*4*sizeof *p);
    if(!p)return false;
    memcpy(p,DRAW_OF(b),b->drawN*sizeof *p);
    memcpy(p+cap,DISC_OF(b),b->discN*sizeof *p);
    memcpy(p+2*cap,BURNT_OF(b),b->burntN*sizeof *p);
    memcpy(p+3*cap,OPTIONS_OF(b),b->optionN*sizeof *p);
    free(b->piles);b->piles=p;b->pileCap=cap;return true;
}
static inline int pile_total(const Battle*b){return b->handN+b->drawN+b->discN+b->burntN+b->queueN;}


/* data.c */
extern const CardDef CARDS[],PLUS[];   extern const int CARD_COUNT;
extern const RelicDef RELICS[]; extern const int RELIC_COUNT;
extern const EnemyDef ENEMIES[];
enum { CARD_STRIKE = 0, CARD_DEFEND = 1, RELIC_STARTER = 0 };
void gen_card_reward(Run *r, RoomType room, int out[3]);
int  gen_relic_reward(Run *r);                 /* -1 если все собраны */
Move enemy_intent(const Enemy *e);
void plan_act(Run *r);
int boss_kind(const Run *r);
void enemy_damaged(Battle *b,Enemy *e,int lost,bool attack);
void init_enemy(Battle *b,Enemy *e,int kind,int hp);
void spawn_encounter(Battle *b, RoomType room);

/* battle.c */
int  calc_damage(const Fighter *src, const Fighter *dst, int base);
void gain_block(Fighter *f, int n);
int limit_enemy_damage(const Battle *b,const Enemy *e,int damage,bool attack);
void attack_enemy(Battle *b, int t, int base);
void damage_all_raw(Battle *b, int n);
void fire_all(Battle *b,int source,int n);
void fire_enemy(Battle *b,int source,int target,int n);
int h_discount(const Battle*b,int id,int amount);
void draw_cards(Battle *b, int n);
void battle_start(Battle *b, Run *r, RoomType room);
int first_playable(const Battle *b);
static inline bool slot5_center(int i,int count){
    return count>0&&i>=(count-1)/2&&i<=count/2;
}
static inline bool slot5_bonus(int id){return HERMIT_DEAD_ON(BASE(id));}
static inline bool slot5_ready(const Battle*b,int i){
    return (unsigned)i<(unsigned)b->handN&&slot5_bonus(b->hand[i])&&(b->aim||slot5_center(i,b->handN));
}
bool play_card(Battle *b, int handIdx, int target);
void end_turn(Battle *b);
static inline bool pending_strikes(const Battle*b){return b->waves||b->waitingReplay;}
void advance_strike(Battle*b);
int  battle_result(const Battle *b);           /* 1 победа, -1 поражение, 0 идёт */
void battle_finish(Battle *b);
void run_new(Run *r);




void enemies_begin(Battle *b);
void poison_tick(Battle *b);
bool enemy_step(Battle *b,int index,int hit_no);
void enemies_end(Battle *b);


int choose_card_tier(Run *r,RoomType room,int roll);
int relic_of_tier(Run *r,int tier);
int bell_relic(Run *r,int tier);
void take_relic(Run *r,int id);
bool potion_roll(Run *r,int roll);
int chest_roll(Run *r,int *coins,int *size);



static inline const CardDef *card_def(int id){return slot5_card(id)?slot5_def(id):(LEVEL(id)?PLUS:CARDS)+BASE(id);}
static inline bool numbered_upgrade(int id){
    return BASE(id)==C_SEARING_BLOW||BASE(id)==H_Strike_Hermit||BASE(id)==H_Defend_Hermit;
}
int hermit_product(int id,int energy);
bool upgradable(int id);
int upgraded(int id);
int card_cost(const Battle *b,int id);
int card_damage(const Battle *b,int id,int target);
void render_description(const Battle *b,int id,int target,char *out,int cap,const char *s);
void describe_card(const Battle *b,int id,int target,char *out,int cap);
bool choose_card(Battle *b,int choice);
int option_card(const Battle *b,int i);
void debuff(Fighter *f,int *value,int delta);
void player_block(Battle *b,int amount);
void self_loss(Battle *b,int amount);
void lose_to_card(Battle *b,int id,int amount);
void take_card_damage(Battle *b,int id,int amount);
void exhaust_card(Battle *b,int id);
void end_hand(Battle *b);
void draw_status(Battle *b,int id);
void card_hit_enemy(Battle *b,int t,int damage);
void raw_enemy(Battle *b,int t,int amount);
void take_player_damage(Battle *b,int damage);
void on_hp_loss(Battle *b,bool card);
typedef struct { const char *name,*desc; int rarity; } PotionDef;
extern const PotionDef POTIONS[P_END];
enum Goods { GOODS_CARD,GOODS_RELIC,GOODS_POTION,GOODS_PURGE,GOODS_GOLD,GOODS_PICK };
typedef struct {int type,id,price;bool sold,sale;} Offer;
typedef struct {Offer stock[14];} Shop;
bool has_relic(const Run *r,int id);
#define HAS(x) has_relic(b->run,I_##x)
// Keep preview queries pure. Only call PROC from an effect being resolved.
static inline bool flash_relic(Battle *b,int id){
    if(!has_relic(b->run,id))return false;
    b->relicGlow[id]=42;
    return true;
}
#define PROC(x) flash_relic(b,I_##x)
int slots(const Run *r);
int *slot(Run *r,int i);
int empty_slot(Run *r);
int roll_potion(const Run*r);
void run_silent(Run*r);
void run_defect(Run*r);
void channel(Battle*b,int kind);
void channel_many(Battle*b,int kind,int count);
bool pulse_next(Battle*b);
void finish_orbs(Battle*b);
void orb_start(Battle*b);
void orb_end(Battle*b);
int orb_value(const Battle*b,Orb o,bool evoke);
void add_slots(Battle*b,int amount);
void poison_target(Battle*b,int t,int amount);
void opening_book(Battle *b);
bool request_retain(Battle*b);
int intent_damage(const Battle*b,const Enemy*e,int base);
bool bottled(const Run*r,int index);
void remove_card(Run*r,int index);
int transformed(const Run*r,int id);
void run_watcher(Run*r);
void watcher_start(Battle*b);
void watcher_open(Battle*b);
void watcher_resume_draw(Battle*b,int extra);
void watcher_scry_start(Battle*b,int extra);
void after_scry(Battle*b);
void watcher_shuffle(Battle*b);
int egg(const Run *r,int id);
void gain_gold(Run *r,int amount);
void heal_run(Run *r,int amount);
bool acquire_card(Run *r,int id);
void shop_open(Run *r,Shop *shop);
int price_of(const Run *r,Offer item);
bool purchase(Run *r,Shop *shop,int i,int index);
int reward_cards(Run *r,RoomType room,int *out);
int roll_cards(Run *r,RoomType room,int *out,bool combat);
void heal_battle(Battle *b,int n);
void on_shuffle(Battle *b);
void start_powers(Battle *b);
bool drink(Battle *b,int i,int target);
void on_skull(Battle *b);

int adjust_block(const Battle *b,int amount);
int card_block(const Battle *b,int id);
