#include "event_ids.h"
// City encounters use a separate deterministic stream. Floor indices are local.
static const int cityWeight[]={2,2,2,2,2,2,2,6,4,6,3,3,3};
static int city_group(unsigned*s,int i,int prev,int older){
    int pool[32],n=0;
    for(int j=i<2?1:6;j<=(i<2?5:13);j++){
        if(j==prev||j==older)continue;
        if(i==2&&((j==6&&(prev==2||prev==4))||(j==7&&prev==1)||
                  (j==11&&prev==2)||(j==13&&prev==3)))continue;
        for(int t=0;t<cityWeight[j-1];t++)pool[n++]=j;
    }
    return pool[roll(s,n)];
}
void enter_city(Run*r){enter_act(r,2);}
void enter_act(Run*r,int act){
    r->act=act;r->secondBoss=0;heal_run(r,r->difficulty>=5?((r->maxhp-r->hp)*3+2)/4:r->maxhp);r->floor=0;
    r->seed=1664525u*r->seed+1013904223u;
    r->fights=r->prev=r->prev2=r->lastElite=r->eliteN=r->lastShop=0;
    r->route=0x80000000u;r->seenEvents&=(ALL_KEYS|ASCEND_ONE|ONCE_LOW);
    // Only regular shrine pools refresh. Preserve all one-time encounters.

    r->moreEvents&=~REPEAT_HIGH;memset(r->path,0,sizeof r->path);
    plan_act(r);
}
static int companions(Battle*b,Enemy*e){
    int n=0;
    for(int i=0;i<b->eN;i++)if(b->e+i!=e&&b->e[i].alive)n++;
    return n;
}
static int city_move(Battle*b,Enemy*e,int r){
    int a=e->move,t=e->turns;
    bool twice=a==e->previous;
    switch(e->kind){
    case BYRD:
        if(a==3)return 4;
        if(a==4)return 5;
        if(!t)return r<62?0:1;
        if(r<50&&!(a==0&&twice))return 0;
        if(r<70&&a!=1)return 1;
        return a==2?0:2;
    case CHOSEN:return !t?(e->difficulty>=17?1:0):t==1&&e->difficulty<17?1:a==2||a==3?(r<40?4:0):(r<50?2:3);
    case SPHERE:return !t?0:t==1?1:a==2?3:2;
    case MUGGER:return a<1?a+1:a==1?(r<50?2:3):a==3?2:4;
    case PARASITE:return !t&&e->difficulty>=17?2:a!=2&&r<20?2:r<60?(a==0&&twice?1:0):(a==1&&twice?0:1);
    case CENTURION:return r<65&&!(twice&&a>0)?(companions(b,e)?1:2):0;
    case MYSTIC:
        for(int i=0;i<b->eN;i++)if(b->e[i].alive&&b->e[i].f.maxhp-b->e[i].f.hp>(e->difficulty>=17?20:15)&&!(a==2&&twice))return 2;
        return (r>=40&&!(a==0&&(twice||e->difficulty>=17)))||(a==1&&twice)?0:1;
    case SNAKE_PLANT:
        if(e->difficulty>=17)return a==1||e->previous==1?0:r>=65||(a==0&&twice);
        return a==1?0:twice&&a==0?1:r>=65;
    case SNECKO:return !t?0:(a==1&&twice)||r<40?2:1;
    case STAB_BOOK:return a==1?0:(a==0&&twice)||r>=85?1:0;
    case GREMLIN_LEADER:{
        int n=companions(b,e);
        if(n<2&&a!=2&&r<(n?50:75))return 2;
        return a==1?0:r<60?1:0;}
    case CHAMP:
        if(a==5)return 6;
        if(e->phase&&a!=6&&e->previous!=6)return 6;
        if(!e->phase&&t%4==3)return 4;
        if(r<=(e->difficulty>=19?30:15)&&a!=2&&e->guard<2)return 2;
        if(r<30&&a!=3)return 3;
        return a==1?0:a==0?1:r<55?1:0;
    case AUTOMATON:return !t?0:(int[]){1,2,1,2,3,e->difficulty>=19?2:4}[(t-1)%6];
    case COLLECTOR:
        if(!t)return 0;
        if(t==3)return 3;
        if(companions(b,e)<2&&a!=0&&r<25)return 0;
        return (twice&&a==1)||(a!=2&&r>70)?2:1;
    case BEAR:return !t?0:a==1?2:1;
    case ROMEO:return !t?0:a==1?2:(e->difficulty>=17&&a==2&&!twice)?2:1;
    case BRONZE_ORB:return !e->netUsed&&r<70?2:(a==0&&twice)||(r<45&&a!=1)?1:0;
    default:return 0;
    }
}
static int gremlin(Battle*b){
    return (int[]){14,14,15,15,17,17,16,WIZARD}[ai(b,8)];
}
static void city_spawn(Battle*b,int group){
    switch(group){
    case 1:spawn(b,SPHERE);break;
    case 2:spawn(b,CHOSEN);break;
    case 3:spawn(b,PARASITE);break;
    case 4:for(int i=0;i<3;i++)spawn(b,BYRD);break;
    case 5:spawn(b,11);spawn(b,MUGGER);break;
    case 6:spawn(b,BYRD);spawn(b,CHOSEN);break;
    case 7:spawn(b,8);spawn(b,SPHERE);break;
    case 8:spawn(b,SNAKE_PLANT);break;
    case 9:spawn(b,SNECKO);break;
    case 10:spawn(b,MYSTIC);spawn(b,CENTURION);break;
    case 11:spawn(b,2);spawn(b,CHOSEN);break;
    case 12:for(int i=0;i<3;i++)spawn(b,2);break;
    case 13:spawn(b,10);spawn(b,PARASITE);break;
    case 14:spawn(b,gremlin(b));spawn(b,gremlin(b));spawn(b,GREMLIN_LEADER);break;
    case 15:spawn(b,6);spawn(b,TASKMASTER);spawn(b,7);break;
    case 16:spawn(b,STAB_BOOK);break;
    case 17:spawn(b,POINTY);spawn(b,ROMEO);spawn(b,BEAR);break;
    }
}
static void summon_pair(Battle*b,Enemy*leader,int kind){
    while(companions(b,leader)<2){
        int i=0;
        while(i<b->eN&&b->e[i].alive)i++;
        if(i>=MAX_ENEMIES)break;
        init_enemy(b,b->e+i,kind?kind:gremlin(b),0);
        b->e[i].newborn=true;b->restore[i]=0;
        if(i==b->eN)b->eN++;
    }
}
static void city_special(Battle*b,Enemy*e,int a,int lost){
    Fighter*p=&b->p;int k=e->kind;
    switch(k){
    case BYRD:if(a==5)e->wings=e->difficulty>=17?4:3;break;
    case CHOSEN:
        if(a==1)debuff(p,&b->hex,1);
        if(a==2)debuff(p,&p->vuln,2);
        if(a==3)e->f.str+=3;
        break;
    case SPHERE:
        if(a==1&&!HAS(Turnip))debuff(p,&p->frail,5);
        if(a==3)gain_block(&e->f,15);
        break;
    case PARASITE:
        if(a==1){e->f.hp+=lost;if(e->f.hp>e->f.maxhp)e->f.hp=e->f.maxhp;}
        if(a==2&&!HAS(Turnip))debuff(p,&p->frail,2);
        gain_block(&e->f,e->armor);break;
    case MYSTIC:if(!a&&!HAS(Turnip))debuff(p,&p->frail,2);break;
    case SNAKE_PLANT:if(a&&!HAS(Ginger))debuff(p,&p->weak,2);break;
    case SNECKO:
        if(!a&&!b->confused)debuff(p,&b->confused,1);
        if(a==2){
            if(e->difficulty>=17&&!HAS(Ginger))debuff(p,&p->weak,2);
            debuff(p,&p->vuln,2);
        }
        break;
    case STAB_BOOK:if((!a||e->difficulty>=18)&&e->guard<99)e->guard++;break;
    case TASKMASTER:
        status(b,C_WOUND,e->difficulty>=18?3:e->difficulty>=3?2:1);
        if(e->difficulty>=18)e->f.str++;
        break;
    case GREMLIN_LEADER:if(a==2)summon_pair(b,e,0);break;
    case CHAMP:
        if(a==1){debuff(p,&p->vuln,2);if(!HAS(Turnip))debuff(p,&p->frail,2);}
        if(a==2){e->guard++;e->metal+=e->difficulty>=19?7:e->difficulty>=9?6:5;}
        if(a==4)debuff(p,&p->vuln,2);
        if(a==5){e->poison=e->corpse=e->choke=e->f.weak=e->f.vuln=0;if(e->f.str<0)e->f.str=0;e->f.str+=enemy_intent(e).val;}
        break;
    case AUTOMATON:
        if(!a)summon_pair(b,e,BRONZE_ORB);
        if(a==2)gain_block(&e->f,9);
        break;
    case COLLECTOR:
        if(!a)summon_pair(b,e,TORCH);
        if(a==2)gain_block(&e->f,e->difficulty>=19?23:e->difficulty>=9?18:15);
        if(a==3){int n=e->difficulty>=19?5:3;debuff(p,&p->vuln,n);if(!HAS(Turnip))debuff(p,&p->frail,n);}
        break;
    case BRONZE_ORB:
        if(a==2){
            e->netUsed=1;
            if(b->drawN){
                int j=0;
                for(int i=1;i<b->drawN;i++)if(card_def(DRAW_OF(b)[i])->rarity>card_def(DRAW_OF(b)[j])->rarity)j=i;
                e->prison=DRAW_OF(b)[j]+1;
                memmove(DRAW_OF(b)+j,DRAW_OF(b)+j+1,(--b->drawN-j)*sizeof(int));
            }
        }
        break;
    case BEAR:if(a==1)gain_block(&e->f,9);break;
    case ROMEO:if(a==1&&!HAS(Ginger))debuff(p,&p->weak,e->difficulty>=17?3:2);break;
    }
}
