#include "game.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void on_skull(Battle*b){
    if(!HAS(RedSkull))return;
    int str=b->p.hp*2<=b->p.maxhp?3:0;
    if(str!=b->skull)PROC(RedSkull);
    b->p.str+=str-b->skull;b->skull=str;
}
void heal_battle(Battle*b,int n){
    if(HAS(MarkOfBloom))return;
    b->p.hp+=PROC(MagicFlower)?(3*n+1)/2:n;
    if(b->p.hp>b->p.maxhp)b->p.hp=b->p.maxhp;
    on_skull(b);
}
void on_shuffle(Battle*b){
    watcher_shuffle(b);
    if(PROC(Abacus))player_block(b,6);
    if(HAS(Sundial)&&++b->run->count[I_Sundial]>=3){PROC(Sundial);b->run->count[I_Sundial]=0;b->energy+=2;}
}
static void relics_fire(Battle *b, RelicHook ev, int arg) {
    for (int i = 0; i < b->run->relicN; i++) RELICS[b->run->relics[i]].hook(b, ev, arg);
}

int calc_damage(const Fighter *s, const Fighter *d, int base) {
    int x = base + (s ? s->str : 0);
    if (x < 0) x = 0;
    return x*(s&&s->weak?3:4)*(d->vuln?3:2)/8;
}

static int base_intent_damage(const Battle*b,const Enemy*e,int base){
    if(b->p.vuln&&HAS(OddMushroom)){
        int v=base+e->f.str;
        return v>0?v*5*(e->f.weak?(HAS(PaperCrane)?12:15):20)/80:0;
    }
    if(!e->f.weak||!HAS(PaperCrane))return calc_damage(&e->f,&b->p,base);
    int v=base+e->f.str;
    return v>0?v*3*(b->p.vuln?3:2)/10:0;
}

int intent_damage(const Battle*b,const Enemy*e,int base){
    return (b->stance==WRATH?2:1)*base_intent_damage(b,e,base);
}
static void hit(Fighter *d, int dmg) {
    int ab = dmg < d->block ? dmg : d->block;
    d->block -= ab; d->hp -= dmg - ab;
    if (d->hp < 0) d->hp = 0;
}

void gain_block(Fighter *f, int n) { f->block += n; if(f->block>999)f->block=999; }

static void check_deaths(Battle *b) {
    for (int i = 0; i < b->eN; i++)
        if (targetable(b->e+i) && b->e[i].f.hp <= 0) { b->e[i].alive = false;
            if(b->e[i].kind==10)debuff(&b->p,&b->p.vuln,2);
            int k=b->e[i].kind;
            Enemy*dead=b->e+i;
            int poison=dead->poison,blast=dead->corpse*dead->f.maxhp;
            dead->poison=dead->corpse=dead->choke=0;
            if(poison&&PROC(TheSpecimen)){
                int pool[MAX_ENEMIES],n=0;
                for(int j=0;j<b->eN;j++)if(b->e[j].alive&&b->e[j].f.hp>0)pool[n++]=j;
                if(n)poison_target(b,pool[rand()%n],poison);
            }
            if(k==AWAKENED&&!dead->phase){
                dead->alive=true;dead->phase=1;dead->move=2;dead->f.hp=0;
                dead->lockOn=dead->f.weak=dead->f.vuln=dead->f.block=0;
                if(dead->f.str<0)dead->f.str=0;
                b->restore[i]=0;
                relics_fire(b,RH_ENEMY_KILLED,i);
                if(blast)fire_all(b,G_CORPSE_EXPLOSION,blast);
                continue;
            }
            if(blast)fire_all(b,G_CORPSE_EXPLOSION,blast);
            if(k==DARKLING){
                // Half-death counts for on-kill effects. Losing the link clears
                // powers, but not base HP, the rolled bite, or the party slot.
                dead->move=3;
                dead->f=(Fighter){.maxhp=dead->f.maxhp};
                dead->lockOn=b->restore[i]=0;
                relics_fire(b,RH_ENEMY_KILLED,i);
                continue;
            }
            if(k==BRONZE_ORB&&b->e[i].prison){
                int id=b->e[i].prison-1;
                if(b->handN<MAX_HAND)b->hand[b->handN++]=id;
                else if(b->discN<pile_capacity(b))DISC_OF(b)[b->discN++]=id;
                b->e[i].prison=0;
            }
            if(k==AWAKENED||k==REPTOMANCER||k==AUTOMATON||k==COLLECTOR||k==GREMLIN_LEADER)
                for(int j=0;j<b->eN;j++)b->e[j].alive=false;
            if(k==11||k==MUGGER){b->recovered+=b->e[i].stolen;b->run->gold+=b->e[i].stolen;}
            for(int j=0;j<b->eN;j++)if(b->e[j].alive&&b->e[j].kind==16){
                int live=0;for(int n=0;n<b->eN;n++)live+=b->e[n].alive;
                if(live==1)b->e[j].move=1;
            }
            relics_fire(b, RH_ENEMY_KILLED, i); }
}

