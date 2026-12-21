#include "source/game.h"
#include <stddef.h>
#include "video_case.h"
#include "save_test.h"
#define RESET() do {run_new(&r); b=(Battle){.run=&r,.p={80,80},.energy=10,.maxEnergy=3,.eN=1,.e={{.f={100,100},.alive=true,.kind=9}}};} while(0)
#define PLAY(i) do{b.hand[b.handN++]=(i);CHECK(play_card(&b,b.handN-1,0));}while(0)
static unsigned seed=123;
int rand(void){seed=1664525*seed+1013904223;return (int)(seed>>1);}
int snprintf(char *s,size_t n,const char *fmt,...){if(n)*s=0;return 0;}
#define CHECK(x) if(!(x))return __LINE__
int test(void){
    Run r;Battle b;
    int saveError=save_tests();if(saveError)return 26000+saveError;
#include "act_checks.inc"
#include "city_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 5000+__LINE__
#include "beyond_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 1000+__LINE__
#include "economy_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 9000+__LINE__
#include "silent_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 12000+__LINE__
#include "defect_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 15000+__LINE__
#include "watcher_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return 27000+__LINE__
#include "content27_checks.inc"
#undef CHECK
#define CHECK(x) if(!(x))return __LINE__
    run_new(&r);
    CHECK(r.hp==80 && r.deckN==10 && r.deck[9]==5);
    r.boss=4;battle_start(&b,&r,ROOM_BOSS);
    CHECK(b.handN==5 && b.drawN==5 && b.energy==3);
    b.hand[0]=5;
    CHECK(play_card(&b,0,0) && b.e[0].f.hp==232 && b.e[0].f.vuln==2);
    b.hand[0]=0;
    CHECK(play_card(&b,0,0) && b.e[0].f.hp==223 && !b.energy);
    b.hand[0]=1;
    CHECK(!play_card(&b,0,0));
    b.p.hp=0;battle_finish(&b);
    CHECK(r.hp==0 && battle_result(&b)==-1);
    run_new(&r);battle_start(&b,&r,ROOM_NORMAL);
    b.p.hp=60;damage_all_raw(&b,999);battle_finish(&b);
    CHECK(r.hp==66 && battle_result(&b)==1);
    for(int id=0;id<CARD_COUNT;id++)for(int level=0;level<=1;level++){
        RESET();
        int card=id+UPGRADE*level;
        const CardDef *c=card_def(card);
        CHECK(upgraded(id)==id+UPGRADE&&upgradable(card)==(!level||id==C_SEARING_BLOW));
#include "card_checks.inc"
        if(c->type==T_POWER){CHECK(!b.discN&&!b.burntN);}
        else if(c->exhaust){CHECK(b.burntN&&b.burnt[b.burntN-1]==card);}
        else {CHECK(b.discN&&BASE(b.disc[b.discN-1])==id);}
    }
    RESET();video_case(&b,&r);
    CHECK(card_damage(&b,C_PERFECTED_STRIKE,0)==20);
    CHECK(play_card(&b,0,0)&&b.e[0].f.hp==41);
    CHECK(play_card(&b,0,0)&&b.e[0].f.hp==32&&b.pick==PICK_HEAD&&b.optionN==6);
    CHECK(!play_card(&b,0,0)&&!choose_card(&b,6)&&option_card(&b,5)==C_PERFECTED_STRIKE);
    CHECK(choose_card(&b,5)&&b.discN==6&&b.disc[5]==C_HEADBUTT);
    draw_cards(&b,1);CHECK(b.hand[3]==C_PERFECTED_STRIKE);
    RESET();PLAY(C_CORRUPTION);PLAY(C_DARK_EMBRACE);PLAY(C_FEEL_NO_PAIN);
    b.draw[b.drawN++]=C_STRIKE;
    int energy=b.energy;
    CHECK(!card_cost(&b,C_SENTINEL));PLAY(upgraded(C_SENTINEL));
    CHECK(b.energy==energy+3&&b.handN==1&&b.p.block==11&&b.burntN==1);
    RESET();PLAY(C_EVOLVE);PLAY(C_FIRE_BREATHING);
    b.draw[0]=C_STRIKE;b.draw[1]=C_VOID;b.draw[2]=C_WOUND;b.drawN=3;
    energy=b.energy;draw_cards(&b,1);
    CHECK(b.handN==3&&b.e[0].f.hp==88&&b.energy==energy-1&&!play_card(&b,0,0));
    // Creating Wounds is not a draw. An actual draw triggers once for a
    // Curse and again for Burn+. Evolve draws only for the status.
    RESET();b.e[1]=b.e[0];b.eN=2;b.e[1].f.block=8;
    PLAY(C_FIRE_BREATHING+UPGRADE);PLAY(C_EVOLVE);PLAY(C_POWER_THROUGH);
    CHECK(b.e[0].f.hp==100&&b.handN==2);
    b.draw[0]=C_STRIKE;b.draw[1]=C_BURN+UPGRADE;b.draw[2]=K_INJURY;b.drawN=3;
    draw_cards(&b,1);CHECK(b.handN==3&&b.e[0].f.hp==90&&b.e[1].f.hp==98);
    draw_cards(&b,1);CHECK(b.handN==5&&b.e[0].f.hp==80&&b.e[1].f.hp==88);
    b.p.block=1;enemies_begin(&b);CHECK(b.p.hp==77&&!b.p.block&&b.e[0].f.hp==80);
    RESET();PLAY(C_FIRE_BREATHING);b.handN=MAX_HAND;b.draw[b.drawN++]=C_BURN;
    draw_cards(&b,1);CHECK(b.drawN==1&&b.e[0].f.hp==100);
    RESET();PLAY(C_FLAME_BARRIER+UPGRADE);b.p.block=40;
    b.e[0].kind=GREMLIN_LEADER;b.e[0].move=0;
    for(int i=0;i<3;i++){
        CHECK(enemy_step(&b,0,i)==(i<2));
        CHECK(b.p.hp==80&&b.e[0].f.hp==100-6*(i+1));
    }
    RESET();PLAY(C_DOUBLE_TAP);PLAY(C_BASH);
    CHECK(b.e[0].f.hp==80&&b.e[0].f.vuln==4&&b.discN==2);
    RESET();b.eN=2;b.e[1]=b.e[0];b.e[0].f.hp=3;
    PLAY(C_DOUBLE_TAP);PLAY(C_STRIKE);CHECK(!b.e[0].alive&&b.e[1].f.hp==100);
    RESET();PLAY(C_DOUBLE_TAP);PLAY(C_RAMPAGE);
    CHECK(b.e[0].f.hp==79&&card_damage(&b,b.disc[1],0)==18);
    RESET();PLAY(C_DOUBLE_TAP);b.draw[b.drawN++]=C_RAMPAGE;PLAY(C_HAVOC);
    CHECK(b.e[0].f.hp==79&&card_damage(&b,b.burnt[0],0)==18);
    RESET();PLAY(C_DARK_EMBRACE);b.hand[b.handN++]=C_DEFEND;PLAY(C_TRUE_GRIT);
    CHECK(b.handN==1&&b.hand[0]==C_TRUE_GRIT&&!b.discN&&b.burnt[0]==C_DEFEND);
    RESET();PLAY(C_EVOLVE);b.draw[0]=C_STRIKE;b.draw[1]=C_STRIKE;b.draw[2]=C_STRIKE;b.draw[3]=C_WOUND;b.drawN=4;
    PLAY(C_BATTLE_TRANCE);CHECK(b.handN==3&&b.drawN==1);
    RESET();PLAY(C_FEEL_NO_PAIN);PLAY(C_DARK_EMBRACE);PLAY(C_JUGGERNAUT);
    b.draw[0]=b.draw[1]=b.draw[2]=C_STRIKE;b.drawN=3;
    b.hand[0]=C_SENTINEL;b.hand[1]=C_WOUND;b.handN=2;
    PLAY(C_FIEND_FIRE);CHECK(b.handN==3&&b.burntN==3&&b.p.block==9&&b.e[0].f.hp==71);
    CHECK(!b.resolving&&!b.triggerN&&b.energy==5);
    RESET();PLAY(C_DOUBLE_TAP);b.energy=3;PLAY(C_WHIRLWIND);
    CHECK(!b.energy&&b.e[0].f.hp==70);
    RESET();PLAY(C_FLEX);PLAY(C_LIMIT_BREAK);CHECK(b.p.str==4);
    enemies_begin(&b);CHECK(b.p.str==2);
    RESET();PLAY(C_RUPTURE);PLAY(C_HEMOKINESIS);
    CHECK(b.p.str==1&&b.p.hp==78&&b.e[0].f.hp==85&&card_cost(&b,C_BLOOD_FOR_BLOOD)==3);
    take_player_damage(&b,5);CHECK(b.p.str==1&&card_cost(&b,upgraded(C_BLOOD_FOR_BLOOD))==1);
    RESET();b.hand[0]=C_STRIKE;b.hand[1]=C_DEFEND;b.handN=2;PLAY(C_ARMAMENTS);
    CHECK(b.pick==PICK_ARM&&choose_card(&b,0)&&LEVEL(b.hand[0])&&!LEVEL(b.hand[1]));
    PLAY(upgraded(C_ARMAMENTS));CHECK(LEVEL(b.hand[1])&&!LEVEL(r.deck[0]));
    CHECK(card_damage(&b,upgraded(upgraded(C_SEARING_BLOW)),0)==21);
    RESET();b.e[0].f.hp=9;PLAY(upgraded(C_FEED));CHECK(b.p.hp==84&&r.maxhp==84);
    RESET();b.eN=2;b.e[1]=b.e[0];b.e[0].f.hp=2;b.e[1].f.block=3;b.p.hp=60;
    PLAY(C_REAPER);CHECK(b.p.hp==63);
    RESET();b.hand[0]=C_DEFEND;b.hand[1]=C_STRIKE;b.handN=2;PLAY(upgraded(C_TRUE_GRIT));
    CHECK(b.pick==PICK_GRIT&&choose_card(&b,1)&&b.burnt[0]==C_STRIKE);
    PLAY(C_EXHUME);CHECK(b.hand[1]==C_STRIKE&&b.burnt[0]==C_EXHUME);
    PLAY(upgraded(C_DUAL_WIELD));CHECK(b.handN==4&&b.hand[3]==C_STRIKE);
    PLAY(C_BURNING_PACT);CHECK(b.pick==PICK_PACT&&choose_card(&b,0)&&b.burnt[1]==C_DEFEND);
    RESET();b.draw[0]=C_BASH;b.draw[1]=C_STRIKE;b.drawN=2;PLAY(upgraded(C_WARCRY));
    CHECK(b.pick==PICK_WAR&&choose_card(&b,1)&&b.draw[0]==C_BASH);
    PLAY(C_HAVOC);CHECK(b.e[0].f.hp==92&&b.burnt[1]==C_BASH);
    RESET();PLAY(C_BARRICADE);PLAY(C_JUGGERNAUT);PLAY(C_DEFEND);PLAY(C_ENTRENCH);
    CHECK(b.p.block==10&&b.e[0].f.hp==90);enemies_end(&b);CHECK(b.p.block==10);
    RESET();PLAY(C_FLAME_BARRIER);b.e[0].kind=4;b.e[0].move=3;b.shift=99;
    end_turn(&b);CHECK(b.e[0].f.hp==84&&b.p.hp==72&&!b.flame);
    RESET();PLAY(C_POWER_THROUGH);PLAY(C_SECOND_WIND);CHECK(b.burntN==2&&b.p.block==25);
    RESET();PLAY(C_RAMPAGE);CHECK(card_damage(&b,b.disc[0],0)==13);
    RESET();PLAY(C_BATTLE_TRANCE);b.draw[b.drawN++]=C_STRIKE;draw_cards(&b,1);CHECK(!b.handN);
    RESET();b.hand[0]=C_CLASH;b.hand[1]=C_DEFEND;b.handN=2;CHECK(!play_card(&b,0,0));
    CHECK(play_card(&b,1,0)&&play_card(&b,0,0));
    RESET();b.e[0].kind=8;b.e[0].move=1;b.e[0].f.artifact=1;
    PLAY(C_UPPERCUT);CHECK(!b.e[0].f.weak&&!b.e[0].f.artifact&&b.e[0].f.vuln==1);
    enemy_step(&b,0,0);CHECK(b.discN==3&&b.disc[1]==C_DAZED&&b.disc[2]==C_DAZED);
    RESET();b.e[0].kind=12;b.e[0].move=2;enemy_step(&b,0,0);
    CHECK(b.p.hp==73&&b.discN==1&&b.disc[0]==C_SLIMED);
    draw_cards(&b,1);CHECK(play_card(&b,0,0)&&b.energy==9&&b.burnt[0]==C_SLIMED);
    RESET();b.p.frail=1;PLAY(C_DEFEND);CHECK(b.p.block==3);
    RESET();PLAY(C_FEEL_NO_PAIN);b.hand[0]=C_DAZED;b.hand[1]=C_GHOSTLY_ARMOR;b.handN=2;
    enemies_begin(&b);CHECK(b.burntN==2&&b.p.block==6);
    RESET();PLAY(C_BRUTALITY);PLAY(C_BERSERK);PLAY(C_DEMON_FORM);PLAY(C_RUPTURE);
    b.draw[b.drawN++]=C_DEFEND;enemies_end(&b);
    CHECK(b.energy==4&&b.p.hp==79&&b.p.str==3&&b.handN==1);
    for(int t=0;t<100;t++){
        run_new(&r);r.rareOffset=0;
        CHECK(choose_card_tier(&r,ROOM_NORMAL,t)==(t<3?R_RARE:t<40?R_UNCOMMON:R_COMMON));
        r.rareOffset=0;
        CHECK(choose_card_tier(&r,ROOM_ELITE,t)==(t<10?R_RARE:t<50?R_UNCOMMON:R_COMMON));
        CHECK(potion_roll(&r,t)==(t<40));
        CHECK(r.potionMod==(t<40?-10:10));
        for(int j=0;j<14;j++){
            int a=r.prev,before=r.prev2;
            battle_start(&b,&r,ROOM_NORMAL);
            CHECK(b.encounter!=a&&b.encounter!=before&&b.eN>=1&&b.eN<=5);
            CHECK((j<3)==(b.encounter<=4));
            int prev=r.lastElite;
            battle_start(&b,&r,ROOM_ELITE);CHECK(prev!=r.lastElite);
        }
    }
    run_new(&r);
    for(int i=0;i<60;i++)choose_card_tier(&r,ROOM_NORMAL,99);
    CHECK(r.rareOffset==40);
    CHECK(choose_card_tier(&r,ROOM_NORMAL,0)==R_RARE&&r.rareOffset==-5);
    run_new(&r);
    r.boss=4;battle_start(&b,&r,ROOM_BOSS);
    b.e[0].move=3;enemies_begin(&b);
    for(int j=0;j<4;j++){
        CHECK(enemy_step(&b,0,j)==(j<3));
        CHECK(b.p.hp==80-5*(j+1));
    }
    enemies_end(&b);CHECK(b.turn==2);
    for(int j=0;j<2000;j++){
        memset(r.spent,0,sizeof r.spent);
        int money,size,id=chest_roll(&r,&money,&size);
        CHECK(id>0&&id<RELIC_COUNT&&size>=0&&size<=2);
        int tier=RELICS[id].rarity;
        if(!size)CHECK(tier!=R_RARE);
        if(size==2)CHECK(tier!=R_COMMON);
        if(money)CHECK(money>=22*(size+1)&&money<=28*(size+1));
    }
    for(int k=0;k<300;k++){
        run_new(&r);
        for(int i=0;i<MAX_RELICS;i++){
            int relic=gen_relic_reward(&r);
            if(i==MAX_RELICS-1){CHECK(relic==-1);break;}
            CHECK(relic>0 && relic<RELIC_COUNT);
            r.relics[r.relicN++]=relic;
        }
        run_new(&r);
        for(int i=0;i<15;i++){
            int cards[3];gen_card_reward(&r,i%3,cards);
            for(int j=0;j<3;j++){CHECK(cards[j]>=0&&cards[j]<CARD_COUNT&&CARDS[cards[j]].rarity<R_STARTER);}
            CHECK(cards[0]!=cards[1] && cards[1]!=cards[2] && cards[0]!=cards[2]);
            r.deck[r.deckN++]=k%2?upgraded(cards[0]):cards[0];
        }
        r.floor=k%15;
        battle_start(&b,&r,k%3);
        for(int turn=0;turn<60 && !battle_result(&b);turn++){
            for(int j=b.handN-1;j>=0 && !battle_result(&b);j--){
                play_card(&b,j,0);
                while(b.pick){CHECK(choose_card(&b,0));}
                CHECK(b.handN<=10 && b.energy>=0 && b.drawN+b.discN+b.burntN+b.handN<=MAX_PILE);
            }
            if(!battle_result(&b))end_turn(&b);
        }
        CHECK(battle_result(&b));
    }
    return 0;
}
