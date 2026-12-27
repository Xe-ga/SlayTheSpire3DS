#pragma once
#include "game.h"

// Optional tail of the same CRC-protected checkpoint as the run. Never serialize
// pointers or labels. Store and reward snapshots are mutually exclusive. Combat has at most two card groups (Prayer Wheel).
enum { REWARD_SLOTS=5, LOOT_MAX=6, LOOT_GROUPS=2, LOOT_TAG=0x31544f4c, STORE_TAG=0x31504f53 };
enum LootTitle { LOOT_WIN, LOOT_ELITE, LOOT_EMERALD, LOOT_CHEST, LOOT_SAPPHIRE };
typedef struct {
    uint32_t tag;
    union {
        struct {
            uint8_t count,title,sold,focus,cardPage,selection;
            uint8_t type[LOOT_MAX],sizes[LOOT_GROUPS];
            int32_t id[LOOT_MAX],cards[LOOT_GROUPS][REWARD_SLOTS];
        };
        struct {
            int16_t stockId[14];
            uint16_t prices[14],soldMask,saleMask;
            uint8_t onRug,shopCursor;
        };
    };
} PendingRewards;
_Static_assert(sizeof(PendingRewards)==84,"reward checkpoint format");

static int stock_type(int i){
    return i<7?GOODS_CARD:i<10?GOODS_RELIC:i<13?GOODS_POTION:GOODS_PURGE;
}
static bool valid_rewards(const Run*r,const PendingRewards*m){
    if(m&&m->tag==STORE_TAG){
        if(r->resumeLane||r->draftTurn||r->secondBoss||m->onRug>1||m->shopCursor>=14||
           m->soldMask>>14||m->saleMask>>5)return false;
        for(int i=0;i<14;i++){
            int id=m->stockId[i];bool sold=(m->soldMask>>i)&1;
            if(!m->prices[i]&&!sold)return false;
            switch(stock_type(i)){
            case GOODS_CARD:
                if(id<0||id>=S5_END||(slot5_card(id)&&!slot5_run(r))||
                   (id>=CARD_COUNT&&id<C_APOTHEOSIS))return false;
                break;
            case GOODS_RELIC:
                if(id<(sold?-1:0)||id>=(slot5_run(r)?RELIC_COUNT:I_OldLocket))return false;
                break;
            case GOODS_POTION: if(id<=0||id>=(slot5_run(r)?P_END:P_Tonic))return false;break;
            case GOODS_PURGE: if(id)return false;break;
            }
        }
        return true;
    }
    if(!m||m->tag!=LOOT_TAG||!m->count||m->count>LOOT_MAX||m->focus>=m->count||
       m->title>LOOT_SAPPHIRE||m->cardPage>1||m->sold>=(1u<<m->count)-1||
       (m->sold&(1u<<m->focus))||r->resumeLane||r->draftTurn||r->secondBoss)return false;
    unsigned groups=0;
    for(int j=0;j<m->count;j++){
        int id=m->id[j];
        if(id<0)return false;
        switch(m->type[j]){
        case GOODS_GOLD: if(!id||id>99999)return false;break;
        case GOODS_RELIC: if(id>=(slot5_run(r)?RELIC_COUNT:I_OldLocket))return false;break;
        case GOODS_POTION: if(!id||id>=(slot5_run(r)?P_END:P_Tonic))return false;break;
        case GOODS_PICK:
            if(id>=LOOT_GROUPS||(groups&(1u<<id))||!m->sizes[id]||m->sizes[id]>REWARD_SLOTS)return false;
            groups|=1u<<id;
            for(int i=0;i<m->sizes[id];i++){
                int c=m->cards[id][i];
                if((unsigned)c>131071||BASE(c)>=S5_END||(slot5_card(c)&&!slot5_run(r))||
                   (BASE(c)>=CARD_COUNT&&BASE(c)<C_APOTHEOSIS))return false;
            }
            break;
        default:return false;
        }
    }
    return !m->cardPage||(m->type[m->focus]==GOODS_PICK&&m->selection<m->sizes[m->id[m->focus]]);
}
