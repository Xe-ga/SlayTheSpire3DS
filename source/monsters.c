#include "game.h"
#include <stdlib.h>
#include <string.h>

// Exordium encounter lists are decided before entering a room. Combat draws,
// input timing and changes to the route cannot advance this stream.
static int roll(unsigned *s,int n){
    *s=*s*1664525u+1013904223u;
    unsigned x=*s; x^=x>>16;x*=0x7feb352du;x^=x>>15;
    return (x>>1)%n;
}
static int ai(Battle *b,int n){return roll(&b->ai,n);}
int boss_kind(const Run *r){return r->secondBoss?r->secondBoss:r->version==ACT5?r->boss:4;}
static int encounter(unsigned *s,int count,int prev,int prev2){
    static const int weights[]={0,4,4,4,4,4,2,4,4,2,3,3,2,4,4};
    int pool[40],n=0;
    for(int i=count<3?1:5;i<=(count<3?4:14);i++){
        if(i==prev||i==prev2)continue;
        if(count==3&&((prev==3&&i==13)||(prev==4&&(i==8||i==9))))continue;
        for(int j=0;j<weights[i];j++)pool[n++]=i;
    }
    return pool[roll(s,n)];
}
static void spawn(Battle*,int);
static void status(Battle*,int,int);
#include "ascension_hp.inc"
#include "city.inc"
static void sample(Battle*,int*,int,int);
#include "beyond.inc"

