#include "game.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

bool upgradable(int id){
    if(BASE(id)==H_Strike_Hermit||BASE(id)==H_Defend_Hermit)return LEVEL(id)<255;
    return !is_curse(id)&&(BASE(id)>=W_ALPHA||BASE(id)<CARD_COUNT||(BASE(id)>=C_APOTHEOSIS&&BASE(id)<K_INJURY))&&(!LEVEL(id)||(BASE(id)==C_SEARING_BLOW&&LEVEL(id)<255));
}
int upgraded(int id){return upgradable(id)?id+UPGRADE:id;}
#define ONE_TURN (1<<26)
#define ZERO_PLAY (1<<27)
#define PERM_COST (7<<28)
#define RESET_TURN (FREE_TURN|ONE_TURN)
static int set_cost(int id,int n){return (id&~PERM_COST)|((n+1)<<28);}
// The caller supplies effective X (including Chemical X). Pure, also used by inspection.
int hermit_product(int id,int energy){
    switch(BASE(id)){
    case H_Midnight:return H_ImpendingDoom;
    case H_Manifest:return K_DECAY;
    case H_Misfire:return K_CLUMSY;
    case H_SprayPray:return K_DOUBT;
    case H_HighCaliber:return H_Strike_Hermit+(2+LEVEL(id))*UPGRADE;
    case H_TakeCover:{
        int n=energy+LEVEL(id);
        return set_cost(H_Defend_Hermit+(n>255?255:n)*UPGRADE,0);
    }
    default:return -1;
    }
}
int card_cost(const Battle *b,int id){
    const CardDef *c=card_def(id);
    int intrinsic=c->cost;
    if(BASE(id)==H_GoldenBullet){intrinsic-=GENETIC_BONUS(id);if(intrinsic<0)intrinsic=0;}
    if(!b)return intrinsic;
    if(c->cost==-2)return c->type==T_STATUS&&(is_curse(id)?HAS(BlueCandle):HAS(MedicalKit))?0:-2;
    if(b->swivel&&c->type==T_ATTACK)return 0;
    if((id&(FREE_TURN|ZERO_PLAY))||(b->corruption&&c->type==T_SKILL))return 0;
    if(id&ONE_TURN)return 1;
    if(id&PERM_COST)return (id>>28)-1;
    if(BASE(id)==H_GoldenBullet)return intrinsic;
    if(BASE(id)==H_HeroicBravado||BASE(id)==H_Desperado||BASE(id)==H_Maintenance)return c->cost+((id>>18)&255);
    if(BASE(id)==H_Shortfuse)return c->cost>b->hBasic?c->cost-b->hBasic:0;
    if(BASE(id)==D_FORCEFIELD)return c->cost>b->powers?c->cost-b->powers:0;
    if(BASE(id)==D_STREAMLINE){int n=(id>>18)&255;return c->cost>n?c->cost-n:0;}
    if(BASE(id)==G_MASTERFUL_STAB)return c->cost+b->hpLoss;
    if(BASE(id)==G_EVISCERATE)return c->cost>b->discards?c->cost-b->discards:0;
    if(BASE(id)==C_BLOOD_FOR_BLOOD)return c->cost>b->hpLoss?c->cost-b->hpLoss:0;
    return c->cost;
}
static bool h_basic(int id){
    return card_def(id)->strike||basic_card(id);
}
int h_discount(const Battle*b,int id,int amount){
    int price=card_cost(b,id);
    if(price<=0)return id;
    if(price<=amount)return id|FREE_TURN;
    return price-amount==1?id|ONE_TURN:id;
}
static int h_curses(const int *pile,int n){
    int total=0;while(n)total+=is_curse(pile[--n]);return total;
}
static int strikes(const int *pile,int n){
    int count=0;
    for(int i=0;i<n;i++)count+=card_def(pile[i])->strike;
    return count;
}
static int base_damage(const Battle *b,int id){
    const CardDef *c=card_def(id);
    int lv=LEVEL(id);
    if(BASE(id)==H_Strike_Hermit)return 6+lv*3;
    if(BASE(id)==C_SEARING_BLOW)return 12+lv*(lv+7)/2;
    if(BASE(id)==S_RITUAL_DAGGER)return c->damage+GENETIC_BONUS(id);
    if(!b)return c->damage;
    switch(BASE(id)){
    case H_Desperado:{int n=(id>>18)&255;return c->damage<<(n>10?10:n);}
    case H_BlackWind:return b->p.maxhp-b->p.hp;
    case H_CursedWeapon:return c->damage+(int)b->run->hWeapon;
    case H_Grudge:return c->damage+c->magic*(h_curses(b->hand,b->handN)+h_curses(DRAW_OF(b),b->drawN)+h_curses(DISC_OF(b),b->discN)+h_curses(BURNT_OF(b),b->burntN));
    case W_BRILLIANCE:return c->damage+b->mantraTotal;
    case W_WINDMILL_STRIKE:return c->damage+c->magic*((id>>18)&255);
    case D_CLAW:return c->damage+b->claw;
    case D_BLIZZARD:return c->magic*b->frost;
    case G_SHIV:return c->damage+b->accuracy;
    case G_GLASS_KNIFE:return c->damage-2*((id>>18)&255);
    case C_MIND_BLAST:return b->drawN;
    case C_HEAVY_BLADE:return c->damage+(c->magic-1)*b->p.str;
    case C_BODY_SLAM:return b->p.block;
    case C_RAMPAGE:return c->damage+((id>>18)&255);
    case C_PERFECTED_STRIKE:
        return c->damage+c->magic*(strikes(b->hand,b->handN)+strikes(DRAW_OF(b),b->drawN)+strikes(DISC_OF(b),b->discN));
    default:return c->damage;
    }
}
int card_damage(const Battle *b,int id,int target){
    int base=base_damage(b,id);
    if(BASE(id)==W_WISH)return base;
    if(!b||target<0||target>=b->eN)return base;
    int damage=base+b->p.str+b->firstAttack+3*(card_def(id)->strike&&HAS(StrikeDummy));
    if(card_def(id)->strike)damage+=b->hStrike;
    if(card_def(id)->type==T_ATTACK)damage+=b->hBonus+(b->resolving?b->hBonusHit:0);
    if(card_def(id)->type==T_ATTACK&&card_cost(b,id)==0&&HAS(WristBlade))damage+=4;
    int marks=card_def(id)->type==T_ATTACK?b->e[target].s5Mark:0;
    if(damage<=0&&!marks)return 0;
    if(damage<0)damage=0;
    int vul=b->e[target].f.vuln?(HAS(PaperFrog)?7:6):4;
    int pen=HAS(PenNib)&&b->run->count[I_PenNib]==9;
    int scaled=damage*(b->stance==WRATH?2:b->stance==DIVINITY?3:1)*(b->p.weak?3:4);
    return (scaled+4*marks)*vul*(1+pen)*(1+b->doubleNow)/16;
}
int adjust_block(const Battle *b,int amount){
    if(b&&b->noBlock)return 0;
    if(b){amount+=b->p.dex;if(amount<0)amount=0;}
    return b&&b->p.frail?amount*3/4:amount;
}
int card_block(const Battle *b,int id){
    int amount=card_def(id)->block;
    if(BASE(id)==H_Defend_Hermit)amount=5+3*LEVEL(id);
    if(BASE(id)==H_LowProfile&&b)amount+=card_def(id)->magic*((b->p.vuln>0)+(b->p.weak>0)+(b->p.frail>0)+(b->p.net>0)+(b->p.str<0)+(b->p.dex<0)+(b->noDraw>0)+(b->noBlock>0)+(b->hex>0)+(b->constrict>0)+(b->hPower>0));
    if(BASE(id)==W_WISH)return amount;
    if(BASE(id)==W_PERSEVERANCE)amount+=card_def(id)->magic*((id>>18)&255);
    if(BASE(id)==W_SPIRIT_SHIELD&&b){
        int n=b->handN;
        if(!b->resolving&&n)n--;
        amount=card_def(id)->magic*n;
    }
    if(BASE(id)==D_GENETIC_ALGORITHM)amount+=GENETIC_BONUS(id);
    if(BASE(id)==D_STACK)return adjust_block(b,amount+(b?b->discN:0));
    if(BASE(id)==D_STEAM_BARRIER)amount-=(id>>18)&255;
    if(amount<0)amount=0;
    return amount?adjust_block(b,amount):0;
}
void debuff(Fighter *f,int *value,int delta){
    if(f->hShoe&&delta>0&&(value==&f->vuln||value==&f->weak||value==&f->frail)&&!--delta)return;
    if(f->artifact>0)f->artifact--;
    else {*value+=delta;if(f->hDetermined&&delta)f->str+=f->hDetermined;}
}
static void afflict(Battle*b,Fighter*f,int*value,int n){
    bool apply=!f->artifact,newEffect=!*value||(value==&f->str&&*value>=0);
    debuff(f,value,n);
    if(apply&&newEffect&&f!=&b->p&&PROC(RedScarf))player_block(b,3);
    if(apply&&value==&f->vuln&&PROC(ChampionsBelt))afflict(b,f,&f->weak,1);
    if(apply&&b->sadist)for(int i=0;i<b->eN;i++)if(&b->e[i].f==f)fire_enemy(b,C_SADISTIC_NATURE,i,b->sadist);
}
void poison_target(Battle*b,int t,int amount){
    if(amount<=0||(unsigned)t>=b->eN||!targetable(b->e+t))return;
    Enemy*e=b->e+t;
    if(e->poison>=9999)return;
    amount+=PROC(SneckoSkull);
    if(amount>9999-e->poison)amount=9999-e->poison;
    afflict(b,&e->f,&e->poison,amount);
}
void describe_card(const Battle *b,int id,int target,char *out,int cap){
    const CardDef *c=card_def(id);
    const char *s=c->desc;
    if(BASE(id)==D_RECYCLE)s="Сжигает карту из руки и даёт энергию в размере её цены.";
    if(BASE(id)==D_STACK&&b)s="Даёт !B! Защиты с учётом сброса.";
    if(BASE(id)==D_BLIZZARD&&b)s="!D! урона всем с учётом заряженных сфер Льда.";
    if(BASE(id)==C_PERFECTED_STRIKE)s=b?"!D! урона с учётом всех Ударов.":"!D! урона и ещё !M! за каждый Удар в колоде.";
    if(BASE(id)==C_SEARING_BLOW)s="!D! урона. Можно улучшать многократно.";
    if(BASE(id)==C_BERSERK)s="Получить !M! уязвимости. +1 энергия каждый ход.";
    if(BASE(id)==C_DROP_KICK)s="!D! урона. Если цель уязвима, +1 энергия и 1 карта.";
    if(BASE(id)==C_BODY_SLAM&&b)s="!D! урона от блока.";
    if(BASE(id)==C_SEEING_RED)s="+2 энергии. Сжечь.";
    if(BASE(id)==C_BLOODLETTING)s="Потерять 3 ОЗ. +!M! энергии.";
    if(BASE(id)==C_OFFERING)s="Потерять 6 ОЗ. +2 энергии. Взять !M! карт. Сжечь.";
    if(BASE(id)==C_WHIRLWIND)s="Всем врагам !D! урона за каждую единицу энергии.";
    if(BASE(id)==C_SENTINEL)s=LEVEL(id)?"!B! блока. При сжигании +3 энергии.":"!B! блока. При сжигании +2 энергии.";
    if(BASE(id)==C_SPOT_WEAKNESS)s="Если цель атакует, получить !M! силы.";
    render_description(b,id,target,out,cap,s);
}
void render_description(const Battle *b,int id,int target,char *out,int cap,const char *s){
    const CardDef *c=card_def(id);
    int p=0;
    while(*s&&p<cap-1){
        if(BASE(id)==W_EXPUNGER&&*s=='X'&&b){
            char hits[8];snprintf(hits,sizeof hits,"%d",(id>>18)&255);
            for(char *d=hits;*d&&p<cap-1;d++)out[p++]=*d;
            s++;continue;
        }
        if(s[0]=='!'&&s[1]&&s[2]=='!'){
            int n=s[1]=='M'?c->magic:s[1]=='B'?card_block(b,id):card_damage(b,id,target);
            if(s[1]=='M'&&BASE(id)==W_HALT)n=adjust_block(b,c->magic);
            if(s[1]=='D'&&BASE(id)!=W_WISH&&b&&target>=0&&target<b->eN)n=limit_enemy_damage(b,b->e+target,n,true);
            char digits[20];snprintf(digits,sizeof digits,"%d",n);
            for(char *d=digits;*d&&p<cap-1;d++)out[p++]=*d;
            s+=3;
        }else out[p++]=*s++;
    }
    out[p]=0;
}
static int random_enemy(Battle *b){
    int pool[MAX_ENEMIES],n=0;
    for(int i=0;i<b->eN;i++)if(targetable(b->e+i))pool[n++]=i;
    return n?pool[rand()%n]:-1;
}
enum Trigger { AFTER_DRAW,AFTER_BLOCK,AFTER_RANDOM,AFTER_ALL,AFTER_FIRE };
static void run_trigger(Battle *b,int kind,int n);
static void trigger(Battle *b,int kind,int n){
    if(n<=0)return;
    if(b->resolving&&b->triggerN<MAX_PILE){
        b->triggers[b->triggerN].kind=kind;
        b->triggers[b->triggerN++].amount=n;
        return;
    }
    run_trigger(b,kind,n);
}
static void run_trigger(Battle *b,int kind,int n){
    switch(kind){
    case AFTER_DRAW:draw_cards(b,n);break;
    case AFTER_BLOCK:player_block(b,n);break;
    case AFTER_RANDOM:raw_enemy(b,random_enemy(b),n);break;
    case AFTER_ALL:damage_all_raw(b,n);break;
    case AFTER_FIRE:fire_all(b,C_FIRE_BREATHING,n);break;
    }
}
static void finish_triggers(Battle *b){
    for(int i=0;i<b->triggerN&&!battle_result(b);i++){
        int kind=b->triggers[i].kind,n=b->triggers[i].amount;
        // New triggers from these actions belong at the tail.
        run_trigger(b,kind,n);
    }
    b->resolving=b->triggerN=0;
}
void player_block(Battle *b,int n){
    if(n<=0)return;
    gain_block(&b->p,n);
    if(b->waveHand)for(int i=0;i<b->eN;i++)if(targetable(b->e+i))
        afflict(b,&b->e[i].f,&b->e[i].f.weak,b->waveHand);
    trigger(b,AFTER_RANDOM,b->jugger);
}
void self_loss(Battle *b,int n){
    lose_to_card(b,-1,n);
}
void lose_to_card(Battle *b,int id,int n){
    if(n<=0||b->p.hp<=0)return;
    if(PROC(TungstenRod))n--;
    if(n>0&&b->buffer){b->buffer--;n=0;}
    if(n>=b->p.hp&&!b->hGhost&&PROC(PetGhost)){b->hGhost=1;n=0;}
    if(n>b->p.hp)n=b->p.hp;
    b->p.hp-=n;
    if(id>=0&&b->cardHurt)b->cardHurt(id,n,0);
    if(n)on_hp_loss(b,true);
}
static int capacity(Battle *b){
    int n=pile_total(b)+1;
    if(n>=pile_capacity(b)&&!reserve_piles(b,n+1))return 0;
    return pile_capacity(b)-n;
}
static int pop(int *pile,int *count,int index){
    int id=pile[index];(*count)--;
    memmove(pile+index,pile+index+1,(*count-index)*sizeof(int));
    return id;
}
static void discard(Battle *b,int id){
    if(b->discN<pile_capacity(b))DISC_OF(b)[b->discN++]=id&~RESET_TURN;
}
static void create_discard(Battle *b,int id){
    if(capacity(b)<=0)return;
    discard(b,id);
    if(b->cardMoved)b->cardMoved(id,TO_DISCARD);
}
static void add_hand(Battle *b,int id){
    if(b->cardMoved)b->cardMoved(id,b->handN<MAX_HAND?TO_HAND:TO_DISCARD);
    if(b->handN<MAX_HAND)b->hand[b->handN++]=id;
    else discard(b,id);
}
static void insert_draw(Battle *b,int id){
    if(capacity(b)<=0)return;
    int index=rand()%(b->drawN+1);
    memmove(DRAW_OF(b)+index+1,DRAW_OF(b)+index,(b->drawN-index)*sizeof(int));
    DRAW_OF(b)[index]=id;b->drawN++;
    if(b->cardMoved)b->cardMoved(id,TO_DRAW);
}
#include "stances.inc"
void draw_status(Battle *b,int id){
    if(b->aimBlock&&is_curse(id))player_block(b,b->aimBlock);
    if(BASE(id)==W_DEUS_EX_MACHINA&&b->handN){
        b->handN--;exhaust_card(b,id);materialize(b,W_MIRACLE,card_def(id)->magic);return;
    }
    if(BASE(id)==G_ENDLESS_AGONY&&capacity(b)>0)add_hand(b,id);
    if(card_def(id)->type!=T_STATUS)return;
    if(BASE(id)==C_VOID&&b->energy>0)b->energy--;
    trigger(b,AFTER_FIRE,b->fire);
    if(BASE(id)<K_INJURY)trigger(b,AFTER_DRAW,b->evolve);
}
static int generate_card(const Battle*b,int type){
    if(type!=3)return random_coloured(b->run,type);
    int n=0,pool[CARD_TOTAL];
    for(int i=type==3?C_APOTHEOSIS:color_first(b->run);i<(type==3?G_A_THOUSAND_CUTS:color_end(b->run));i++)
        if(pool_card(b->run,i)&&card_def(i)->rarity<R_STARTER&&(type<0||type==3||card_def(i)->type==type))pool[n++]=i;
    return pool[rand()%n];
}
#include "orbs.inc"
static void draft(Battle*b,int type,int copies){
    b->pick=PICK_DRAFT;b->optionN=3;b->copies=copies;
    for(int i=0;i<3;i++){
        int id;
        do id=generate_card(b,type);while((i&&id==OPTIONS_OF(b)[0])||(i==2&&id==OPTIONS_OF(b)[1]));
        OPTIONS_OF(b)[i]=id;
    }
}
static void cheaper(Battle*b,bool permanent){
    int n=0,pool[MAX_HAND];
    for(int i=0;i<b->handN;i++)if(card_cost(b,b->hand[i])>0)pool[n++]=i;
    if(n){int j=pool[rand()%n];b->hand[j]=permanent?set_cost(b->hand[j],0):b->hand[j]|FREE_TURN;}
}
void exhaust_card(Battle *b,int id){
    if(b->aimBlock&&is_curse(id))player_block(b,b->aimBlock);
    if(BASE(id)==K_NECRONOMICURSE){if(capacity(b)>0)add_hand(b,id);else discard(b,id);}
    else if(b->burntN<pile_capacity(b)){
        BURNT_OF(b)[b->burntN++]=id&~RESET_TURN;
        if(b->cardMoved)b->cardMoved(id,TO_EXHAUST);
    }
    if(BASE(id)==C_SENTINEL)b->energy+=LEVEL(id)?3:2;
    if(PROC(CharonsAshes))trigger(b,AFTER_ALL,3);
    if(capacity(b)>0&&PROC(DeadBranch))add_hand(b,created(b,generate_card(b,-1)));
    trigger(b,AFTER_BLOCK,b->feel);
    if(!battle_result(b))trigger(b,AFTER_DRAW,b->dark);
}
void end_hand(Battle *b){
    if(b->hPower&&!b->energy)lose_to_card(b,H_OverwhelmingPower,b->hPower);
    if(PROC(CloakClasp))player_block(b,b->handN);
    if(b->stance==CALM)player_block(b,b->likeWater);
    if(b->omega)fire_all(b,W_OMEGA,b->omega);
    for(int j=0;j<b->study;j++)insert_draw(b,created(b,W_INSIGHT));
    b->waveHand=0;
    if(b->combust){
        lose_to_card(b,C_COMBUST,b->combustHP);
        if(b->p.hp>0)fire_all(b,C_COMBUST,b->combust);
    }
    if(battle_result(b))return;
    player_block(b,b->metal);
    // Only cards held when the turn ends fire their end-of-turn triggers.
    int original=b->handN;
    for(int i=original-1;i>=0&&b->p.hp>0;i--){
        int id=b->hand[i];
        if(BASE(id)==K_PRIDE&&capacity(b)>0){
            DRAW_OF(b)[b->drawN++]=K_PRIDE;
            if(b->cardMoved)b->cardMoved(K_PRIDE,TO_DRAW);
        }
        if(BASE(id)==H_ImpendingDoom&&slot5_center(i,original)){
            take_card_damage(b,id,13);fire_all(b,id,13);
        }
        if(BASE(id)==K_REGRET)lose_to_card(b,id,original);
        if(BASE(id)==K_DECAY)take_card_damage(b,id,2);
        if(BASE(id)==K_DOUBT)debuff(&b->p,&b->p.weak,2);
        if(BASE(id)==K_SHAME)debuff(&b->p,&b->p.frail,2);
        if(BASE(id)==C_BURN){
            int hp=b->p.hp;
            take_card_damage(b,id,card_def(id)->magic);
            if(hp>b->p.hp)b->p.str+=b->rupture;
        }
        if(card_def(id)->ethereal){
            int low=(1<<i)-1;
            b->retainMask=(b->retainMask&low)|((b->retainMask>>(i+1))<<i);
            exhaust_card(b,pop(b->hand,&b->handN,i));
        }
    }
    for(int j=0;j<b->handN;j++)if(HERMIT_RETAIN(BASE(b->hand[j]),LEVEL(b->hand[j]))||retained(b->hand[j])||(b->retainMask&(1<<j))){
        b->retainMask|=1<<j;b->hand[j]=on_retain(b,b->hand[j]);
    }
    if(PROC(RunicPyramid)||b->equilibrium){if(b->equilibrium)b->equilibrium--;for(int j=0;j<b->handN;j++)b->hand[j]&=~RESET_TURN;return;}
    for(int i=b->handN-1;i>=0;i--){
        if(b->retainMask&(1<<i))b->hand[i]&=~RESET_TURN;
        else {
            int id=pop(b->hand,&b->handN,i);
            discard(b,id);
            if(b->cardMoved)b->cardMoved(id,TO_TOSS+i);
        }
    }
}