static int limited_damage(const Battle *b,const Enemy *e,int damage,bool attack,bool *boot){
    int block=e->f.block;
    if(e->kind==AWAKENED&&e->phase==1)return 0;
    if(attack&&e->slow)damage=damage*(10+e->slow)/10;
    if(e->kind==NEMESIS&&e->turns%2&&damage>1)damage=1;
    if(attack&&e->wings)damage/=2;
    if(attack&&damage>block&&damage-block<5&&HAS(Boot)){
        damage=block+5;
        if(boot)*boot=true;
    }
    if(e->kind==HEART_BOSS&&damage>block+e->cap)damage=block+e->cap;
    return damage;
}
int limit_enemy_damage(const Battle *b,const Enemy *e,int damage,bool attack){
    return limited_damage(b,e,damage,attack,NULL);
}
static void hit_enemy(Battle *b, Enemy *e, int damage,bool attack) {
    int hp=e->f.hp,block=e->f.block;
    if(e->kind==AWAKENED&&e->phase==1)return;
    if(attack&&e->f.vuln)PROC(PaperFrog);
    bool boot=false;
    damage=limited_damage(b,e,damage,attack,&boot);
    if(boot)PROC(Boot);
    if(attack&&(e->kind==SPIKER||e->kind==HEART_BOSS)&&e->guard)take_player_damage(b,e->guard);
    if(attack&&damage-block>=99)b->run->overkill=1;
    hit(&e->f,damage);
    if(e->kind==HEART_BOSS)e->cap-=hp-e->f.hp;
    if(attack&&block&&!e->f.block&&PROC(HandDrill))debuff(&e->f,&e->f.vuln,2);
    enemy_damaged(b,e,hp-e->f.hp,attack);
    if(attack&&b->envenom&&e->f.hp>0&&hp>e->f.hp)poison_target(b,e-b->e,b->envenom);
    if(attack&&b->hitCount<40){
        int j=b->hitCount++;b->hitTarget[j]=e-b->e;b->hitDamage[j]=damage>block?damage-block:0;b->hitCard[j]=BASE(b->active);
    }
    if(e->kind==4 && e->move<4 && e->f.hp>0){
        b->shift-=hp-e->f.hp;
        if(b->shift<=0){
            e->move=4;
            gain_block(&e->f,20);
        }
    }
}

void attack_enemy(Battle *b, int t, int base) {
    if (t < 0 || t >= b->eN || !b->e[t].alive) return;
    hit_enemy(b,&b->e[t], calc_damage(&b->p, &b->e[t].f, base),true);
    check_deaths(b);
}

// Report each target before death triggers can replace it or damage its allies.
// A single-target hit resolves deaths immediately, a group finishes the wave first.
static void direct_hit(Battle *b,int i,int n,int fireSource){
    Enemy *e=b->e+i;
    int before=e->f.hp;
    hit_enemy(b,e,n,false);
    if(fireSource>=0&&b->fireHit)b->fireHit(fireSource,i,before-e->f.hp);
}
void fire_enemy(Battle *b,int source,int target,int n){
    if((unsigned)target<b->eN&&b->e[target].alive){
        direct_hit(b,target,n,source);
        check_deaths(b);
    }
}
static void group_hit(Battle *b,int n,int fireSource){
    for(int i=0;i<b->eN;i++)if(b->e[i].alive)direct_hit(b,i,n,fireSource);
    check_deaths(b);
}
void fire_all(Battle *b,int source,int n){group_hit(b,n,source);}
void damage_all_raw(Battle *b,int n){group_hit(b,n,-1);}

