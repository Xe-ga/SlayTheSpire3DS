// Called by the same battle queue as powers, potions and automatic plays.
static void finish_card_play(Battle*b);
static int created(Battle*b,int id){return b->master?upgraded(id):id;}
static void materialize(Battle*b,int id,int count){
    while(count-->0&&capacity(b)>0)add_hand(b,created(b,id));
}
static void recall_all(Battle*b,int key){
    for(int i=b->discN-1;i>=0&&b->handN<MAX_HAND;i--)
        if(BASE(DISC_OF(b)[i])==key)add_hand(b,pop(DISC_OF(b),&b->discN,i));
}
static void stance(Battle*b,int next){
    if(b->stance==next)return;
    if(b->stance==CALM)b->energy+=2+PROC(VioletLotus);
    b->stance=next;b->stanceSerial++;
    if(next==DIVINITY)b->energy+=3;
    player_block(b,b->fortress);
    recall_all(b,W_FLURRY_OF_BLOWS);
    if(next==WRATH)draw_cards(b,b->rushdown);
}
static void mantra(Battle*b,int amount){
    b->mantraTotal+=amount;b->mantra+=amount;
    while(b->mantra>=10){b->mantra-=10;stance(b,DIVINITY);}
}
static bool retained(int id){
    switch(BASE(id)){
    case W_BLASPHEMY:case W_WORSHIP:return LEVEL(id)>0;
    case W_CRESCENDO:case W_TRANQUILITY:case W_PERSEVERANCE:case W_PROTECT:
    case W_WINDMILL_STRIKE:case W_SANDS_OF_TIME:case W_FLYING_SLEEVES:
    case W_SMITE:case W_SAFETY:case W_MIRACLE:case W_INSIGHT:case W_THROUGH_VIOLENCE:return true;
    default:return false;
    }
}
static int on_retain(Battle*b,int id){
    id&=~RESET_TURN;
    int key=BASE(id),discount=b->establish+(key==W_SANDS_OF_TIME);
    if((key==W_PERSEVERANCE||key==W_WINDMILL_STRIKE)&&((id>>18)&255)<255)id+=RAMP_STEP;
    int cost=(id&PERM_COST)?(id>>28)-1:card_def(id)->cost;
    if(discount&&cost>0)id=set_cost(id,cost>discount?cost-discount:0);
    return id;
}
static void scry_options(Battle*b){
    b->optionN=b->scryN;
    for(int i=0;i<b->optionN;i++)OPTIONS_OF(b)[i]=b->drawN-1-i;
    b->pick=b->optionN?PICK_SCRY:PICK_NONE;
}
static void scry(Battle*b,int count,int draw){
    count+=2*PROC(GoldenEye);
    b->scryN=count<b->drawN?count:b->drawN;b->scryDraw=draw;
    scry_options(b);
    if(!b->pick)after_scry(b);
}
void watcher_shuffle(Battle*b){
    if(PROC(Melange))b->scryPending++;
}
void after_scry(Battle*b){
    int n=b->scryDraw,start=b->scryStart;
    b->scryDraw=b->scryStart=b->scryN=0;
    recall_all(b,W_WEAVE);player_block(b,b->nirvana);
    if(b->scryHit){
        player_block(b,b->scryBlock);
        int t=b->activeTarget;
        if(targetable(b->e+t))card_hit_enemy(b,t,b->scryHit-1);
        b->scryHit=0;
        finish_card_play(b);
    }
    if(start)watcher_resume_draw(b,n);else draw_cards(b,n);
}
void watcher_start(Battle*b){
    if(b->stance==DIVINITY)stance(b,STANCE_NONE);
    if(b->blasphemy){
        b->blasphemy=0;
        int saved=b->p.block;b->p.block=0;take_card_damage(b,W_BLASPHEMY,99999);b->p.block=saved;
    }
    if(b->turn==1&&PROC(TeardropLocket))stance(b,CALM);
    b->devaGain+=b->deva;b->energy+=b->devaGain-b->fasting;
    if(b->energy<0)b->energy=0;
    mantra(b,b->devotion+PROC(Damaru));
    if(b->fury){stance(b,WRATH);b->nextDraw+=b->fury;b->fury=0;}
}
void watcher_open(Battle*b){
    if(b->turn==1){
        if(PROC(PureWater))materialize(b,W_MIRACLE,1);
        if(PROC(HolyWater))materialize(b,W_MIRACLE,3);
    }
    if(b->collect){materialize(b,W_MIRACLE+UPGRADE,1);b->collect--;}
    materialize(b,W_SMITE,b->hymn);
}
void watcher_scry_start(Battle*b,int extra){
    b->replay=true;b->active=C_DEFEND;b->scryStart=1;
    scry(b,b->foresee,extra);
}
static void marked_damage(Battle*b,int i,int n){
    Enemy*e=b->e+i;
    int saved=e->f.block,hp=e->f.hp;e->f.block=0;raw_enemy(b,i,n);e->f.block+=saved;
    if(b->hitCount<40){
        int j=b->hitCount++;b->hitCard[j]=BASE(b->active);
        b->hitTarget[j]=i;b->hitDamage[j]=hp-e->f.hp;
    }
}
static void foreign_choice(Battle*b,bool free){
    int candidates[CARD_TOTAL],n=0;
    for(int i=0;i<W_ALPHA;i++)if((i<C_WOUND||(i>=G_A_THOUSAND_CUTS&&i<G_SHIV)||(i>=D_AGGREGATE&&i<S_RITUAL_DAGGER))
        &&CARDS[i].rarity<R_STARTER&&CARDS[i].type==T_ATTACK&&pool_card(b->run,i))candidates[n++]=i;
    b->pick=PICK_FOREIGN;b->optionN=3;
    for(int i=0;i<3;i++){
        int j=rand()%n;OPTIONS_OF(b)[i]=candidates[j]|(free?FREE_TURN:0);
        candidates[j]=candidates[--n];
    }
}
static void meditate_done(Battle*b){stance(b,CALM);b->ending=2;}
static void queue_auto(Battle*b,int id,int t,int x,bool replay);