int option_card(const Battle *b,int i){
    int j=OPTIONS_OF(b)[i];
    if(b->pick==PICK_EXHUME||b->pick==PICK_HERM_VOID)return BURNT_OF(b)[j];
    if(b->pick==PICK_HERM_CHEAT||b->pick==PICK_FETCH||b->pick==PICK_SEEK||b->pick==PICK_OMNI||b->pick==PICK_SCRY)return DRAW_OF(b)[j];
    if(b->pick==PICK_DRAFT||b->pick==PICK_WISH||b->pick==PICK_STANCE||b->pick==PICK_FOREIGN)return j;
    if(b->pick==PICK_HEAD||b->pick==PICK_MEMORY||b->pick==PICK_HOLO||b->pick==PICK_MEDITATE)return DISC_OF(b)[j];
    return b->hand[j];
}
static void select_from(Battle *b,enum Pick pick){
    int n=(pick==PICK_EXHUME||pick==PICK_HERM_VOID)?b->burntN:(pick==PICK_HEAD||pick==PICK_MEMORY||pick==PICK_HOLO||pick==PICK_MEDITATE)?b->discN:(pick==PICK_FETCH||pick==PICK_SEEK||pick==PICK_OMNI||pick==PICK_SCRY)?b->drawN:b->handN;
    b->optionN=0;
    for(int i=0;i<n;i++){
        if(pick==PICK_RETAIN&&(b->retainMask&(1<<i)))continue;
        if(pick==PICK_FETCH&&card_def(DRAW_OF(b)[i])->type!=b->chosen)continue;
        if(pick==PICK_EXHUME&&(BASE(BURNT_OF(b)[i])==C_EXHUME||b->handN>=MAX_HAND))continue;
        if(pick==PICK_ARM&&!upgradable(b->hand[i]))continue;
        if(pick==PICK_DUAL&&card_def(b->hand[i])->type!=T_ATTACK&&card_def(b->hand[i])->type!=T_POWER)continue;
        OPTIONS_OF(b)[b->optionN++]=i;
    }
    b->pick=b->optionN?pick:PICK_NONE;
}
static void toss(Battle*b,int card,int slot){
    if(b->cardMoved)b->cardMoved(card,TO_TOSS+slot);
    discard(b,card);
    b->discards++;
    if(b->discards==1&&PROC(HoveringKite))b->energy++;
    if(PROC(ToughBandages))player_block(b,3);
    if(PROC(Tingsha))trigger(b,AFTER_RANDOM,3);
    if(BASE(card)==G_TACTICIAN)b->energy+=card_def(card)->magic;
    if(BASE(card)==G_REFLEX)trigger(b,AFTER_DRAW,card_def(card)->magic);
}
static void discard_n(Battle*b,int n){
    if(n<=0)return;
    if(n>=b->handN){
        int count=b->handN;
        while(count-->0)toss(b,pop(b->hand,&b->handN,count),count);
    }else{b->remaining=n;select_from(b,PICK_DISCARD);}
}
void opening_book(Battle*b){
    if(capacity(b)>0&&PROC(Enchiridion))add_hand(b,generate_card(b,T_POWER)|FREE_TURN);
}
bool request_retain(Battle*b){
    if(b->codexTurn!=b->turn&&!battle_result(b)&&PROC(Nilry)){
        b->codexTurn=b->turn;b->ending=b->replay=1;b->active=C_DEFEND;
        draft(b,-1,1);b->toolbox=3;return true;
    }
    if(b->ending==2)b->ending=0;
    if(!(b->retain+b->hCoalesce)||!b->handN||b->ending||HAS(RunicPyramid)||battle_result(b))return false;
    b->ending=b->replay=1;b->remaining=b->retain+b->hCoalesce;b->active=C_DEFEND;
    select_from(b,PICK_RETAIN);
    return true;
}
static void make_shivs(Battle*b,int n,bool plus){
    while(n-->0&&capacity(b)>0)add_hand(b,G_SHIV+UPGRADE*plus);
}
static void series(Battle*b,int id,int t,int dmg,int count);
static void resolve_choice(Battle *b,int option){
    int i=OPTIONS_OF(b)[option],m=card_def(b->active)->magic;
    enum Pick pick=b->pick;b->pick=PICK_NONE;b->optionN=0;
    switch(pick){
    case PICK_HERM_VOID:
        add_hand(b,pop(BURNT_OF(b),&b->burntN,i)|FREE_TURN);
        if(--b->copies>0&&b->handN<MAX_HAND)select_from(b,PICK_HERM_VOID);
        break;
    case PICK_HERM_CHEAT:
        if(b->queueN<16)b->queue[b->queueN++]=(AutoPlay){pop(DRAW_OF(b),&b->drawN,i),-1,b->energy,false,true};
        else b->hForced=0;
        break;
    case PICK_HERM_ADAPT:
        exhaust_card(b,pop(b->hand,&b->handN,i));player_block(b,8);
        if(--b->hAdaptPending>0)select_from(b,PICK_HERM_ADAPT);
        break;
    case PICK_HERM_DISCARD:{
        int selected=pop(b->hand,&b->handN,i),k=BASE(b->active);
        if(k==H_LoneWolf){
            discard_n(b,b->handN);add_hand(b,selected|FREE_TURN);
        }else if(k==H_Malice){
            exhaust_card(b,selected);
            if(!is_curse(selected))card_hit_enemy(b,b->activeTarget,b->hAmount);
            else for(int j=0;j<b->eN;j++)if(targetable(b->e+j))card_hit_enemy(b,j,card_damage(b,b->active,j));
        }else if(k==H_BodyArmor){
            toss(b,selected,i);player_block(b,card_block(b,b->active));
            if(card_def(selected)->type!=T_ATTACK)player_block(b,card_block(b,b->active));
        }else{
            if(is_curse(selected))exhaust_card(b,selected);else toss(b,selected,i);
            draw_cards(b,m);
        }
        break;
    }
    case PICK_SCRY:{
        int card=pop(DRAW_OF(b),&b->drawN,i);
        discard(b,card);if(b->cardMoved)b->cardMoved(card,TO_DISCARD);
        b->scryN--;scry_options(b);if(!b->pick)after_scry(b);break;
    }
    case PICK_WISH:
        if(BASE(i)==W_BECOME_ALMIGHTY)b->p.str+=card_def(b->active)->damage;
        else if(BASE(i)==W_FAME_AND_FORTUNE)gain_gold(b->run,m);
        else b->plate+=card_def(b->active)->block;
        break;
    case PICK_STANCE:stance(b,i==W_CRESCENDO?WRATH:CALM);break;
    case PICK_FOREIGN:materialize(b,i,1);break;
    case PICK_OMNI:{
        int card=pop(DRAW_OF(b),&b->drawN,i);
        queue_auto(b,card,-1,b->energy,false);
        queue_auto(b,card,random_enemy(b),b->energy,true);break;
    }
    case PICK_MEDITATE:
        if(b->handN<MAX_HAND){b->retainMask|=1<<b->handN;add_hand(b,pop(DISC_OF(b),&b->discN,i));}
        if(--b->remaining>0&&b->handN<MAX_HAND)select_from(b,PICK_MEDITATE);
        if(!b->pick)meditate_done(b);
        break;
    case PICK_DISCARD:case PICK_RETAIN:
        if(pick==PICK_RETAIN)b->retainMask|=1<<i;
        else toss(b,pop(b->hand,&b->handN,i),i);
        if(--b->remaining>0)select_from(b,pick);
        else if(pick==PICK_DISCARD&&BASE(b->active)==H_Magnum&&b->hCounter){
            int count=b->hCounter;b->hCounter=0;
            series(b,b->active,b->activeTarget,b->hAmount,count);
        }
        else if(pick==PICK_DISCARD&&b->s5Draw){
            int n=b->s5Draw;b->s5Draw=0;
            draw_cards(b,n);
        }
        break;
    case PICK_SETUP:DRAW_OF(b)[b->drawN++]=(pop(b->hand,&b->handN,i)&~RESET_TURN)|ZERO_PLAY;break;
    case PICK_NIGHT:
        if(b->nightN<MAX_HAND)b->night[b->nightN++]=b->hand[i]&~RESET_TURN;
        break;
    case PICK_DRAFT:
        if(b->toolbox==3){insert_draw(b,created(b,i));b->ending=2;}
        else for(int j=0;j<b->copies&&capacity(b)>0;j++)add_hand(b,created(b,b->toolbox?i:i|FREE_TURN));
        b->toolbox=0;break;
    case PICK_RECYCLE:{
        int card=pop(b->hand,&b->handN,i),cost=card_cost(b,card);
        if(cost>0)b->energy+=cost;else if(cost==-1)b->energy*=2;
        exhaust_card(b,card);break;}
    case PICK_HOLO:add_hand(b,pop(DISC_OF(b),&b->discN,i));break;
    case PICK_SEEK:add_hand(b,pop(DRAW_OF(b),&b->drawN,i));
        if(--b->remaining>0&&b->handN<MAX_HAND)select_from(b,PICK_SEEK);
        break;
    case PICK_FETCH:add_hand(b,pop(DRAW_OF(b),&b->drawN,i));break;
    case PICK_MEMORY:add_hand(b,pop(DISC_OF(b),&b->discN,i)|FREE_TURN);
        if(--b->copies&&b->handN<MAX_HAND)select_from(b,pick);
        break;
    case PICK_PURGE:case PICK_GAMBLE:case PICK_BOTTOM:{
        int card=pop(b->hand,&b->handN,i);
        if(pick==PICK_PURGE)exhaust_card(b,card);
        if(pick==PICK_GAMBLE){toss(b,card,i);b->chosen++;}
        if(pick==PICK_BOTTOM){
            memmove(DRAW_OF(b)+1,DRAW_OF(b),b->drawN*sizeof(int));DRAW_OF(b)[0]=card|ZERO_PLAY;b->drawN++;
        }
        if(--b->handLimit>0&&b->handN)select_from(b,pick);
        else if(pick==PICK_GAMBLE)draw_cards(b,b->chosen);
        break;}
    case PICK_ARM:b->hand[i]=upgraded(b->hand[i]);break;
    case PICK_PACT:case PICK_GRIT:
        exhaust_card(b,pop(b->hand,&b->handN,i));
        if(pick==PICK_PACT)draw_cards(b,m);
        break;
    case PICK_DUAL:
        for(int j=0;j<m&&capacity(b)>0;j++)add_hand(b,b->hand[i]);
        break;
    case PICK_EXHUME:add_hand(b,pop(BURNT_OF(b),&b->burntN,i));break;
    case PICK_HEAD:DRAW_OF(b)[b->drawN++]=pop(DISC_OF(b),&b->discN,i);break;
    case PICK_WAR:DRAW_OF(b)[b->drawN++]=pop(b->hand,&b->handN,i)&~RESET_TURN;break;
    default:break;
    }
}
static void queue_auto(Battle *b,int id,int t,int x,bool replay){
    if(b->queueN<16)b->queue[b->queueN++]=(AutoPlay){id,t,x,replay,false};
}
static void finish_card_play(Battle*b){
    const CardDef*c=card_def(b->active);
    b->lastType=1+c->type;
    if(BASE(b->active)==W_TANTRUM)stance(b,WRATH);
    if(c->type==T_ATTACK){
        if(PROC(Duality)){b->p.dex++;debuff(&b->p,&b->tempDex,1);}
        if(b->swivel)b->swivel--;
        if(c->strike)PROC(StrikeDummy);
        if(!card_cost(b,b->active))PROC(WristBlade);
        b->firstAttack=0;b->attacks++;
        if(HAS(PenNib)){
            if(b->run->count[I_PenNib]==9)PROC(PenNib);
            b->run->count[I_PenNib]=(b->run->count[I_PenNib]+1)%10;
        }
        if(HAS(Nunchaku)&&++b->run->count[I_Nunchaku]==10){PROC(Nunchaku);b->run->count[I_Nunchaku]=0;b->energy++;}
        if(b->attacks%3==0){
            b->p.dex+=PROC(Kunai);b->p.str+=PROC(Shuriken);
            if(PROC(OrnamentalFan))trigger(b,AFTER_BLOCK,4);
        }
    }
    if(c->type==T_POWER){
        if(PROC(BirdFacedUrn))heal_battle(b,2);
        if(PROC(MummifiedHand))cheaper(b,false);
    }
    if(c->type==T_SKILL&&++b->skills%3==0&&PROC(LetterOpener))trigger(b,AFTER_ALL,5);
    if(HAS(InkBottle)&&++b->run->count[I_InkBottle]==10){PROC(InkBottle);b->run->count[I_InkBottle]=0;trigger(b,AFTER_DRAW,1);}
    for(int i=0;i<b->eN;i++)if(targetable(b->e+i)){
        Enemy*e=b->e+i;
        if(e->kind==GIANT||daily_has(b->run,MOD_DILATION))e->slow++;
        if(e->kind==AWAKENED&&!e->phase&&c->type==T_POWER)e->f.str+=e->difficulty>=19?2:1;
        if(e->kind==TIME_EATER&&++e->guard==12){e->guard=0;e->f.str+=2;b->timeStop=1;}
    }
    if(b->cardsThisTurn%5==0)trigger(b,AFTER_ALL,b->panache);
}

