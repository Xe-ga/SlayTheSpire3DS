// Only a verified, matching SD package makes the optional class available.
#include "../build/hermit_defs.h"
static bool installed5,s5English;
void slot5_install(void){installed5=true;}
bool slot5_present(void){return installed5;}
int slot5_health(void){return 75;}
void slot5_language(bool en){s5English=en;}
const char *slot5_name(void){return s5English?"The Hermit":"Отшельник";}
const CardDef *slot5_def(int id){
    static const CardDef missing={.name="Hermit",.desc="hermit.pack",.cost=-2,.type=T_STATUS};
    if(!slot5_card(id)||!installed5)return &missing;
    return &defs5[s5English][LEVEL(id)!=0][BASE(id)-S5_FIRST];
}
void slot5_start(Run*r){
    run_new(r);
    if(!installed5)return;
    r->addon=SLOT5_ID;r->variant=0;r->hUnlock=0;r->hp=r->maxhp=slot5_health();r->gold=99;
    r->relics[0]=I_OldLocket;r->deckN=10;
    for(int i=0;i<10;i++)DECK_OF(r)[i]=i<4?H_Strike_Hermit:i<8?H_Defend_Hermit:i==8?H_Snapshot:H_Covet;
}