void plan_act(Run *r){
    unsigned seed=r->seed^0x532d1b87u;
    r->version=ACT5;
    r->boss=r->act==4?HEART_BOSS:r->act==3?TIME_EATER+roll(&seed,3):r->act==2?CHAMP+roll(&seed,3):(int[]){4,HEXA,SLIME_BOSS}[roll(&seed,3)];
    for(int i=0;i<16;i++){
        r->normal[i]=r->act>=3?beyond_group(&seed,i,i?r->normal[i-1]:0,i>1?r->normal[i-2]:0):r->act==2?city_group(&seed,i,i?r->normal[i-1]:0,i>1?r->normal[i-2]:0):encounter(&seed,i,i?r->normal[i-1]:0,i>1?r->normal[i-2]:0);
        int e=1+roll(&seed,i?2:3);
        if(i&&e>=r->elite[i-1])e++;
        r->elite[i]=e;
    }
    r->unknown[0]=10;r->unknown[1]=3;r->unknown[2]=2;r->unknownElite=0;
}
Move enemy_intent(const Enemy *e){
    Move m=ENEMIES[e->kind].moves[e->move];
    if((e->kind==1||e->kind==GREEN_LOUSE)&&!e->move&&e->bite)m.val=e->bite;
    if(e->kind==HEXA&&e->move==1)m.val=e->divider;
    if(e->kind==STAB_BOOK&&!e->move)m.hits=e->guard;
    if(e->kind==TRANSIENT)m.val=30+10*e->turns;
    if(e->kind==DARKLING&&!e->move)m.val=e->bite;
    if(e->kind==GIANT&&e->move==2){
        int step=e->turns-(e->difficulty>=18?3:4);
        m.val=step>=4?50:30+5*(step>0?step:0);
    }
    if(e->kind==MAW&&e->move==3)m.hits=e->turns>=198?99:1+e->turns/2;
    // Difficulty belongs to the creature, including summons and mixed encounters.
    // Overrides are indexed by the move, so fixed hits remain fixed.
    static const unsigned char tuned[MONSTER_COUNT][10]={
        [0]={4},[3]={0,16,8},[4]={0,36,0,0,0,10},[5]={12,4},
        [6]={13,8},[7]={14,0,9},[8]={10},[9]={20,20},[10]={0,4},
        [11]={11,11,0,14},[12]={12,0,8},[13]={18,0,12},[14]={5},[15]={5},
        [16]={0,8},[17]={10},[18]={6},[19]={10},[SPIKE_L]={18},[WIZARD]={0,30},
        [SLIME_BOSS]={0,0,38},[HEXA]={0,0,0,6,0,0,6,0,3},
        [BYRD]={0,0,14},[CHOSEN]={6,0,12,0,21},[SPHERE]={0,11,11,11},
        [MUGGER]={11,11,0,18},[PARASITE]={7,12,21},[CENTURION]={14,0,7},
        [MYSTIC]={9,3},[SNAKE_PLANT]={8},[SNECKO]={0,18,10},[STAB_BOOK]={7,24},
        [GREMLIN_LEADER]={0,4},[CHAMP]={18,14,0,3},[AUTOMATON]={0,8,3,50},
        [COLLECTOR]={0,21,4},[BEAR]={0,10,20},[POINTY]={6},[ROMEO]={0,12,17},
        [WALKER]={16,11},[SPIKER]={9},[EXPLODER]={11},[REPULSOR]={0,13},
        [DARKLING]={0,9},[GROWTH]={18,25},[MAW]={0,30},[MASS]={38,9,16,12},
        [NEMESIS]={7},[REPTOMANCER]={0,16,34},[TIME_EATER]={8,32},
        [DONU]={0,12},[DECA]={12},[SPIRE_SHIELD]={14,0,38},[HEART_BOSS]={0,0,45}
    };
    int k=e->kind;
    bool boss=k==4||k==HEXA||k==SLIME_BOSS||(k>=CHAMP&&k<=COLLECTOR)||
        (k>=TIME_EATER&&k<=DECA)||k==HEART_BOSS;
    bool elite=k==3||k==8||k==9||(k>=STAB_BOOK&&k<=TASKMASTER)||
        (k>=GIANT&&k<=REPTOMANCER)||k==SPIRE_SHIELD||k==SPIRE_SPEAR;
    if(e->difficulty>=(boss?4:elite?3:2)){
        if(tuned[k][e->move])m.val=tuned[k][e->move];
        if(k==BYRD&&!e->move)m.hits=6;
        if(k==HEART_BOSS&&e->move==1)m.hits=15;
        if(k==SPIRE_SPEAR&&e->move==1)m.hits=4;
        if(k==TRANSIENT||(k==GIANT&&e->move==2))m.val+=10;
    }
    int a=e->move,d=e->difficulty;
    switch(k){
    case 1:if(a&&d>=17)m.val=4;break;
    case 5:if(a==1&&d>=2)m.val=d>=17?5:4;break;
    case 8:if(a&&d>=18)m.val=3;break;
    case 9:if(a==2&&d>=18)m.val=2;break;
    case 10:if(a&&d>=17)m.val=4;break;
    case 16:if(!a&&d>=7)m.val=d>=17?11:8;break;
    case SPIKE_L:if(a==1&&d>=17)m.val=3;break;
    case SLIME_BOSS:if(!a&&d>=19)m.val=5;break;
    case HEXA:if(a==5&&d>=19)m.val=3;break;
    case SPHERE:if(!a&&d>=17)m.val=35;break;
    case MUGGER:if(a==2&&d>=17)m.val+=6;break;
    case CENTURION:if(a==1&&d>=17)m.val=20;break;
    case MYSTIC:if(a&&d>=17)m.val=a==1?4:20;break;
    case GREMLIN_LEADER:if(a==1&&d>=18)m.val=5;break;
    case CHAMP:
        if(a==2&&d>=9)m.val=d>=19?20:18;
        if(a==3||a==5)m.val=(a==5?3:1)*(d>=19?4:d>=4?3:2);
        break;
    case COLLECTOR:if(a>=2&&d>=19)m.val=5;break;
    case BEAR:if(!a&&d>=17)m.val=4;break;
    case MAW:if((!a||a==2)&&d>=17)m.val=5;break;
    default:break;
    }
    return m;
}
static int decide(Battle *b,Enemy *e){
    int k=e->kind,last=e->move,r=ai(b,100);
    if(k>=WALKER)return beyond_move(b,e,r);
    if(k>=BYRD)return city_move(b,e,r);
    bool twice=last==e->previous;
    switch(k){
    case 0:return last<0?(e->difficulty>=17?1:ai(b,2)):1-last;
    case 1:case GREEN_LOUSE:return last==1&&e->difficulty>=17?0:twice&&last>=0?1-last:r<25;
    case 2:return last<0?0:1;
    case 3:return last<0?0:e->difficulty>=18?(last!=2&&e->previous!=2?2:1):r<33||(last==1&&twice)?2:1;
    case 4:return last==3?0:last==6?3:last+1;
    case 5:
        if(last<0)return 0;
        if(r<25)return last==0?(ai(b,10000)<5625?1:2):0;
        if(r<55)return last==2&&twice?(ai(b,1000)<357?0:1):2;
        return last==1?(ai(b,1000)<416?0:2):1;
    case 6:return (r>=40&&!(twice&&last==0))||(last==1&&(twice||e->difficulty>=17))?0:1;
    case 7:
        if(last<0)return 0;
        if(!e->netUsed&&r>=75)return 1;
        return (r>=55&&e->netUsed&&!(twice&&last==0))||(last==2&&(twice||e->difficulty>=17))?0:2;
    case 8:return last==0?1:0;
    case 9:return last<0|| (last==3&&e->turns<3)?3:last>=2?0:last+1;
    case 10:return r<60?(last==0&&twice):last!=1;
    case 11:return last<1?last+1:last==1?(ai(b,2)?2:3):last==3?2:4;
    case 12:case 13:
        if(e->difficulty>=17){
            int alt=k==13?6:5;
            if(r<40)return last==2&&twice?(ai(b,10)<alt?0:1):2;
            if(r<(k==13?70:80))return last==0&&twice?(ai(b,10)<alt?2:1):0;
            return last==1?(ai(b,10)<(k==13?4:5)?2:0):1;
        }
        if(r<30)return last==2&&twice?ai(b,2):2;
        if(r<70)return last==0?(ai(b,10)<4?2:1):0;
        return last==1&&twice?(ai(b,10)<4?2:0):1;
    case 19:case SPIKE_L:return last==1&&e->difficulty>=17?0:twice&&last>=0?1-last:r>=30;
    case WIZARD:return e->difficulty>=17&&last==1?1:last==1?0:e->turns%4==2?1:0;
    case SLIME_BOSS:return (last+1)%3;
    case HEXA:return last==8?2:last+1;
    default:return 0;
    }
}
void init_enemy(Battle *b,Enemy *e,int k,int hp){
    const EnemyDef *d=&ENEMIES[k];
    *e=(Enemy){.kind=k,.move=-1,.previous=-2,.alive=true};
    e->difficulty=b->run?b->run->difficulty:0;
    int level=e->difficulty;
    bool tougher=ascHP[k].level&&level>=ascHP[k].level;
    int lo=tougher?ascHP[k].lo:d->hpMin,hi=tougher?ascHP[k].hi:d->hpMax;
    // A split passes the parent's current HP, even on high ascension.
    e->f.hp=e->f.maxhp=hp?hp:lo+ai(b,hi-lo+1);
    if(k==4)b->threshold=b->shift=level>=19?40:level>=9?35:30;
    if(k==SPIKER)e->guard=level>=17?7:level>=2?4:3;
    if(k==AWAKENED&&e->difficulty>=4)e->f.str=2;
    if(k==DARKLING)e->bite=(e->difficulty>=2?9:7)+ai(b,5);
    if(k==DONU||k==DECA)e->f.artifact=level>=19?3:2;
    if(k==SPIRE_SHIELD||k==SPIRE_SPEAR)e->f.artifact=level>=18?2:1;
    if(k==AWAKENED)e->regen=level>=19?15:10;
    if(k==HEART_BOSS){e->cap=level>=19?200:300;b->beat=level>=19?2:1;}
    if(k==BYRD)e->wings=level>=17?4:3;
    if(k==AUTOMATON||k==SPHERE)e->f.artifact=3;
    if(k==SPHERE)e->f.block=40;
    if(k==PARASITE)e->armor=e->f.block=14;
    if(k==STAB_BOOK)e->guard=2;
    if(k==8)e->f.artifact=1;
    if(k==9)e->f.block=8;
    if(k==1||k==GREEN_LOUSE){e->bite=(e->difficulty>=2?6:5)+ai(b,3);e->curl=level>=17?9+ai(b,4):(level>=7?4:3)+ai(b,5);}
    e->move=decide(b,e);
}
static int louse(Battle *b){return ai(b,2)?GREEN_LOUSE:1;}
static int weak_mob(Battle *b){return (int[]){louse(b),12,19}[ai(b,3)];}
static void spawn(Battle *b,int k){
    if(b->eN<MAX_ENEMIES){init_enemy(b,&b->e[b->eN],k,0);b->eN++;}
}
static void sample(Battle *b,int *set,int n,int count){
    while(count--){int i=ai(b,n);spawn(b,set[i]);set[i]=set[--n];}
}
void spawn_encounter(Battle *b,RoomType room){
    Run *r=b->run;
    b->ai=r->seed^(r->floor*0x52ab67bu)^(r->fights*0x7fa122fu)^(r->eliteN*0x98abcfu);
    if(room==ROOM_WAR){
        int k=(int[]){4,SLIME_BOSS,HEXA}[ai(b,3)];
        
        spawn(b,k);return;
    }
    if(room==ROOM_FUNGI){for(int i=0;i<3;i++)spawn(b,10);return;}
    if(room==ROOM_SLAVERS){spawn(b,6);spawn(b,7);return;}
    if(room==ROOM_ARENA){spawn(b,TASKMASTER);spawn(b,3);return;}
    if(room==ROOM_AMBUSH){
        switch((r->seed+r->floor)%3){
        case 0:spawn(b,3);break;
        case 1:spawn(b,9);b->e[0].move=2;break;
        default:for(int i=0;i<3;i++){spawn(b,8);b->e[i].move=(i+1)%2;}break;
        }
        return;
    }
    if(room==ROOM_SPHERE){spawn(b,WALKER);spawn(b,WALKER);return;}
    if(room==ROOM_BOSS&&boss_kind(r)==DONU){spawn(b,DECA);spawn(b,DONU);return;}
    if(room==ROOM_BOSS&&boss_kind(r)==AWAKENED){spawn(b,2);spawn(b,2);spawn(b,AWAKENED);return;}
    if(room==ROOM_BOSS){spawn(b,boss_kind(r));return;}
    if(room==ROOM_BANDITS){city_spawn(b,17);return;}
    if(room==ROOM_ELITE){
        int e;
        if(r->version==ACT5&&r->eliteN<16)e=r->elite[r->eliteN++];
        else {do e=1+ai(b,3);while(e==r->lastElite);}
        r->lastElite=e;
        if(r->act==4){spawn(b,SPIRE_SHIELD);spawn(b,SPIRE_SPEAR);b->facing=1;return;}
        if(r->act==3){beyond_spawn(b,11+e);return;}
        if(r->act==2){city_spawn(b,13+e);return;}
        if(e<3)spawn(b,e==1?3:9);
        else for(int i=0;i<3;i++){spawn(b,8);b->e[i].move=(i+1)%2;}
        return;
    }
    int pick=r->version==ACT5&&r->fights<16?r->normal[r->fights]:encounter(&b->ai,r->fights,r->prev,r->prev2);
    r->prev2=r->prev;r->prev=b->encounter=pick;r->fights++;
    if(r->act==3){beyond_spawn(b,pick);return;}
    if(r->act==2){city_spawn(b,pick);return;}
    switch(pick){
    case 1:spawn(b,2);break;
    case 2:spawn(b,5);break;
    case 3:case 13:for(int i=0;i<(pick==3?2:3);i++)spawn(b,louse(b));break;
    case 4:{int a=ai(b,2);spawn(b,a?18:0);spawn(b,a?12:19);break;}
    case 5:spawn(b,6);break;
    case 6:sample(b,(int[]){14,14,17,17,15,15,16,WIZARD},8,4);break;
    case 7:spawn(b,11);break;
    case 8:spawn(b,ai(b,2)?13:SPIKE_L);break;
    case 9:sample(b,(int[]){0,0,18,18,18},5,5);break;
    case 10:spawn(b,weak_mob(b));spawn(b,(int[]){2,6+ai(b,2),11}[ai(b,3)]);break;
    case 11:spawn(b,ai(b,2)?5:10);spawn(b,weak_mob(b));break;
    case 12:spawn(b,7);break;
    case 14:spawn(b,10);spawn(b,10);break;
    }
}
void enemy_damaged(Battle *b,Enemy *e,int lost,bool attack){
    if(!e->f.hp)return;
    if(attack&&e->wings&&!--e->wings)e->move=3;
    if(lost<=0)return;
    if(e->kind==TRANSIENT)e->f.str-=lost;
    if(attack&&e->kind==MASS){gain_block(&e->f,3+e->guard++);e->move=decide(b,e);}
    if(attack&&e->kind==PARASITE&&e->armor&&!--e->armor)e->move=3;
    if(attack&&e->kind==SNAKE_PLANT)gain_block(&e->f,3+e->guard++);
    if(e->kind==CHAMP&&!e->phase&&2*e->f.hp<=e->f.maxhp){e->phase=1;e->move=5;}
    if(attack&&e->curl){gain_block(&e->f,e->curl);e->curl=0;}
    if(attack&&e->kind==14)e->f.str+=e->difficulty>=17?2:1;
    if(attack&&(e->kind==DECA||e->kind==DONU)&&e->armor)e->armor--;
    if(e->kind==9&&e->move==3)e->move=4;
    if((e->kind==13||e->kind==SPIKE_L||e->kind==SLIME_BOSS)&&e->f.hp*2<=e->f.maxhp)
        e->move=ENEMIES[e->kind].moveN-1;
}
static void status(Battle *b,int card,int count){
    while(count-->0&&reserve_piles(b,pile_total(b)+2)){
        DISC_OF(b)[b->discN++]=card;
        if(b->cardMoved)b->cardMoved(card,TO_DISCARD);
    }
}
static void split(Battle *b,Enemy *e){
    if(b->eN>=MAX_ENEMIES)return;
    int k=e->kind,h=e->f.hp;
    init_enemy(b,e,k==SLIME_BOSS?SPIKE_L:k==13?12:19,h);
    Enemy *other=b->e+b->eN++;
    init_enemy(b,other,k==SLIME_BOSS?13:e->kind,h);
    e->newborn=other->newborn=true;
}
static int ally(Battle *b,Enemy *e){
    int set[MAX_ENEMIES],n=0;
    for(int i=0;i<b->eN;i++)if(b->e[i].alive&&e!=b->e+i)set[n++]=i;
    return n?set[ai(b,n)]:-1;
}
bool enemy_step(Battle *b,int index,int hit_no){
    Enemy *e=b->e+index;
    if(e->kind==DARKLING&&!e->alive&&!battle_result(b)){
        if(e->move==3)e->move=4;
        else if(e->move==4){
            e->alive=true;e->f.hp=e->f.maxhp/2;
            e->turns++;e->move=decide(b,e);e->previous=4;
        }
        return false;
    }
    if(!e->alive||e->newborn)return false;
    if(e->hStunned){e->hStunned--;return false;}
    int k=e->kind,a=e->move;
    Move m=enemy_intent(e);
    int priorHP=b->p.hp;
    switch(m.type){
    case M_ATTACK:
        int prior=b->hpLoss;
        if(e->f.weak)PROC(PaperCrane);
        int damage=intent_damage(b,e,m.val);
        if((k==SPIRE_SHIELD||k==SPIRE_SPEAR)&&index!=b->facing&&b->e[1-index].alive)damage=damage*3/2;
        int beforeHit=b->p.hp;
        if(b->ward>0&&!b->intangible&&damage>b->p.block+2){
            damage=b->p.block+2;
            b->ward--;
        }
        take_player_damage(b,damage);
        if(b->p.hp>0&&b->p.hp<beforeHit)channel_many(b,O_LIGHTNING,b->staticShock);
        if(b->plate&&prior!=b->hpLoss)b->plate--;
        if(k==STAB_BOOK&&priorHP>b->p.hp)status(b,C_WOUND,1);
        if(b->p.hp>0){
            if(b->flame)fire_enemy(b,C_FLAME_BARRIER,index,b->flame+b->thorns);
            else if(b->thorns)raw_enemy(b,index,b->thorns);
        }
        if(!targetable(e)||!b->p.hp)return false;
        if(hit_no+1<m.hits)return true;
        if(k==12&&a==2)status(b,C_SLIMED,1);
        if(k==13&&a==2)status(b,C_SLIMED,2);
        if(k==19||k==SPIKE_L)status(b,C_SLIMED,k==19?1:2);
        if(k==3&&a==2)debuff(&b->p,&b->p.vuln,2);
        if(k==7&&a==2)debuff(&b->p,&b->p.vuln,1+(e->difficulty>=17));
        if(((k==6&&a==1)||k==15)&&!HAS(Ginger))debuff(&b->p,&b->p.weak,1+(k==6&&e->difficulty>=17));
        if(k==15&&e->difficulty>=17&&!HAS(Turnip))debuff(&b->p,&b->p.frail,1);
        if(k==5&&a==2)gain_block(&e->f,5);
        if(k==11||k==MUGGER){int amount=e->difficulty>=17?20:15;if(b->run->gold<amount)amount=b->run->gold;e->stolen+=amount;b->run->gold-=amount;}
        if(k==HEXA){
            if(a==2||a==4||a==7)status(b,C_BURN+UPGRADE*e->burnPlus,e->difficulty>=19?2:1);
            if(a==8){
                for(int i=0;i<b->drawN;i++)if(DRAW_OF(b)[i]==C_BURN)DRAW_OF(b)[i]+=UPGRADE;
                for(int i=0;i<b->discN;i++)if(DISC_OF(b)[i]==C_BURN)DISC_OF(b)[i]+=UPGRADE;
                e->burnPlus=1;status(b,C_BURN+UPGRADE,3);
            }
        }
        break;
    case M_BLOCK:
        if(k==BRONZE_ORB)gain_block(&b->e[0].f,m.val);
        else if(k==16||k==CENTURION){int j=ally(b,e);if(j>=0)gain_block(&b->e[j].f,m.val);}
        else gain_block(&e->f,m.val);
        break;
    case M_BUFF:
        if(k==MYSTIC||k==GREMLIN_LEADER||k==COLLECTOR){
            for(int i=0;i<b->eN;i++){
                Enemy*other=b->e+i;
                if(!other->alive)continue;
                if(k==MYSTIC&&a==2){
                    other->f.hp+=m.val;if(other->f.hp>other->f.maxhp)other->f.hp=other->f.maxhp;
                }else other->f.str+=m.val;
                if(k==GREMLIN_LEADER&&other!=e)gain_block(&other->f,e->difficulty>=18?10:6);
            }
        }else if(k!=CHAMP||a!=5)e->f.str+=m.val;
        if(k==5||k==HEXA)gain_block(&e->f,k==5?(e->difficulty>=17?9:6):12);
        break;
    case M_WEAK:if(!HAS(Ginger))debuff(&b->p,&b->p.weak,m.val);break;
    case M_FRAIL:if(!HAS(Turnip))debuff(&b->p,&b->p.frail,m.val);break;
    case M_VULN:debuff(&b->p,&b->p.vuln,m.val);if(k==4)if(!HAS(Ginger))debuff(&b->p,&b->p.weak,2);break;
    case M_DAZE:if(k!=CHOSEN)status(b,C_DAZED,m.val);break;
    case M_DRAIN:
        debuff(&b->p,&b->p.dex,-m.val);
        if(k!=BEAR)debuff(&b->p,&b->p.str,-m.val);
        break;
    case M_NET:debuff(&b->p,&b->p.net,1);e->netUsed=1;break;
    case M_ESCAPE:e->alive=false;return false;
    case M_CHARGE:if(k==HEXA)e->divider=1+b->p.hp/12;break;
    case M_SLIME:status(b,C_SLIMED,m.val);break;
    case M_SPLIT:split(b,e);return false;
    case M_SLEEP:if(e->turns<2)gain_block(&e->f,8);break;
    default:break;
    }
    if(k>=WALKER)beyond_special(b,e,a);
    else if(k>=BYRD)city_special(b,e,a,priorHP>b->p.hp?priorHP-b->p.hp:0);
    if(k==4&&a==6){b->threshold+=10;b->shift=b->threshold;}
    if(k==2&&a)e->f.str+=e->difficulty>=17?5:e->difficulty>=2?4:3;
    if(k==3)b->enrage=e->difficulty>=18?3:2;
    for(int i=0;i<b->run->relicN;i++)if(b->run->relics[i]==14)b->p.weak=0;
    if(e->alive){
        gain_block(&e->f,e->metal);
        if(k==DECA||k==DONU)gain_block(&e->f,e->armor);
        if(e->regen&&e->f.hp>0){e->f.hp+=e->regen;if(e->f.hp>e->f.maxhp)e->f.hp=e->f.maxhp;}
    }
    e->turns++;
    if(e->move==a){e->move=decide(b,e);e->previous=a;}
    if(e->lockOn)e->lockOn--;
    if(e->f.weak)e->f.weak--;
    if(e->f.vuln)e->f.vuln--;
    return false;
}