static void strike_wave(Battle*b){
    int t=b->waveTarget,id=b->waveCard;
    if(t==WAVE_CHANNEL){
        int kind=b->waveDamage;
        if(BASE(id)==D_CHAOS)kind=O_LIGHTNING+rand()%4;
        if(BASE(id)==D_RAINBOW)kind=O_LIGHTNING+3-b->waves;
        channel(b,kind);
    }else if(t==WAVE_FISSION){
        evoke_first(b,1);
        if(b->waves==1){b->energy+=b->waveDamage;draw_cards(b,b->waveDamage);}
    }else if(t==WAVE_EVOKE){
        if(!b->orbN){b->waves=0;return;}
        if(b->waves==1)evoke_first(b,1);
        else activate(b,b->orbs,true);
    }else if(t==WAVE_ALL){
        for(int j=0;j<b->eN&&b->p.hp>0;j++)
            if(targetable(b->e+j))card_hit_enemy(b,j,card_damage(b,id,j));
    }else if(t==WAVE_RANDOM&&BASE(id)==G_BOUNCING_FLASK){
        int j=b->flaskTo;
        if(j<0||!targetable(b->e+j))j=random_enemy(b);
        if(j>=0)poison_target(b,j,b->waveDamage);
        b->flaskFrom=j;
        b->flaskTo=b->waves>1?random_enemy(b):-1;
    }else if(t==WAVE_RANDOM){
        int j=random_enemy(b);
        if(j>=0)card_hit_enemy(b,j,card_damage(b,id,j));
    }else {
        card_hit_enemy(b,t,b->waveDamage);
        if(BASE(id)==H_DeadOrAlive&&b->hFatal&&t>=0&&!b->e[t].alive){
            gain_gold(b->run,b->room==ROOM_BOSS?100:b->room==ROOM_ELITE?40:15);
            b->hFatal=0;
        }
    }
    b->waves--;
    if(t==WAVE_EVOKE&&battle_result(b)&&b->waves&&b->orbN)memmove(b->orbs,b->orbs+1,(--b->orbN)*sizeof(Orb));
    if(battle_result(b)||(t>=0&&!targetable(b->e+t)))b->waves=0;
}
static void series(Battle*b,int id,int t,int dmg,int count){
    if(count<=0||battle_result(b))return;
    b->waveTarget=t;b->waveDamage=dmg;b->waveCard=id;b->waves=count;
    if(!b->paced||count==1)do strike_wave(b);while(b->waves);
}
static void execute(Battle *b,int id,int t,int energy,int dmg,bool replay,bool forced,bool middle){
    const CardDef *c=card_def(id);
    int magic=c->magic,block=card_block(b,id),key=BASE(id);
    b->resolving=1;
    if(key==W_SPIRIT_SHIELD)block=card_block(b,id);
    b->active=id;b->activeTarget=t;b->forceBurn=forced;b->replay=replay;
    bool lastDeadOn=b->hPrevious;
    int hHits=slot5_bonus(id)&&(middle||b->aim||b->hForced);
    if(hHits){
        if(b->aim)b->aim=0;
        if(b->hDouble||b->hForced>1){hHits=2;if(b->hDouble)b->hDouble--;}
        b->hTriggered+=hHits;
    }
    b->hForced=0;b->hPrevious=hHits;
    b->hReturn=hHits&&!replay&&b->hComboSpent<b->hCombo;
    if(b->hReturn)b->hComboSpent++;
    if(h_basic(id)){b->hBasic++;if(b->hNoon)trigger(b,AFTER_DRAW,b->hNoon);}
    b->hBonusHit=0;
    if(c->type==T_ATTACK){b->hBonusHit=b->hBonus;b->hBonus=0;}
    if(c->targeted)b->facing=t;
    trigger(b,AFTER_ALL,b->cuts);
    trigger(b,AFTER_BLOCK,b->afterImage);
    for(int j=0;j<b->eN;j++)if(targetable(b->e+j)&&b->e[j].choke)raw_enemy(b,j,b->e[j].choke);
    if(b->beat)take_player_damage(b,b->beat);
    if(c->type==T_STATUS&&key!=H_MementoCard){
        if(is_curse(id)){if(PROC(BlueCandle))lose_to_card(b,id,1);}
        else if(c->cost==-2)PROC(MedicalKit);
        b->forceBurn=1;
    }
    b->playedTypes|=1<<c->type;
    if((b->playedTypes&7)==7&&PROC(OrangePellets)){
        b->p.frail=b->p.vuln=b->p.weak=b->p.net=b->tempDex=b->flex=0;
        b->dexLoss=b->noBlock=b->noDraw=b->hex=b->confused=b->playedTypes=0;
        b->fasting=b->bias=0;if(b->focus<0)b->focus=0;
        if(b->p.str<0)b->p.str=0;
        if(b->p.dex<0)b->p.dex=0;
    }
    b->playChannel=b->channelSerial;
    b->topDeck=!replay&&b->rebound>0;
    if(b->topDeck)b->rebound--;
    if(!replay&&b->echoUsed++<b->echo)queue_auto(b,id,t,energy,true);
    for(int i=0;i<b->handN;i++)if(BASE(b->hand[i])==K_PAIN)lose_to_card(b,b->hand[i],1);
    if(c->type==T_POWER){
        b->powers++;
        if(b->amplify&&!replay){b->amplify--;queue_auto(b,id,t,energy,true);}
        channel_many(b,O_LIGHTNING,b->storm);
        trigger(b,AFTER_DRAW,b->heatsinks);
    }
    if(b->burst&&c->type==T_SKILL&&!replay){b->burst--;queue_auto(b,id,t,energy,true);}
    if(b->dup&&!replay){b->dup--;queue_auto(b,id,t,energy,true);}
    if(c->cost==-1&&PROC(ChemicalX))energy+=2;
    if(c->type==T_SKILL){
        for(int i=0;i<b->eN;i++)if(targetable(b->e+i)&&b->e[i].kind==3&&b->enrage)b->e[i].f.str+=b->enrage;
        if(b->corruption)b->forceBurn=1;
    }
    if(c->type==T_ATTACK){
        if(!replay&&b->bookTurn!=b->turn&&
           (c->cost==-1?energy:card_cost(b,id))>=2&&PROC(Necronomicon)){
            b->bookTurn=b->turn;queue_auto(b,id,t,energy,true);
        }
        if(b->twice&&!replay){
            b->twice--;
            queue_auto(b,id,t,energy,true);
        }
        player_block(b,b->rage);
        if(b->e[0].kind==4&&b->e[0].move>=5)take_player_damage(b,b->e[0].difficulty>=19?4:3);
    }
    if(battle_result(b))return;
    if(++b->cardsThisTurn>=20)b->run->combo=1;
    if(b->hex&&c->type!=T_ATTACK)insert_draw(b,C_DAZED);
    Fighter *enemy=t>=0&&t<b->eN?&b->e[t].f:NULL;
    // Damage is locked at play time, before Hemokinesis or exhaust triggers.
    #define HIT() card_hit_enemy(b,t,dmg)
    switch(key){
    #include "slot5_effects.inc"
    #include "watcher.inc"
    #include "defect.inc"
    #include "silent.inc"
    #include "neutral.inc"
    case S_BITE:HIT();if(b->p.hp>0)heal_battle(b,magic);break;
    case S_APPARITION:b->intangible++;break;
    case S_JAX:lose_to_card(b,id,3);b->p.str+=magic;break;
    case C_STRIKE:case C_BLUDGEON:case C_PERFECTED_STRIKE:case C_HEAVY_BLADE:
    case C_BODY_SLAM:case C_BLOOD_FOR_BLOOD:case C_CARNAGE:case C_CLASH:case C_SEARING_BLOW:
        HIT();break;
    case C_DEFEND:case C_GHOSTLY_ARMOR:case C_IMPERVIOUS:case C_SENTINEL:
        player_block(b,block);break;
    case C_ARMAMENTS:
        player_block(b,block);
        if(LEVEL(id)){for(int i=0;i<b->handN;i++)b->hand[i]=upgraded(b->hand[i]);}
        else select_from(b,PICK_ARM);
        break;
    case C_IRON_WAVE:player_block(b,block);HIT();break;
    case C_TWIN_STRIKE:case C_PUMMEL:
        series(b,id,t,dmg,key==C_TWIN_STRIKE?2:magic);
        break;
    case C_BASH:case C_UPPERCUT:case C_CLOTHESLINE:
        HIT();
        if(key!=C_BASH)afflict(b,enemy,&enemy->weak,magic);
        if(key!=C_CLOTHESLINE)afflict(b,enemy,&enemy->vuln,magic);
        break;
    case C_POMMEL_STRIKE:HIT();draw_cards(b,magic);break;
    case C_SHRUG_IT_OFF:player_block(b,block);draw_cards(b,1);break;
    case C_WHIRLWIND:series(b,id,WAVE_ALL,0,energy);break;
    case C_CLEAVE:case C_THUNDER_CLAP:case C_REAPER:case C_IMMOLATE:{
        int dealt=0;
            for(int i=0;i<b->eN;i++)if(targetable(b->e+i)){
                int hp=b->e[i].f.hp;
                card_hit_enemy(b,i,card_damage(b,id,i));
                dealt+=hp-b->e[i].f.hp;
                if(key==C_THUNDER_CLAP)afflict(b,&b->e[i].f,&b->e[i].f.vuln,1);
            }
        if(key==C_REAPER)heal_battle(b,dealt);
        if(key==C_IMMOLATE&&capacity(b)>0)discard(b,C_BURN);
        break;}
    case C_INFLAME:b->p.str+=magic;break;
    case C_METALLICIZE:b->metal+=magic;break;
    case C_SEEING_RED:b->energy+=2;break;
    case C_INTIMIDATE:case C_SHOCKWAVE:
        for(int i=0;i<b->eN;i++)if(targetable(b->e+i)){
            afflict(b,&b->e[i].f,&b->e[i].f.weak,magic);
            if(key==C_SHOCKWAVE)afflict(b,&b->e[i].f,&b->e[i].f.vuln,magic);
        }break;
    case C_DEMON_FORM:b->demon+=magic;break;
    case C_LIMIT_BREAK:b->p.str=b->p.str>499?999:b->p.str< -499?-999:2*b->p.str;break;
    case C_OFFERING:lose_to_card(b,id,6);if(b->p.hp>0){b->energy+=2;draw_cards(b,magic);}break;
    case C_ANGER:HIT();if(capacity(b)>0)discard(b,id);break;
    case C_FLEX:b->p.str+=magic;debuff(&b->p,&b->flex,magic);break;
    case C_SWORD_BOOMERANG:
        series(b,id,WAVE_RANDOM,0,magic);
        break;
    case C_BATTLE_TRANCE:draw_cards(b,magic);b->noDraw=1;break;
    case C_BLOODLETTING:lose_to_card(b,id,3);b->energy+=magic;break;
    case C_DISARM:afflict(b,enemy,&enemy->str,-magic);break;
    case C_ENTRENCH:player_block(b,b->p.block);break;
    case C_FEED:HIT();if(!b->e[t].alive&&b->e[t].kind!=DAGGER&&b->e[t].kind!=TORCH&&b->e[t].kind!=BRONZE_ORB&&(b->e[t].kind!=DARKLING||battle_result(b)==1)){b->run->maxhp+=magic;b->p.maxhp+=magic;if(!HAS(MarkOfBloom))b->p.hp+=magic;}break;
    case C_BARRICADE:b->barricade=1;break;
    case C_BERSERK:b->berserk++;debuff(&b->p,&b->p.vuln,magic);break;
    case C_BRUTALITY:b->brutality++;break;
    case C_BURNING_PACT:select_from(b,PICK_PACT);if(!b->pick)draw_cards(b,magic);break;
    case C_COMBUST:b->combust+=magic;b->combustHP++;break;
    case C_CORRUPTION:b->corruption=1;break;
    case C_DARK_EMBRACE:b->dark++;break;
    case C_DOUBLE_TAP:b->twice+=magic;break;
    case C_DROP_KICK:HIT();if(enemy->vuln){b->energy++;draw_cards(b,1);}break;
    case C_DUAL_WIELD:select_from(b,PICK_DUAL);break;
    case C_EVOLVE:b->evolve+=magic;break;
    case C_EXHUME:select_from(b,PICK_EXHUME);break;
    case C_FEEL_NO_PAIN:b->feel+=magic;break;
    case C_FIEND_FIRE:case C_SEVER_SOUL:case C_SECOND_WIND:{
        int count=0;
        for(int i=b->handN-1;i>=0;i--){
            if(key!=C_FIEND_FIRE&&card_def(b->hand[i])->type==T_ATTACK)continue;
            exhaust_card(b,pop(b->hand,&b->handN,i));count++;
            if(key==C_SECOND_WIND)player_block(b,block);
        }
        if(key==C_FIEND_FIRE)series(b,id,t,dmg,count);
        if(key==C_SEVER_SOUL)HIT();
        break;}
    case C_FIRE_BREATHING:b->fire+=magic;break;
    case C_FLAME_BARRIER:player_block(b,block);b->flame+=magic;break;
    case C_HAVOC:
        if(b->drawN||b->discN){
            if(!b->drawN){
                while(b->discN)DRAW_OF(b)[b->drawN++]=pop(DISC_OF(b),&b->discN,rand()%b->discN);
                on_shuffle(b);
            }
            int top=DRAW_OF(b)[--b->drawN];
            queue_auto(b,top,random_enemy(b),b->energy,false);
        }break;
    case C_HEADBUTT:HIT();if(!battle_result(b))select_from(b,PICK_HEAD);break;
    case C_HEMOKINESIS:lose_to_card(b,id,magic);if(b->p.hp>0)HIT();break;
    case C_INFERNAL_BLADE:{
        int pool[CARD_TOTAL],n=0;
        for(int i=0;i<CARD_COUNT;i++)if(pool_card(b->run,i)&&card_def(i)->type==T_ATTACK&&card_def(i)->rarity!=R_STARTER&&i!=C_REAPER&&i!=C_FEED)pool[n++]=i;
        if(capacity(b)>0)add_hand(b,pool[rand()%n]|FREE_TURN);
        break;}
    case C_JUGGERNAUT:b->jugger+=magic;break;
    case C_POWER_THROUGH:
        for(int i=0;i<2&&capacity(b)>0;i++)add_hand(b,C_WOUND);
        player_block(b,block);break;
    case C_RAGE:b->rage+=magic;break;
    case C_RAMPAGE:
        HIT();
        if(((id>>18)&255)+magic<256){
            if(!replay){
                b->active+=magic*RAMP_STEP;
                if(b->queueN&&b->queue[b->queueN-1].replay)b->queue[b->queueN-1].card=b->active;
            }else{
                // The original has just entered discard (or exhaust for Havoc).
                int *original=b->discN?&DISC_OF(b)[b->discN-1]:NULL;
                if(b->forceBurn&&b->burntN)original=&BURNT_OF(b)[b->burntN-1];
                if(original&&*original==(id&~RESET_TURN))*original+=magic*RAMP_STEP;
            }
        }break;
    case C_RECKLESS_CHARGE:HIT();insert_draw(b,C_DAZED);break;
    case C_RUPTURE:b->rupture+=magic;break;
    case C_SPOT_WEAKNESS:
        if(ENEMIES[b->e[t].kind].moves[b->e[t].move].type==M_ATTACK)b->p.str+=magic;
        break;
    case C_TRUE_GRIT:
        player_block(b,block);
        if(LEVEL(id))select_from(b,PICK_GRIT);
        else if(b->handN)exhaust_card(b,pop(b->hand,&b->handN,rand()%b->handN));
        break;
    case C_WARCRY:draw_cards(b,magic);select_from(b,PICK_WAR);break;
    case C_WILD_STRIKE:HIT();insert_draw(b,C_WOUND);break;
    case C_SLIMED:break;
    }
    #undef HIT
    if(!b->waves&&key!=W_JUST_LUCKY)finish_card_play(b);
}

