// Simulation can replace a slot (split, summon) or clear alive before the next draw.
// Keep the outgoing pose and its screen anchor independent of targeting and turn order.
typedef struct {int kind,key,x,w,h;bool alive;} FoePose;
typedef struct {FoePose from;int death,change,guard,cry;bool split,parent;} FoeMotion;
static FoeMotion motion[MAX_ENEMIES];
static void enemy_size(const Enemy*,int*,int*);
static int form_key(const Enemy *e){
    int k=e->kind;
    return ((k==AWAKENED&&e->phase<2)||(k==GIANT&&e->turns>=4)||
        (k==9&&e->move==3)||(k==4&&e->move>=4)||
        ((k==1||k==GREEN_LOUSE)&&!e->curl&&e->f.block))?3:0;
}
static FoePose foe_pose(int i){
    const Enemy *e=bt.e+i;
    FoePose f={.kind=e->kind==BYRD&&!e->wings?BYRD_DOWN:e->kind,
               .key=form_key(e),.x=foe_x(i),.alive=e->alive};
    enemy_size(e,&f.w,&f.h);
    return f;
}
static bool regrowing(const Enemy*e){
    return e->kind==DARKLING&&!e->alive&&(e->move==3||e->move==4)&&battle_result(&bt)==0;
}
static void tick_foes(void){
    if(awakened_room()&&bt.e[2].phase==2){
        if(bt.e[2].alive){
            wingAge++;
            float desired=bt.e[1].alive?181.f:218.f;
            wingWidth+=(desired-wingWidth)*.086f;
        }
    }else{wingAge=0;wingWidth=162;}
    for(int i=0;i<MAX_ENEMIES;i++){
        FoeMotion *m=motion+i;
        if(m->death)--m->death;
        if(m->change)--m->change;
        if(m->guard)--m->guard;
        if(m->cry)--m->cry;
    }
}
static void observe_foes(const FoePose *before,int count,const int *hp){
    bool linkBroken=false;
    if(battle_result(&bt)==1)for(int i=0;i<count;i++)
        if(before[i].kind==DARKLING&&before[i].alive)linkBroken=true;
    for(int i=0;i<bt.eN;i++){
        Enemy *e=bt.e+i;
        FoeMotion *m=motion+i;
        FoePose old=before[i];
        if(awakening(e)&&hp[i+1]>0)m->cry=duration(69);
        if(!e->alive){
            if(regrowing(e))*m=(FoeMotion){0};
            else if(old.alive||(e->kind==DARKLING&&linkBroken))
                *m=(FoeMotion){.death=duration(44)};
            continue;
        }
        if(!old.alive&&e->kind==DARKLING){*m=(FoeMotion){0};continue;}
        if(i>=count&&m->split&&m->change)continue;
        FoePose now=foe_pose(i);
        if(old.alive&&old.kind!=now.kind&&e->newborn&&bt.eN>count&&i<count){
            *m=(FoeMotion){.from=old,.split=true,.parent=true,.change=duration(34)};
            motion[bt.eN-1]=*m;
            motion[bt.eN-1].parent=false;
        }else if(!old.alive||old.kind!=now.kind||old.key!=now.key){
            *m=(FoeMotion){.from=old,.change=duration(27)};
        }
        if(now.kind==4&&old.alive&&!old.key&&e->f.hp<hp[i+1])m->guard=duration(59);
    }
}