static void shuffle(int *a, int n) {
    for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), t = a[i]; a[i] = a[j]; a[j] = t; }
}

void draw_cards(Battle *b, int n) {
    if(b->noDraw||n<=0)return;
    b->drawPending+=n;
    if(b->drawing)return;
    b->drawing=1;
    while (b->drawPending>0 && b->handN < MAX_HAND) {
        b->drawPending--;
        if (!b->drawN) {
            if (!b->discN) break;
            memcpy(DRAW_OF(b), DISC_OF(b), sizeof(int) * b->discN);
            b->drawN = b->discN; b->discN = 0;
            shuffle(DRAW_OF(b), b->drawN);on_shuffle(b);
        }
        int id=DRAW_OF(b)[--b->drawN];
        if(b->confused&&card_def(id)->cost>=0)id=(id&~(7<<28))|((1+rand()%4)<<28);
        bool seal=false;
        if(is_curse(id)&&slot5_run(b->run)){
            if(PROC(CharredGlove))b->hBonus+=3;
            seal=!b->hLocket&&PROC(ClaspedLocket);
            if(seal)b->hLocket=1;
        }
        b->hand[b->handN++]=id;
        if(b->cardMoved)b->cardMoved(id,TO_DEAL+b->handN-1);
        draw_status(b,id);
        if(seal){
            b->handN--;exhaust_card(b,id);b->drawPending+=2;
        }
    }
    b->drawPending=b->drawing=0;
}

static void finish_draw(Battle*b,int extra);
static void player_turn_start(Battle *b) {
    b->p.str+=b->demon;
    b->turn++; b->flame=0;
    b->aim=b->aimTurn;b->hLocket=0;b->p.hShoe=HAS(Horseshoe);
    b->hPrevious=b->hBasic=b->hDouble=b->hComboSpent=b->hTriggered=b->hCoalesce=0;
    if(b->hBrawl)for(int i=0;i<b->eN;i++)if(targetable(b->e+i))
        debuff(&b->e[i].f,&b->e[i].s5Mark,b->hBrawl);
    if(daily_has(b->run,MOD_CHAOS)&&reserve_piles(b,pile_total(b)+32)){
        int *pile=DRAW_OF(b);
        memmove(pile+10,pile,b->drawN*sizeof *pile);
        for(int i=0;i<10;i++)pile[9-i]=random_coloured(b->run,-1);
        b->drawN+=10;
    }
    b->discards=b->burst=0;
    b->doubleNow=b->doubleNext>0;
    if(b->doubleNext)b->doubleNext--;
    if(b->blur)b->blur--;
    else if(!b->barricade)b->p.block=b->p.block>15&&PROC(Calipers)?b->p.block-15:0;
    int bonus=b->turn>1&&!b->attacks&&PROC(ArtOfWar);
    int extra=b->turn>1&&b->cardsThisTurn<=3&&PROC(Pocketwatch)?3:0;
    b->energy=(b->energy&&PROC(IceCream)?b->energy:0)+b->maxEnergy+b->berserk+bonus+b->nextEnergy;
    if(b->energy<0)b->energy=0;
    watcher_start(b);
    extra+=b->learning;
    extra+=b->nextDraw+PROC(RingOfTheSerpent)+2*(b->turn==1&&PROC(SnakeRing));
    player_block(b,b->nextBlock);
    b->nextEnergy=b->nextBlock=b->nextDraw=b->hDrained=0;
    for(int i=0;i<b->eN;i++)poison_target(b,i,b->fumes);
    b->cardsThisTurn=b->playedTypes=b->attacks=b->skills=0;
    if(b->intangible)b->intangible--;
    if(HAS(IncenseBurner)&&++b->run->count[I_IncenseBurner]>=6){b->intangible++;PROC(IncenseBurner);b->run->count[I_IncenseBurner]=0;}
    if(HAS(HappyFlower)&&++b->run->count[I_HappyFlower]>=3){b->energy++;PROC(HappyFlower);b->run->count[I_HappyFlower]=0;}
    if(b->turn==3&&PROC(CaptainsWheel))player_block(b,18);
    if(PROC(Brimstone)){b->p.str+=2;for(int i=0;i<b->eN;i++)b->e[i].f.str++;}
    player_block(b,b->clay);b->clay=0;
    b->timeStop=0;
    for(int i=0;i<b->eN;i++)if(b->e[i].kind==HEART_BOSS)b->e[i].cap=b->e[i].difficulty>=19?200:300;
    orb_start(b);
    if(b->orbPhase){b->orbDraw=extra;return;}
    if(b->foresee&&b->drawN){watcher_scry_start(b,extra);return;}
    finish_draw(b,extra);
}
void watcher_resume_draw(Battle*b,int extra){finish_draw(b,extra);start_powers(b);}
static void finish_draw(Battle*b,int extra){
    int first=b->handN,opening=b->drawPerTurn+extra-(b->lessDraw>0)+2*b->hDesire;
    if(b->p.hp*2<=b->p.maxhp&&PROC(DentedPlate)){b->energy++;opening++;}
    if(opening>0)draw_cards(b,opening);
    for(int i=first,left=b->hEternal;i<b->handN&&left>0;i++)
        if(card_cost(b,b->hand[i])>=0){b->hand[i]=h_discount(b,b->hand[i],1);left--;}
    if(b->lessDraw)b->lessDraw--;
    relics_fire(b, RH_TURN_START, 0);
    if(HAS(WarpedTongs)){
        int list[MAX_HAND],n=0;
        for(int i=0;i<b->handN;i++)if(upgradable(b->hand[i]))list[n++]=i;
        if(n){int j=list[rand()%n];b->hand[j]=upgraded(b->hand[j]);PROC(WarpedTongs);}
    }
    if(b->brutality&&!battle_result(b)){
        draw_cards(b,b->brutality);lose_to_card(b,C_BRUTALITY,b->brutality);
    }
}