static bool clash_ok(const Battle *b){
    for(int i=0;i<b->handN;i++)if(card_def(b->hand[i])->type!=T_ATTACK)return false;
    return true;
}
static void continue_opening(Battle*b){
    if(b->toolbox==1&&!b->pick){b->toolbox=2;draft(b,3,1);}
}
static void resume_actions(Battle *b){
    for(;;){
        if(b->waves)return;
        if(battle_result(b))b->pick=PICK_NONE;
        while(b->pick&&b->pick<PICK_PURGE&&b->optionN==1)resolve_choice(b,0);
        if(b->pick||b->waves)return;
        if(!b->waitingReplay){
            int id=b->active;
            const CardDef *c=card_def(id);
            if(!b->replay&&c->type!=T_POWER){
                bool burn=b->forceBurn||c->exhaust;
                if(burn&&HAS(StrangeSpoon)&&!(rand()%2)){PROC(StrangeSpoon);burn=false;}
                if(b->hReturn)add_hand(b,id);
                else if(burn)exhaust_card(b,id);
                else if(BASE(id)==W_TANTRUM)insert_draw(b,id&~RESET_TURN);
                else if(b->topDeck&&b->drawN<pile_capacity(b))DRAW_OF(b)[b->drawN++]=id&~RESET_TURN;
                else discard(b,id);
            }
            if(b->hPrevious){
                b->hBonus+=b->hPrevious*b->hBig;
                if(PROC(BlackPowder))for(int j=0;j<b->hPrevious;j++)damage_all_raw(b,2);
                b->hPrevious=1;
            }
            b->hBonusHit=b->hReturn=0;
            finish_triggers(b);
            if(!battle_result(b))continue_opening(b);
            if(!b->handN&&!battle_result(b)&&PROC(UnceasingTop))draw_cards(b,1);
        }
        if(b->scryPending&&!battle_result(b)&&!b->pick){
            b->scryPending--;b->replay=true;scry(b,3,0);if(b->pick)return;
        }
        if(!b->queueN||battle_result(b)||b->autoBudget<=0)return;
        if(b->paced&&!b->waitingReplay&&((b->hitCount&&card_def(b->queue[b->queueN-1].card)->type==T_ATTACK)||b->orbPhase||b->channelLeft||b->channelSerial!=b->playChannel)){
            b->waitingReplay=true;
            return;
        }
        b->waitingReplay=false;
        b->autoBudget--;
        AutoPlay play=b->queue[--b->queueN];
        int t=play.target;
        if(play.replay&&card_def(play.card)->targeted&&(t<0||!targetable(b->e+t))){
            b->replay=true;continue;
        }
        if(t<0||!targetable(b->e+t))t=random_enemy(b);
        if(t<0&&!card_def(play.card)->targeted)t=0;
        if(t<0||b->timeStop||(b->cardsThisTurn>=6&&HAS(VelvetChoker))||(b->p.net&&card_def(play.card)->type==T_ATTACK)||card_cost(b,play.card)==-2||(BASE(play.card)==G_GRAND_FINALE&&b->drawN)||(BASE(play.card)==C_CLASH&&!clash_ok(b))){
            b->hForced=b->hPrevious=b->hReturn=0;
            b->active=play.card;b->forceBurn=!play.keep;b->replay=play.replay;
            continue;
        }
        int damage=card_damage(b,play.card,t);
        execute(b,play.card,t,play.energy,damage,play.replay,!play.keep&&(!play.replay||b->forceBurn),false);
    }
}
void advance_strike(Battle*b){
    if(!pending_strikes(b))return;
    b->hitCount=0;
    if(b->waves){
        strike_wave(b);
        if(b->waves)return;
        finish_card_play(b);
    }
    resume_actions(b);
}
bool choose_card(Battle *b,int choice){
    if(choice<0&&pick_optional(b->pick)){
        if(b->pick==PICK_SCRY){b->pick=PICK_NONE;b->optionN=0;after_scry(b);resume_actions(b);return true;}
        if(b->pick==PICK_GAMBLE)draw_cards(b,b->chosen);
        if(b->pick==PICK_DRAFT){if(b->toolbox==3)b->ending=2;b->toolbox=0;}
        b->pick=PICK_NONE;b->optionN=0;resume_actions(b);return true;
    }
    if(!b->pick||choice<0||choice>=b->optionN)return false;
    resolve_choice(b,choice);
    resume_actions(b);
    return true;
}
static bool hand_available(const Battle *b){
    return !b->orbPhase&&!b->channelLeft&&!pending_strikes(b)&&!b->timeStop&&!b->ending&&!b->pick&&!battle_result(b);
}
static const char *play_error(const Battle *b,int id,int cost){
    if(b->cardsThisTurn>=6&&HAS(VelvetChoker))return "Предел в 6 карт";
    if(b->p.net&&card_def(id)->type==T_ATTACK)return "Сеть блокирует атаки";
    if(b->cardsThisTurn>=3)for(int i=0;i<b->handN;i++)if(BASE(b->hand[i])==K_NORMALITY)return "Обыденность";
    if(cost==-2)return "Нельзя сыграть";
    if(card_def(id)->targeted){
        int i=0;while(i<b->eN&&!targetable(b->e+i))i++;
        if(i==b->eN)return "Нельзя сыграть";
    }
    if(BASE(id)==W_SIGNATURE_MOVE){
        int n=0;for(int j=0;j<b->handN;j++)n+=card_def(b->hand[j])->type==T_ATTACK;
        if(n>1)return "Есть другие атаки";
    }
    if(cost>b->energy)return "Мало энергии";
    if(BASE(id)==G_GRAND_FINALE&&b->drawN)return "В доборе остались карты";
    if(BASE(id)==C_CLASH&&!clash_ok(b))return "Нужны только атаки";
    return NULL;
}
// End-turn prompt and button only. An X card can still be played manually at zero.
int first_playable(const Battle *b){
    if(hand_available(b))for(int i=0;i<b->handN;i++){
        int id=b->hand[i];
        if(b->energy==0&&card_def(id)->cost==-1)continue;
        if(!play_error(b,id,card_cost(b,id)))return i;
    }
    return -1;
}
bool play_card(Battle *b,int hi,int target){
    if(hi<0||hi>=b->handN||!hand_available(b))return false;
    int id=b->hand[hi],cost=card_cost(b,id);
    const char *reason=play_error(b,id,cost);
    if(reason){strcpy(b->error,reason);return false;}
    b->error[0]=0;
    if(target<0||target>=b->eN||!targetable(b->e+target))target=random_enemy(b);
    if(target<0&&!card_def(id)->targeted)target=0;
    if(target<0)return false;
    int damage=card_damage(b,id,target),x=b->energy;
    b->energy-=cost<0?x:cost;
    bool middle=slot5_center(hi,b->handN);
    pop(b->hand,&b->handN,hi);
    b->autoBudget=MAX_PILE;b->hitCount=0;
    execute(b,id&~ZERO_PLAY,target,x,damage,false,false,middle);
    resume_actions(b);
    return true;
}
#include "potions.inc"
