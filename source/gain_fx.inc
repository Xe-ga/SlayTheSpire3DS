// Compare the inventory around one simulation step, including compound rewards.
typedef struct {int hp,gold,n,ids[MAX_RELICS],pot[5],deckN,*deck,handN,hand[MAX_HAND];} GainBefore;
enum {GAIN_COIN=1,GAIN_ITEM,GAIN_BOTTLE};
typedef struct {int kind,id,slot,age,len;float x,y;} Gain;
static Gain gains[16];
static int gainSpent;
static bool gainPaused;
static int hpFlash,hpDuration;
static unsigned hpTint;
static int header_hp(void){return st==ST_BATTLE?bt.p.hp:run.hp;}
static struct {int id[3],n,age,len;bool battle;} upgradeFx;
static void show_upgrade(int id){
    if(upgradeFx.n<3)upgradeFx.id[upgradeFx.n]=id;
    upgradeFx.n++;
}
static void track_upgrade(const GainBefore *b,State prev){
    if(!cardMotion||prev==ST_TITLE||st==ST_TITLE||st==ST_OVER){upgradeFx.n=0;return;}
    if(upgradeFx.n&&((!gainPaused&&++upgradeFx.age>=upgradeFx.len)||upgradeFx.battle!=(st==ST_BATTLE)))upgradeFx.n=0;
    if(upgradeFx.n&&!upgradeFx.battle&&!gainPaused){
        // The bundled upgrade cue contains all three hammer strikes.
        if(upgradeFx.age==duration(25))sound(S_UPGRADE);
    }
    int old=upgradeFx.n;
    upgradeFx.n=0;
    if(b->deckN==run.deckN)for(int i=0;i<b->deckN;i++){
        int id=b->deck[i];
        if(id!=DECK_OF(&run)[i]&&upgraded(id)==DECK_OF(&run)[i])show_upgrade(id);
    }
    if(prev==ST_BATTLE&&st==ST_BATTLE&&b->handN>=bt.handN){
        // Match unchanged duplicates first, even if the played card left the hand.
        bool used[MAX_HAND]={0},same[MAX_HAND]={0};
        for(int i=0;i<bt.handN;i++)for(int j=0;j<b->handN;j++)
            if(!used[j]&&b->hand[j]==bt.hand[i]){same[i]=used[j]=true;break;}
        for(int i=0;i<bt.handN;i++)if(!same[i]&&LEVEL(bt.hand[i]))
            for(int j=0;j<b->handN;j++)if(!used[j]&&upgraded(b->hand[j])==bt.hand[i]){
                used[j]=true;show_upgrade(b->hand[j]);break;
            }
    }
    if(!upgradeFx.n){upgradeFx.n=old;return;}
    upgradeFx.age=0;upgradeFx.battle=st==ST_BATTLE;
    upgradeFx.len=upgradeFx.battle?duration(46):duration(55)+68;
}
static void gain_before(GainBefore *b){
    b->deckN=cardMotion?run.deckN:0;
    b->handN=cardMotion&&st==ST_BATTLE?bt.handN:0;
    static int *snapshot;
    static int space;
    if(b->deckN>space){
        int *p=realloc(snapshot,sizeof(int)*b->deckN);
        if(p){snapshot=p;space=b->deckN;}else b->deckN=0;
    }
    b->deck=snapshot;
    if(b->deckN)memcpy(b->deck,DECK_OF(&run),sizeof(int)*b->deckN);
    memcpy(b->hand,bt.hand,sizeof(int)*b->handN);
    gainSpent=0;b->hp=header_hp();
    b->gold=run.gold;b->n=run.relicN;
    memcpy(b->ids,run.relics,b->n*sizeof(int));
    for(int i=0;i<5;i++)b->pot[i]=i<slots(&run)?*potion_slot(i):0;
}
static void emit_gain(int kind,int id,int index,int delay,State from){
    for(unsigned j=0;j<16;j++)if(!gains[j].kind){
        float x=from==ST_REWARD?65:kind==GAIN_COIN?158:kind==GAIN_ITEM?205:254;
        gains[j]=(Gain){kind,id,index,-delay,duration(40),x,from==ST_REWARD?148:183};
        break;
    }
}
static void gain_after(const GainBefore *b,State prev){
    track_upgrade(b,prev);
    if(prev==ST_TITLE||st==ST_TITLE)hpFlash=0;
    else if(header_hp()!=b->hp){
        hpFlash=hpDuration=duration(32);
        hpTint=header_hp()<b->hp?0xff554c:0x74ff87;
    }else if(!gainPaused&&hpFlash)hpFlash--;
    if(prev==ST_TITLE||st==ST_TITLE||st==ST_OVER||!cardMotion){
        memset(gains,0,sizeof gains);return;
    }
    for(int i=0;i<16;i++){
        Gain *g=gains+i;
        if(!g->kind)continue;
        if(!gainPaused&&++g->age>=g->len+duration(10))g->kind=0;
        if(g->kind==GAIN_BOTTLE&&(g->slot>=slots(&run)||*potion_slot(g->slot)!=g->id))g->kind=0;
        if(g->kind==GAIN_ITEM){
            int k=0;
            while(k<run.relicN&&run.relics[k]!=g->id)k++;
            if(k==run.relicN)g->kind=0;
            else g->slot=k;
        }
    }
    int gold=run.gold-b->gold+gainSpent,delay=0;
    if(gold>0){emit_gain(GAIN_COIN,gold,0,delay,prev);delay+=duration(5);}
    for(int i=0;i<run.relicN;i++){
        int k=0;
        while(k<b->n&&b->ids[k]!=run.relics[i])k++;
        if(k==b->n){emit_gain(GAIN_ITEM,run.relics[i],i,delay,prev);delay+=duration(5);}
    }
    for(int i=0;i<slots(&run);i++)if(*potion_slot(i)&&b->pot[i]!=*potion_slot(i)){
        emit_gain(GAIN_BOTTLE,*potion_slot(i),i,delay,prev);delay+=duration(5);
    }
}
static bool arriving(int kind,int index){
    for(int i=0;i<16;i++)if(gains[i].kind==kind&&gains[i].slot==index&&gains[i].age<gains[i].len)return true;
    return false;
}
static int shown_gold(void){
    int value=run.gold;
    for(int i=0;i<16;i++){
        Gain g=gains[i];
        if(g.kind==GAIN_COIN)value-=(int)(g.id*clamp((1-g.age/(float)g.len)*2,0,1)+.5f);
    }
    return value>0?value:0;
}
static void draw_gains(void){
    for(int i=0;i<16;i++){
        Gain g=gains[i];
        if(!g.kind||g.age<0)continue;
        int coin=g.kind==GAIN_COIN,item=g.kind==GAIN_ITEM;
        int w=slots(&run)>3?16:21;
        float tx=coin?97:item?14+23*clamp(g.slot,0,16):144+(g.slot+.5f)*w,ty=item?35:12;
        float t=g.age/(float)g.len;
        unsigned tint=coin?0xffcf55:item?0xffe3a8:0x98edff;
        if(t>=1){
            float f=1-(g.age-g.len)/(float)duration(10);
            paint(GLOW,tx-20,ty-20,40,40,0,tint,.7f*f);
            if(!softFx)paint(FX_glowSpark2,tx-10,ty-10,20,20,0,tint,f);
            continue;
        }
        int n=coin&&!softFx?4:1;
        for(int j=0;j<n;j++){
            float u=clamp((t*1.3f-j*.1f)/(n==1?1.3f:1.f),0,1);
            if(j&&u<=0)continue;
            float p=u*u*(3-2*u),arc=4*p*(1-p);
            float x=g.x+(tx-g.x)*p+arc*(coin?18-j*12:item?-29:29);
            float y=g.y+(ty-g.y)*p-arc*20;
            float d=coin?14:36+((item?21:w)-36)*p;
            int img=coin?(j%2?FX_copperCoin2:FX_copperCoin):item?relic_art(g.id):bottle_art(g.id);
            if(item)scene_depth(-1.15f*arc);
            if(!softFx&&!j)paint(GLOW,x-d,y-d,2*d,2*d,0,tint,.52f);
            paint(img,x-d*.5f,y-d*.5f,d,d,arc*(coin?.6f:-.22f),0xffffff,1);
            if(item)scene_depth(0);
        }
        if(coin&&t<.63f)center(g.x,g.y+8-30*t,14,AMBER,"+%d",g.id);
    }
}