void battle_start(Battle *b, Run *r, RoomType room) {
    memset(b, 0, sizeof *b);
    b->run = r;
    b->p.hp = r->hp; b->p.maxhp = r->maxhp;
    b->maxEnergy = 3; b->drawPerTurn = 5+daily_has(r,MOD_DRAW);
    if(!reserve_piles(b,r->deckN+32))abort();
    memcpy(DRAW_OF(b), DECK_OF(r), sizeof(int) * r->deckN);
    b->drawN = r->deckN;
    for(int i=0;i<r->deckN;i++)if(BASE(DRAW_OF(b)[i])==D_GENETIC_ALGORITHM||BASE(DRAW_OF(b)[i])==S_RITUAL_DAGGER)DRAW_OF(b)[i]|=((i%127)+1)*RAMP_STEP;
    for(int i=0;i<r->deckN;i++)if(r->bottled[0]==i+1||r->bottled[1]==i+1||r->bottled[2]==i+1)DRAW_OF(b)[i]|=1<<25;
    b->confused=PROC(SneckoEye);b->drawPerTurn+=2*b->confused;
    shuffle(DRAW_OF(b), b->drawN);
    int top=b->drawN;
    for(int i=b->drawN-1;i>=0;i--)if(card_def(DRAW_OF(b)[i])->innate||(DRAW_OF(b)[i]&(1<<25))){
        int id=DRAW_OF(b)[i]&~(1<<25); DRAW_OF(b)[i]=DRAW_OF(b)[--top]; DRAW_OF(b)[top]=id;
    }
    spawn_encounter(b, room);
    b->room=room;
    b->maxEnergy+=PROC(CursedKey)+PROC(BustedCrown)+PROC(CoffeeDripper)+PROC(Ectoplasm)+PROC(FusionHammer)+PROC(MarkOfPain)+PROC(PhilosopherStone)+PROC(RunicDome)+PROC(Sozu)+PROC(VelvetChoker)+((room==ROOM_ELITE||room==ROOM_BOSS||room==ROOM_ARENA||room==ROOM_AMBUSH||room==ROOM_WAR)&&PROC(SlaversCollar));
    b->p.artifact=PROC(ClockworkSouvenir);b->buffer=PROC(FossilizedHelix);
    b->p.dex=PROC(OddlySmoothStone);b->thorns=3*PROC(BronzeScales);b->plate=4*PROC(ThreadAndNeedle);
    b->p.str=r->count[I_Girya]+2*((room==ROOM_ELITE||room==ROOM_AMBUSH||room==ROOM_ARENA)&&PROC(Sling));
    if(daily_has(r,MOD_FRAIL))b->p.frail+=2;
    if(daily_has(r,DAILY_TERMINAL))b->plate+=5;
    int lethal=daily_has(r,DAILY_LETHALITY)?3:0;
    b->p.str+=lethal;
    if(HAS(DuVuDoll)&&curse_count(r)&&PROC(DuVuDoll))b->p.str+=curse_count(r);
    b->firstAttack=8*PROC(Akabeko);on_skull(b);
    for(int i=0;i<b->eN;i++){
        Fighter*f=&b->e[i].f;
        if((room==ROOM_ELITE||room==ROOM_AMBUSH||room==ROOM_ARENA)&&PROC(PreservedInsect))f->hp=f->maxhp=(f->hp*3+2)/4;
        f->str+=PROC(PhilosopherStone)+lethal+2*daily_has(r,MOD_BRUTAL);
        if(PROC(RedMask))debuff(f,&f->weak,1);
        if(PROC(TwistedFunnel))poison_target(b,i,4);
    }
    if(r->silent!=2&&(PROC(PrismaticShard)||daily_has(r,MOD_DIVERSE)||daily_has(r,MOD_CHIMERA)||daily_has(r,MOD_BLUE)))b->slots=1;
    if(r->silent==2){
        b->slots=3+3*PROC(RunicCapacitor);b->focus=PROC(DataDisk);
        for(int j=0;j<r->relicN;j++)switch(r->relics[j]){
            case I_CrackedCore:PROC(CrackedCore);channel(b,O_LIGHTNING);break;
            case I_NuclearBattery:PROC(NuclearBattery);channel(b,O_PLASMA);break;
            case I_SymbioticVirus:PROC(SymbioticVirus);channel(b,O_DARK);break;
        }
    }
    if(PROC(GremlinMask))debuff(&b->p,&b->p.weak,1);
    if(PROC(MutagenicStrength)){b->p.str+=3;debuff(&b->p,&b->flex,3);}
    if(r->count[I_NeowsLament]<3&&PROC(NeowsLament)){r->count[I_NeowsLament]++;for(int i=0;i<b->eN;i++)b->e[i].f.hp=1;}
    player_turn_start(b);
    if(r->count[I_AncientTeaSet]){b->energy+=2;r->count[I_AncientTeaSet]=0;}
    // Controlled Chaos enlarges the bottom of the pile before the opening draw.
    // Only the original innate and bottled cards can increase the opening hand.
    int innate=r->deckN-top;
    if(innate>b->handN)draw_cards(b,innate-b->handN);
    relics_fire(b, RH_BATTLE_START, 0);
    if(PROC(MarkOfPain)){DRAW_OF(b)[b->drawN++]=C_WOUND;DRAW_OF(b)[b->drawN++]=C_WOUND;shuffle(DRAW_OF(b),b->drawN);}
    opening_book(b);
    start_powers(b);
}

