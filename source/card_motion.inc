// Notifications are emitted only after the pile mutation. Never consume gameplay RNG.
typedef struct { int card,to,age,life,lane,source; } CardArc;
static CardArc arcs[12];
typedef struct {int id,age,span; float x,y,tilt;} PileFlight;
static PileFlight deals[MAX_HAND],tosses[MAX_HAND];
static void pile_flight(int id,int to){
    int slot=(to>=TO_TOSS?to-TO_TOSS:to-TO_DEAL);
    if((unsigned)slot>=MAX_HAND)return;
    PileFlight *flights=to>=TO_TOSS?tosses:deals;
    int delay=0,available=-1;
    for(int i=0;i<MAX_HAND;i++){
        if(!flights[i].span){if(available<0)available=i;}
        else if(flights[i].age<=0)delay++;
    }
    if(to>=TO_TOSS){
        // toss() just removed this slot. Keep pending deals attached to their
        // cards when a discard choice shifts everything to the left.
        memmove(deals+slot,deals+slot+1,(MAX_HAND-slot-1)*sizeof *deals);
        deals[MAX_HAND-1].span=0;
        if(available<0)return;
        flights[available]=(PileFlight){id,-delay*duration(3),duration(23),
            clamp(handX[slot],36,284),clamp(handY[slot],82,160),handTilt[slot]};
    }else deals[slot]=(PileFlight){id,-delay*duration(4),duration(22),15,78,-.48f};
}
// A deal waits for the hand to become visible, e.g. after the orb phase.
static bool deal_pose(int i,float x,float y,float tilt,float scale){
    PileFlight *d=deals+i;
    if(!d->span)return false;
    if(!cardMotion||BASE(d->id)!=BASE(bt.hand[i])||(i==sel&&drag_live())){
        d->span=0;return false;
    }
    float t=clamp((float)d->age/d->span,0,1),q=ease01(t);
    handX[i]=d->x+q*(x-d->x);handY[i]=d->y+q*(y-d->y)-24*sinf(t*3.14159f);
    handTilt[i]=d->tilt+(tilt-d->tilt)*q;
    handScale[i]=.22f+(scale-.22f)*q;
    if(++d->age>=d->span)d->span=0;
    return true;
}
static void show_discards(void){
    if(!cardMotion)return;
    bool marker=enemyPhase||bt.pick;
    for(int i=0;i<MAX_HAND;i++){
        PileFlight a=tosses[i];
        if(!a.span||a.age<0)continue;
        if(marker){art(DISCARD,34,67,22,22);marker=false;}
        float t=(float)a.age/a.span,q=ease01(t);
        float x=a.x+(45-a.x)*q,y=a.y+(78-a.y)*q-31*sinf(t*3.14159f);
        float w=60-44*q,h=84-62*q;
        draw_face(a.id,card_def(a.id)->cost,x-w*.5f,y-h*.5f,w,h,a.tilt-.58f*q,clamp(5*(1-t),0,1));
    }
}
static void move_card(int id,int to){
    if(!cardMotion)return;
    if(to>=TO_DEAL){pile_flight(id,to);return;}
    int n=0,freeIndex=-1;
    for(int i=0;i<12;i++){
        if(!arcs[i].life){if(freeIndex<0)freeIndex=i;}
        else if(arcs[i].to==to&&arcs[i].age<duration(12))n++;
    }
    if(freeIndex<0)return;
    int actor=enemyPhase>=WINDUP&&enemyPhase<=RECOVER?enemyIndex:-1;
    int lane=n?(n%2?1:-1)*((n+1)/2):0;
    int delay=n*5+(to==TO_EXHAUST&&actor<0&&!enemyPhase?12:0);
    arcs[freeIndex]=(CardArc){id,to,-duration(delay),duration(to==TO_EXHAUST?45:to==TO_HAND?42:49),lane,actor};
    if(!delay)sound(to==TO_EXHAUST?S_EXHAUST:S_OBTAIN);
}
static void tick_cards(void){
    for(int i=0;i<MAX_HAND;i++){
        PileFlight *f=tosses+i;
        if(f->span&&(!cardMotion||++f->age>=f->span))f->span=0;
        if(i>=bt.handN)deals[i].span=0;
    }
    for(int i=0;i<12;i++){
        CardArc *a=arcs+i;
        if(!a->life)continue;
        if(!cardMotion||++a->age>=a->life)a->life=0;
        else if(!a->age)sound(a->to==TO_EXHAUST?S_EXHAUST:S_OBTAIN);
    }
}
static void show_cards(void){
    if(!cardMotion)return;
    for(int i=0;i<12;i++){
        CardArc a=arcs[i];if(!a.life||a.age<0)continue;
        float q=a.age/(float)a.life;
        float cx=197+clamp(a.lane,-2,2)*58,cy=117+abs(a.lane)*5;
        float glow=softFx?.36f:.79f;
        if(a.to==TO_EXHAUST){
            float burn=clamp((q-.2f)*1.4f,0,1);
            float w=54-16*burn,h=76-29*burn;
            draw_face(a.card,card_def(a.card)->cost,cx-w/2,cy-h/2-18*burn,w,h,burn*.13f,clamp((1-burn)*1.32f,0,1));
            for(int j=0;j<14;j++){
                float t=(q-(j%7)*.042f)*1.48f;
                if(t<=0||t>=1)continue;
                float x=cx+(j*31%49-24)*(1+t*.5f),y=cy+35-j*4-73*t;
                float s=8+7*sinf(t*3.14f),f=sinf(t*3.14f)*glow;
                paint(j%2?FX_exhaust_wavy:FX_exhaust_bigBlur,x-s,y-s,2*s,2*s,t*.8f,0x241128,f);
                paint(FX_glowSpark,x-4,y-5,8,11,t,0xffb438,f);
            }
        }else{
            float t=clamp(q/.26f,0,1),fly=clamp((q-.47f)/.53f,0,1);
            float x=a.source>=0&&a.source<bt.eN?foe_x(a.source):cx;
            x+=(cx-x)*(1-powf(1-t,3));
            float dest=a.to==TO_DISCARD?85:a.to==TO_DRAW?55:200;
            float y=cy+(1-t)*21+fly*fly*165-22*sinf(fly*3.14f);
            x+=(dest-x)*fly;
            float size=(.37f+.63f*t)*(1-.72f*fly*fly);
            u32 tint=a.to==TO_HAND?0x6dfaff:0xe1baff;
            paint(GLOW,x-54*size,y-65*size,108*size,130*size,0,tint,glow*(1-fly));
            draw_face(a.card,card_cost(&bt,a.card),x-27*size,y-38*size,54*size,76*size,fly*.42f,t);
        }
    }
}
