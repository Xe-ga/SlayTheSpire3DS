// Active slots are packed in evoke order. Dark keeps its charge when recycled.
void add_slots(Battle*b,int amount){
    b->slots+=amount;
    if(b->slots>10)b->slots=10;
    if(b->slots<0)b->slots=0;
    if(b->orbN>b->slots)b->orbN=b->slots;
}
int orb_value(const Battle*b,Orb o,bool evoke){
    if(o.kind==O_PLASMA)return evoke?2:1;
    if(o.kind==O_DARK&&evoke)return o.charge;
    if(!o.kind)return 0;
    int n=b->focus+(o.kind==O_DARK?6:o.kind==O_FROST?(evoke?5:2):(evoke?8:3));
    return n>0?n:0;
}
static void orb_hit(Battle*b,int i,int amount){
    if(i<0||!targetable(b->e+i))return;
    if(b->e[i].lockOn)amount=amount*3/2;
    int hp=b->e[i].f.hp;
    raw_enemy(b,i,amount);
    b->orbLoss[i]=hp-b->e[i].f.hp;
    b->orbTargets|=1u<<i;
}
static void activate(Battle*b,Orb*o,bool evoke){
    int n=orb_value(b,*o,evoke),t=-1;
    b->orbSerial++;b->orbKind=o->kind;b->orbEvoke=evoke;b->orbTargets=0;b->orbValue=n;
    b->orbSlot=evoke?0:(int)(o-b->orbs);
    switch(o->kind){
    case O_LIGHTNING:
        if(b->electro){for(int i=0;i<b->eN;i++)orb_hit(b,i,n);}
        else orb_hit(b,random_enemy(b),n);
        break;
    case O_DARK:
        if(!evoke){o->charge+=n;break;}
        for(int i=0;i<b->eN;i++)if(targetable(b->e+i)&&(t<0||b->e[i].f.hp<b->e[t].f.hp))t=i;
        orb_hit(b,t,n);break;
    case O_FROST:player_block(b,n);break;
    case O_PLASMA:b->energy+=n;break;
    }
}
static void evoke_first(Battle*b,int times){
    if(!b->orbN||times<=0)return;
    Orb o=b->orbs[0];
    memmove(b->orbs,b->orbs+1,(--b->orbN)*sizeof o);
    for(int i=0;i<times&&!battle_result(b);i++)activate(b,&o,true);
}
void channel(Battle*b,int kind){
    if(!b->slots)return;
    b->channelSerial++;b->channelKind=kind;
    if(b->orbN==b->slots)evoke_first(b,1);
    b->orbs[b->orbN++]=(Orb){kind,kind==O_DARK?6:0};
    b->lightning+=kind==O_LIGHTNING;b->frost+=kind==O_FROST;
}
void channel_many(Battle*b,int kind,int count){
    if(!b->slots||count<=0)return;
    if(b->paced){
        b->channelNext=kind;b->channelLeft+=count;
    }else while(count-->0&&!battle_result(b))channel(b,kind);
}
bool pulse_next(Battle*b){
    if(!battle_result(b)){
        if(b->channelLeft){b->channelLeft--;channel(b,b->channelNext);return true;}
        for(int j=0;j<b->orbN;j++)if(b->orbRepeats[j]>0){
            b->orbRepeats[j]--;activate(b,b->orbs+j,false);return true;
        }
    }
    b->channelLeft=0;
    memset(b->orbRepeats,0,sizeof b->orbRepeats);
    return false;
}
static void plan_pulse(Battle*b,int slot,int times,int phase){
    if(times<=0)return;
    if(b->paced){
        b->orbRepeats[slot]+=times;
        b->orbPhase=phase;
    }else while(times-->0&&!battle_result(b))activate(b,b->orbs+slot,false);
}
void orb_start(Battle*b){
    b->echoUsed=b->rebound=b->amplify=0;
    if(HAS(Inserter)&&++b->run->count[I_Inserter]>=2){
        PROC(Inserter);b->run->count[I_Inserter]=0;add_slots(b,1);
    }
    for(int j=0;j<b->orbN;j++){
        Orb*o=b->orbs+j;
        if(o->kind==O_PLASMA)plan_pulse(b,j,1+(!j&&PROC(GoldPlatedCables)),ORB_START);
        int repeats=!j?b->loop:0;
        if(b->chip&&PROC(EmotionChip))repeats+=1+(!j&&PROC(GoldPlatedCables));
        plan_pulse(b,j,repeats,ORB_START);
    }
    b->chip=0;
    if(!b->orbPhase)b->focus-=b->bias;
}
void orb_end(Battle*b){
    if(b->orbN<b->slots&&PROC(FrozenCore))channel(b,O_FROST);
    for(int j=0;j<b->orbN&&!battle_result(b);j++){
        if(b->orbs[j].kind==O_PLASMA)continue;
        plan_pulse(b,j,1+(!j&&PROC(GoldPlatedCables)),ORB_END);
    }
}
static void generate_blue(Battle*b,bool power,int count,bool free){
    int pool[75],n=0;
    for(int i=D_AGGREGATE;i<S_RITUAL_DAGGER;i++)
        if(pool_card(b->run,i))if(power?(CARDS[i].type==T_POWER&&i!=D_SELF_REPAIR):CARDS[i].rarity==R_COMMON)pool[n++]=i;
    while(count-->0&&capacity(b)>0)add_hand(b,pool[rand()%n]|(free?FREE_TURN:0));
}