void on_hp_loss(Battle *b,bool card){
    b->hpLoss++;b->chip=1;
    if(!b->p.hp&&!HAS(MarkOfBloom)){
        for(int i=0;i<slots(b->run);i++)if(*slot(b->run,i)==P_FairyPotion){
            *slot(b->run,i)=0;heal_battle(b,b->p.maxhp*(PROC(SacredBark)?6:3)/10);break;
        }
        if(!b->p.hp&&!b->run->count[I_LizardTail]&&PROC(LizardTail)){b->run->count[I_LizardTail]=1;heal_battle(b,b->p.maxhp/2);}
    }
    if(!b->p.hp)return;
    on_skull(b);
    if(PROC(SelfFormingClay))b->clay+=3;
    if(b->hpLoss==1&&PROC(CentennialPuzzle))draw_cards(b,3);
    if(PROC(RunicCube))draw_cards(b,1);
    if(b->hEnemyTurn&&PROC(RyeStalk))draw_cards(b,1);
    if(card)b->p.str+=b->rupture;
}
void take_player_damage(Battle *b,int damage){
    take_card_damage(b,-1,damage);
}
void take_card_damage(Battle *b,int id,int damage){
    int before=b->p.hp,block=b->p.block;
    if(b->intangible&&damage>1)damage=1;
    int lost=damage-b->p.block;
    if(lost>0){
        if(lost<=5&&PROC(Torii))lost=1;
        if(PROC(TungstenRod))lost--;
        if(lost&&b->buffer){b->buffer--;lost=0;}
        damage=b->p.block+lost;
    }
    if(damage>=before+block&&before>0&&!b->hGhost&&PROC(PetGhost)){b->hGhost=1;damage=block;}
    hit(&b->p,damage);
    if(id>=0&&b->cardHurt)b->cardHurt(id,before-b->p.hp,block-b->p.block);
    if(b->p.hp<before)on_hp_loss(b,false);
}
void card_hit_enemy(Battle *b,int t,int damage){
    if(t>=0&&t<b->eN&&b->e[t].alive){
        if(b->e[t].talk)player_block(b,b->e[t].talk);
        hit_enemy(b,&b->e[t],damage,true);check_deaths(b);
    }
}
void raw_enemy(Battle *b,int t,int amount){
    if(t>=0&&t<b->eN&&b->e[t].alive){
        direct_hit(b,t,amount,-1);
        check_deaths(b);
    }
}
static void finish_end(Battle*b);
void enemies_begin(Battle *b) {
    if(b->aim&&PROC(Spyglass))b->nextEnergy++;
    b->aim=0;
    for(int i=0;i<b->eN;i++){
        Enemy *e=b->e+i;
        if(e->holdMark)e->holdMark--;
        else e->s5Mark=0;
    }
    if(b->turn==7&&PROC(StoneCalendar))damage_all_raw(b,52);
    if(b->bomb[0])fire_all(b,C_THE_BOMB,b->bomb[0]);
    b->bomb[0]=b->bomb[1];b->bomb[1]=b->bomb[2];b->bomb[2]=0;
    if(b->regen){heal_battle(b,b->regen);b->regen--;}
    if(b->noBlock)b->noBlock--;
    b->dup=0;b->p.dex-=b->tempDex;b->tempDex=0;
    orb_end(b);
    if(!b->orbPhase)finish_end(b);
}
static void finish_end(Battle*b){
    if(!b->p.block&&PROC(Orichalcum))player_block(b,6);
    if(PROC(BrassTacks))player_block(b,2);
    player_block(b,b->plate);
    if(b->constrict)take_player_damage(b,b->constrict);
    if(b->dexLoss)debuff(&b->p,&b->p.dex,-b->dexLoss);
    end_hand(b);b->ending=b->retainMask=0;b->p.net=0;b->decayVuln=b->p.vuln>0;
    for(int i=0;!b->vault&&i<b->eN;i++){
        Enemy*e=b->e+i;
        if(e->kind!=SPHERE)e->f.block=0;
        if(e->kind==SNAKE_PLANT||e->kind==MASS)e->guard=0;
        e->tickLoss=e->choke=e->slow=0;
        if(e->wings)e->wings=e->difficulty>=17?4:3;
    }
    b->hEnemyTurn=1;
    b->poisonPending=!b->vault;
    if(!b->paced)poison_tick(b);
    b->p.str-=b->flex;b->flex=b->noDraw=b->rage=b->twice=0;
    if (b->p.weak) b->p.weak--;
    if (b->p.frail) b->p.frail--;

}

