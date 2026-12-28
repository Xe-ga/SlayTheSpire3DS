#include "game.h"
#include <stdlib.h>

#include "catalog.inc"
#include "slot5_pack.inc"

/* ================= Реликвии ================= */
static void r_amulet(Battle *b, RelicHook ev, int a)    { if (ev == RH_BATTLE_END&&PROC(BurningBlood)) heal_battle(b, 6); }
static void r_flint(Battle *b, RelicHook ev, int a)     { if (ev == RH_BATTLE_START&&PROC(Vajra)) b->p.str += 1; }
static void r_bag(Battle *b, RelicHook ev, int a) { if (ev == RH_BATTLE_START&&PROC(BagOfPreparation)) draw_cards(b, 2); }
static void r_anchor(Battle*b,RelicHook ev,int a){if(ev==RH_BATTLE_START&&PROC(Anchor))player_block(b,10);}
static void r_glass(Battle*b,RelicHook ev,int a){if(ev==RH_TURN_START&&PROC(MercuryHourglass))damage_all_raw(b,3);}
static void r_horn(Battle*b,RelicHook ev,int a){if(ev==RH_ENEMY_KILLED&&PROC(GremlinHorn)){b->energy++;draw_cards(b,1);}}
static void r_lamp(Battle*b,RelicHook ev,int a){if(ev==RH_BATTLE_START&&PROC(Lantern))b->energy++;}
static void r_passive(Battle*b,RelicHook ev,int a){}
static void r_vial(Battle*b,RelicHook ev,int a){if(ev==RH_BATTLE_START&&PROC(BloodVial))heal_battle(b,2);}
static void r_marbles(Battle*b,RelicHook ev,int a){if(ev==RH_BATTLE_START&&PROC(BagOfMarbles))for(int i=0;i<b->eN;i++)debuff(&b->e[i].f,&b->e[i].f.vuln,1);}
static void r_pantograph(Battle*b,RelicHook ev,int a){if(ev==RH_BATTLE_START&&b->room==ROOM_BOSS&&PROC(Pantograph))heal_battle(b,25);}
static void r_cleat(Battle*b,RelicHook ev,int a){if(ev==RH_TURN_START&&b->turn==2&&PROC(HornCleat))player_block(b,14);}
const RelicDef RELICS[]={
    {"Горящая кровь","После победы +6 ОЗ.",R_STARTER,r_amulet},
    {"Ваджра","В начале боя +1 сила.",R_COMMON,r_flint},
    {"Сумка подготовки","В начале боя взять 2 карты.",R_COMMON,r_bag},
    {"Якорь","В начале боя 10 блока.",R_COMMON,r_anchor},
    {"Песочные часы","Каждый ход 3 урона всем.",R_UNCOMMON,r_glass},
    {"Рог гремлина","За убийство +1 энергия и карта.",R_UNCOMMON,r_horn},
    {"Фонарь","В начале боя +1 энергия.",R_COMMON,r_lamp},
    {"Флакон крови","В начале боя +2 ОЗ.",R_COMMON,r_vial},
    {"Мешок шариков","В начале боя 1 уязвимости всем врагам.",R_COMMON,r_marbles},
    {"Клубника","При получении +7 макс. ОЗ.",R_COMMON,r_passive},
    {"Груша","При получении +10 макс. ОЗ.",R_UNCOMMON,r_passive},
    {"Пантограф","В начале боя с боссом +25 ОЗ.",R_UNCOMMON,r_pantograph},
    {"Манго","При получении +14 макс. ОЗ.",R_RARE,r_passive},
    {"Старая монета","При получении +300 золота.",R_RARE,r_passive},
    {"Имбирь","Защита от слабости.",R_RARE,r_passive},
    {"Швартовая утка","14 блока на втором ходу.",R_UNCOMMON,r_cleat},
#include "items.inc"
const int RELIC_COUNT=sizeof RELICS/sizeof *RELICS;

const EnemyDef ENEMIES[]={
    {"Слизень",8,12,0,2,{{M_ATTACK,3,1},{M_WEAK,1}}},
    {"Красная вошь",10,15,0,2,{{M_ATTACK,6,1},{M_BUFF,3}}},
    {"Культист",48,54,0,2,{{M_BUFF,0},{M_ATTACK,6,1}}},
    {"Гремлин-ноб",82,86,0,3,{{M_BUFF,0},{M_ATTACK,14,1},{M_ATTACK,6,1}}},
    {"Страж",240,240,0,7,{{M_BLOCK,9},{M_ATTACK,32,1},{M_VULN,2},{M_ATTACK,5,4},{M_BUFF,0},{M_ATTACK,9,1},{M_ATTACK,8,2}}},
    {"Червь",40,44,0,3,{{M_ATTACK,11,1},{M_BUFF,3},{M_ATTACK,7,1}}},
    {"Синий работорговец",46,50,0,2,{{M_ATTACK,12,1},{M_ATTACK,7,1}}},
    {"Красный работорговец",46,50,0,3,{{M_ATTACK,13,1},{M_NET,1},{M_ATTACK,8,1}}},
    {"Часовой",38,42,0,2,{{M_ATTACK,9,1},{M_DAZE,2}}},
    {"Лагавулин",109,111,0,5,{{M_ATTACK,18,1},{M_ATTACK,18,1},{M_DRAIN,1},{M_SLEEP,0},{M_WAKE,0}}},
    {"Грибной зверь",22,28,0,2,{{M_ATTACK,6,1},{M_BUFF,3}}},
    {"Грабитель",44,48,0,5,{{M_ATTACK,10,1},{M_ATTACK,10,1},{M_BLOCK,6},{M_ATTACK,12,1},{M_ESCAPE,0}}},
    {"Кислотный слизень",28,32,0,3,{{M_ATTACK,10,1},{M_WEAK,1},{M_ATTACK,7,1}}},
    {"Большой слизень",65,69,0,4,{{M_ATTACK,16,1},{M_WEAK,2},{M_ATTACK,11,1},{M_SPLIT,0}}},
    {"Злой гремлин",20,24,0,1,{{M_ATTACK,4,1}}},
    {"Толстый гремлин",13,17,0,1,{{M_ATTACK,4,1}}},
    {"Гремлин-защитник",12,15,0,2,{{M_BLOCK,7},{M_ATTACK,6,1}}},
    {"Гремлин-вор",10,14,0,1,{{M_ATTACK,9,1}}},
    {"Шипастый слизень",10,14,0,1,{{M_ATTACK,5,1}}},
    {"Шипастый слизень",28,32,0,2,{{M_ATTACK,8,1},{M_FRAIL,1}}},
    {"Зелёная вошь",11,17,0,2,{{M_ATTACK,6,1},{M_WEAK,2}}},
    {"Шипастый слизень",64,70,0,3,{{M_ATTACK,16,1},{M_FRAIL,2},{M_SPLIT,0}}},
    {"Гремлин-маг",21,25,0,2,{{M_CHARGE,0},{M_ATTACK,25,1}}},
    {"Слизнебосс",140,140,0,4,{{M_SLIME,3},{M_CHARGE,0},{M_ATTACK,35,1},{M_SPLIT,0}}},
    {"Гексагост",250,250,0,9,{{M_CHARGE,0},{M_ATTACK,1,6},{M_ATTACK,6,1},{M_ATTACK,5,2},{M_ATTACK,6,1},{M_BUFF,2},{M_ATTACK,5,2},{M_ATTACK,6,1},{M_ATTACK,2,6}}},
#include "city_defs.inc"
#include "beyond_defs.inc"
};

int choose_card_tier(Run *r,RoomType room,int roll){
    if(room==ROOM_BOSS||(room==ROOM_ELITE&&daily_has(r,MOD_HUNTER)))return R_RARE;
    int rare=room==ROOM_ELITE?10:3;
    int uncommon=room==ROOM_ELITE?40:37;
    if(has_relic(r,I_NlothsGift))rare*=3;
    roll-=r->rareOffset;
    if(roll<rare){r->rareOffset=-5;return R_RARE;}
    if(roll<rare+uncommon)return R_UNCOMMON;
    if(r->rareOffset<40)r->rareOffset++;
    return R_COMMON;
}

static bool mixed_pool(const Run*r){
    return r->variant&&(r->modifiers&(RULE_BIT(MOD_DIVERSE)|RULE_BIT(MOD_RED)|RULE_BIT(MOD_GREEN)|RULE_BIT(MOD_BLUE)|RULE_BIT(MOD_PURPLE)));
}
int random_coloured(const Run*r,int type){
    int pool[CARD_TOTAL],n=0;
    bool mixed=mixed_pool(r);
    for(int j=mixed?0:color_first(r),end=mixed?W_BETA:color_end(r);j<end;j++)if((!mixed||colour_allowed(r,j))&&card_def(j)->rarity<R_STARTER&&
       (type<0||card_def(j)->type==type)&&pool_card(r,j))pool[n++]=j;
    return n?pool[rand()%n]:C_STRIKE;
}
static int random_card_of(const Run*r,int rarity, const int *excl, int exN, bool combat) {
    bool shard=combat&&has_relic(r,I_PrismaticShard);
    bool neutral=combat&&(daily_has(r,MOD_COLORLESS)||shard);
    int pool[CARD_TOTAL], n = 0;
    bool mixed=mixed_pool(r)||neutral;
    for(int i=mixed?0:color_first(r),end=mixed?W_BETA:color_end(r);i<end;i++){
        if(i>=C_APOTHEOSIS&&i<G_A_THOUSAND_CUTS){if(!neutral)continue;}
        else if(i==G_SHIV||(i>=S_RITUAL_DAGGER&&i<W_ALPHA)||card_def(i)->type==T_STATUS||
                (mixed&&!shard&&!colour_allowed(r,i)))continue;
        if (!pool_card(r,i)||card_def(i)->rarity != rarity) continue;
        bool skip = false;
        for (int j = 0; j < exN; j++) if (BASE(excl[j]) == i) skip = true;
        if (!skip) pool[n++] = i;
    }
    return n ? pool[rand() % n] : -1;
}

void gen_card_reward(Run *r, RoomType room, int out[3]) {
    for (int i = 0; i < 3; i++) {
        int c = -1;
        while (c < 0) c = random_card_of(r,choose_card_tier(r,room,rand()%100), out, i,true);
        out[i] = c;
    }
}

#include "economy.inc"

bool potion_roll(Run*r,int roll){
    if(has_relic(r,I_Sozu))return false;
    bool drop=has_relic(r,I_WhiteBeast)||roll<40+r->potionMod;
    r->potionMod+=drop?-10:10;
    return drop;
}

int chest_roll(Run*r,int *coins,int *size){
    int x=rand()%100,t=x<50?0:x<83?1:2;
    *size=t;
    // The same roll selects both gold and relic tier in AbstractChest.
    int roll=rand()%100;
    int common[]={75,35,0},nonrare[]={100,85,75},chance[]={50,35,50};
    int base=25*(t+1);
    *coins=roll<chance[t]?(base*(900+rand()%201)+500)/1000:0;
    int id=relic_of_tier(r,roll<common[t]?R_COMMON:roll<nonrare[t]?R_UNCOMMON:R_RARE);
    if(id<0)*coins+=50;
    return id;
}