void poison_tick(Battle *b){
    if(!b->poisonPending)return;
    b->poisonPending=false;
    // Poison loses one stack per enemy turn and bypasses block, including Barricade.
    for(int i=0;i<b->eN&&!battle_result(b);i++){
        Enemy*e=b->e+i;
        if(targetable(e)&&e->poison>0){
            int hp=e->f.hp,saved=e->f.block;
            e->f.block=0;
            hit_enemy(b,e,e->poison,false);
            e->tickLoss=hp-e->f.hp;
            if(e->f.hp>0)e->poison--;
            e->f.block+=saved;
            check_deaths(b);
        }
    }
}
void enemies_end(Battle *b){
    b->hEnemyTurn=0;
    if(b->vault){b->vault=0;if(!battle_result(b)){player_turn_start(b);if(!b->orbPhase&&!b->scryStart)start_powers(b);}return;}
    for(int i=0;i<b->eN;i++)b->e[i].newborn=false;
    if (b->p.vuln&&b->decayVuln) b->p.vuln--;
    b->log[0] = 0;
    for(int i=0;i<b->eN;i++){b->e[i].f.str+=b->restore[i];b->restore[i]=0;}
    b->p.str+=b->ritual;
    if(!battle_result(b)){player_turn_start(b);if(!b->orbPhase&&!b->scryStart)start_powers(b);}
}

void finish_orbs(Battle*b){
    int phase=b->orbPhase;b->orbPhase=ORB_IDLE;
    if(battle_result(b))return;
    if(phase==ORB_END)finish_end(b);
    if(phase==ORB_START){
        b->focus-=b->bias;
        finish_draw(b,b->orbDraw);
        start_powers(b);
    }
}
void end_turn(Battle *b){
    enemies_begin(b);
    for(int i=0;!b->vault&&i<b->eN && b->p.hp>0;i++){
        if(!b->e[i].alive&&b->e[i].kind!=DARKLING)continue;
        int hit_no=0;
        while(enemy_step(b,i,hit_no))hit_no++;
    }
    enemies_end(b);
}

int battle_result(const Battle *b) {
    if (b->p.hp <= 0) return -1;
    for (int i = 0; i < b->eN; i++) if (b->e[i].alive) return 0;
    return 1;
}

void battle_finish(Battle *b) {
    if (battle_result(b)==1&&!b->escaped){
        if(b->room==ROOM_ELITE&&PROC(BloodyTooth)){gain_gold(b->run,35);heal_battle(b,7);}
        if(PROC(FaceOfCleric)){b->run->maxhp++;b->p.maxhp++;if(!HAS(MarkOfBloom))b->p.hp++;}
        if(b->repair)heal_battle(b,b->repair);
        if(b->p.hp*2<=b->p.maxhp&&PROC(MeatOnTheBone))heal_battle(b,12);
        if(PROC(BlackBlood))heal_battle(b,12);
        relics_fire(b, RH_BATTLE_END, 0);
    }
    b->run->hp = b->p.hp;
}

void run_new(Run *r) {
    memset(r, 0, sizeof *r);
    r->route=0x80000000u;
    r->hp = r->maxhp = 80; r->seed=(unsigned)rand(); r->gold = 99; r->rareOffset = -5;
    for (int i = 0; i < 5; i++) DECK_OF(r)[r->deckN++] = CARD_STRIKE;
    for (int i = 0; i < 4; i++) DECK_OF(r)[r->deckN++] = CARD_DEFEND;
    DECK_OF(r)[r->deckN++]=5;
    r->relics[r->relicN++] = RELIC_STARTER;
    plan_act(r);
}

void run_silent(Run*r){
    run_new(r);
    r->silent=1;
    r->hp=r->maxhp=70;
    r->deckN=0;
    for(int i=0;i<5;i++)DECK_OF(r)[r->deckN++]=G_STRIKE;
    for(int i=0;i<5;i++)DECK_OF(r)[r->deckN++]=G_DEFEND;
    DECK_OF(r)[r->deckN++]=G_SURVIVOR;
    DECK_OF(r)[r->deckN++]=G_NEUTRALIZE;
    r->relics[0]=I_SnakeRing;
}

void run_defect(Run*r){
    run_new(r);r->silent=2;r->hp=r->maxhp=75;
    for(int i=0;i<8;i++)DECK_OF(r)[i]=i<4?D_STRIKE:D_DEFEND;
    DECK_OF(r)[8]=D_ZAP;DECK_OF(r)[9]=D_DUALCAST;
    r->relics[0]=I_CrackedCore;
}

void run_watcher(Run*r){
    run_new(r);r->silent=3;r->hp=r->maxhp=72;
    for(int i=0;i<8;i++)DECK_OF(r)[i]=i<4?W_STRIKE:W_DEFEND;
    DECK_OF(r)[8]=W_ERUPTION;DECK_OF(r)[9]=W_VIGILANCE;
    r->relics[0]=I_PureWater;
}
