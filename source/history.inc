// Store only finished runs. The clock and menu navigation never change the seed.
enum { HISTORY_LIMIT=20 };
typedef struct {unsigned seed;int floor,win,deck,relics,gold,ascension;} RunResult;
typedef struct {unsigned total,wins,hearts;RunResult rows[HISTORY_LIMIT];unsigned plays[3],points[3],level[3],daily,blessings;} OldJournal;
typedef struct {
    unsigned score,seconds,day,mods;
    uint8_t hero,mode,kills,elites,bosses,perfects,keys,known;
    unsigned deck[DECK_INLINE];
    uint8_t relics[MAX_RELICS];
} RunDetails;
typedef struct {unsigned completed,wins,hearts,high,streak,longest,seconds,foes;} HeroStats;
typedef struct {unsigned day,best,attempts,wins,ranked,practice;} DailyScore;
enum { BADGE_COUNT=12, DAILY_RECORDS=14 };
static unsigned newBadges;
typedef struct {
    unsigned total,wins,hearts;RunResult rows[HISTORY_LIMIT];
    unsigned plays[4],points[4],level[4],daily,blessings;
    uint8_t seenCards[(CARD_TOTAL+7)/8],seenRelics[(I_OldLocket+7)/8],seenPotions[(P_Tonic+7)/8];
    RunDetails details[HISTORY_LIMIT];
    HeroStats stats[4];
    DailyScore scores[DAILY_RECORDS];
    unsigned badges;
    unsigned highMods[HISTORY_LIMIT];
} Journal;
enum { JOURNAL_V4_BYTES=offsetof(Journal,details) };
static Journal journal;
// Keep the original header and extended decks byte-for-byte compatible.
// Append one tagged section only after the fifth hero has been used.
typedef struct {
    uint32_t tag;
    unsigned points,level,plays;
    HeroStats stats;
    uint8_t cards[(S5_N+7)/8],items[(I_END-I_OldLocket+7)/8],potions[(P_END-P_Tonic+7)/8];
} HermitProgress;
enum { HERM_HISTORY=0x31504d48u };
_Static_assert(sizeof(HermitProgress)%4==0,"aligned history tail");
static HermitProgress hermit;
static HeroStats *hero_stats(int h){return h==4?&hermit.stats:&journal.stats[h];}
static unsigned hero_points(int h){return h==4?hermit.points:journal.points[h];}
static unsigned hero_level(int h){return h==4?hermit.level:journal.level[h];}
static bool historyError;
static int *longDecks[HISTORY_LIMIT];
static RuleMask history_rules(int i){
    return journal.details[i].mods|((RuleMask)journal.highMods[i]<<32);
}
static int history_card(int i,int j){
    return longDecks[i]?longDecks[i][j]:(int)journal.details[i].deck[j];
}
#ifndef UI_TEST
static void read_history(void){
    RunStream stream={.history=true};ps_io io=run_io(&stream);ps_info info={0};
    static Journal data;memset(&data,0,sizeof data);
    void *payload;
    ps_status status=read_payload_growing(&io,&data,sizeof data,&info,&payload);
    size_t extra=payload?(info.bytes-sizeof data)/sizeof(int):0;
    int *cards=payload?(int*)((char*)payload+sizeof data):NULL;
    for(int i=0;i<HISTORY_LIMIT;i++){
        free(longDecks[i]);longDecks[i]=NULL;
        if(status!=PS_OK||info.schema!=6||!data.details[i].known||data.rows[i].deck<=DECK_INLINE)continue;
        size_t n=data.rows[i].deck;
        if(n>extra||!(longDecks[i]=malloc(n*sizeof(int)))){status=PS_CORRUPT;break;}
        memcpy(longDecks[i],cards,n*sizeof(int));cards+=n;extra-=n;
    }
    HermitProgress fifth={0};
    if(status==PS_OK&&extra==sizeof fifth/sizeof(int)){
        memcpy(&fifth,cards,sizeof fifth);
        if(fifth.tag!=HERM_HISTORY||fifth.level>MAX_ASCENSION||
           fifth.stats.wins>fifth.stats.completed||fifth.stats.hearts>fifth.stats.wins)
            status=PS_CORRUPT;
        extra=0;
    }
    free(payload);
    if(extra)status=PS_CORRUPT;
    historyError=run_close(&stream)!=0;
    if(status==PS_EMPTY)return;
    if(status!=PS_OK||data.wins>data.total||data.hearts>data.wins){historyError=true;return;}
    if((info.schema==2&&info.bytes==sizeof(OldJournal))||
       (info.schema==1&&info.bytes==offsetof(OldJournal,blessings))){
        OldJournal old;memcpy(&old,&data,sizeof old);
        memset(data.plays,0,sizeof data - offsetof(Journal,plays));
        memcpy(data.plays,old.plays,sizeof old.plays);
        memcpy(data.points,old.points,sizeof old.points);
        memcpy(data.level,old.level,sizeof old.level);
        data.daily=old.daily;
        data.blessings=info.schema==2?old.blessings:((old.plays[0]?1u:0)|(old.plays[1]?2u:0)|(old.plays[2]?4u:0));
    }else if(info.schema==3&&info.bytes==JOURNAL_V4_BYTES){
        uint8_t *raw=(uint8_t*)&data+offsetof(Journal,seenCards);
        memmove(data.seenPotions,raw+68,6);
        memmove(data.seenRelics,raw+46,22);
        data.seenCards[46]=data.seenRelics[22]=0;
    }else if(!((info.schema==4&&info.bytes==JOURNAL_V4_BYTES)||(info.schema==5&&info.bytes==offsetof(Journal,highMods))||(info.schema==6&&info.bytes>=sizeof data))){historyError=true;return;}
    if(info.schema<5)memset((unsigned char*)&data+JOURNAL_V4_BYTES,0,sizeof data-JOURNAL_V4_BYTES);
    if(data.badges>=(1u<<BADGE_COUNT)){historyError=true;return;}
    for(int i=0;i<HISTORY_LIMIT;i++){
        const RunDetails*d=data.details+i;
        const RunResult*row=data.rows+i;
        if(!d->known)continue;
        if(d->hero>4||(d->hero==4&&!fifth.tag)||d->mode>2||data.highMods[i]>1||row->deck<0||(row->deck>DECK_INLINE&&!longDecks[i])||
            (unsigned)row->relics>MAX_RELICS||(unsigned)row->ascension>MAX_ASCENSION){historyError=true;return;}
        for(int j=0;j<row->deck;j++){
            unsigned id=longDecks[i]?(unsigned)longDecks[i][j]:d->deck[j];
            if(id>131071u||BASE(id)>=(d->hero==4?S5_END:CARD_TOTAL)){historyError=true;return;}
        }
        for(int j=0;j<row->relics;j++)if(d->relics[j]>=(d->hero==4?I_END:I_OldLocket)){historyError=true;return;}
    }
    for(int i=0;i<4;i++)if(data.level[i]>MAX_ASCENSION){historyError=true;return;}
    journal=data;hermit=fifth;
}
#endif
static const unsigned trackSteps[]={0,300,1050,2050,3550,5550};
static unsigned track_rank(unsigned xp){
    unsigned rank=0;
    while(rank<5&&xp>=trackSteps[rank+1])rank++;
    return rank;
}
static int finalPoints,unlockedHero,unlockedLevel,unlockedPack;
static bool hero_open(int id){
#ifdef OPEN_TEST
    return (unsigned)id<4;
#else
    return id==0||(id>0&&id<=2&&journal.plays[id-1]>0)||(id==3&&journal.plays[1]&&(journal.level[0]||journal.level[1]||journal.level[2]));
#endif
}
// The ascension multiplier includes perfect fights, before collection bonuses.
static int run_scores(const Run*r,bool win,int out[6]){
    out[0]=5*floor_number(r);
    out[1]=2*r->foesKilled;
    out[2]=10*(r->eliteUnits?r->eliteUnits:r->eliteWins);
    out[3]=25*r->bossWins*(r->bossWins+1);
    int feats=25*(r->champions+r->combo+r->overkill)+(r->perfects>=3?200:50*r->perfects);
    int base=out[0]+out[1]+out[2]+out[3]+feats;
    out[4]=(base*r->difficulty+10)/20;
    int bonus=0,curses=0;
    bool unique=true,pauper=true;
    unsigned copies[S5_END]={0};
    for(int i=0;i<r->deckN;i++){
        int id=BASE(DECK_OF(r)[i]),rarity=card_def(id)->rarity;
        if(is_curse(id))curses++;
        if(rarity==R_RARE)pauper=false;
        if(rarity==R_STARTER)continue;
        if(++copies[id]==4)bonus+=25;
        if(copies[id]>1)unique=false;
    }
    int gain=r->maxhp-starting_max(hero_id(r),r->difficulty);
    bonus+=gain>=30?50:gain>=15?25:0;
    bonus+=r->deckN>=50?50:r->deckN>=35?25:0;
    bonus+=r->goldEarned>=3000?75:r->goldEarned>=2000?50:r->goldEarned>=1000?25:0;
    bonus+=(r->relicN>=25)*50+(curses>=5)*100+(r->mysteries>=15)*25-has_relic(r,I_SpiritPoop);
    if(win){
        bonus+=100*unique+50*pauper+250*(r->act==4);
        if(r->playMs)bonus+=r->playMs<2701000?50:r->playMs<3601000?25:0;
    }
    out[5]=feats+bonus;
    return base+out[4]+bonus;
}
static void write_history(void){
#ifndef UI_TEST
    if(historyError)return;
    mkdir("sdmc:/3ds",0777);mkdir(RUN_DIR,0777);
    RunStream stream={.history=true};ps_io io=run_io(&stream);
    ps_info info;
    size_t bytes=sizeof journal+(hermit.tag?sizeof hermit:0);
    for(int i=0;i<HISTORY_LIMIT;i++)if(longDecks[i])bytes+=journal.rows[i].deck*sizeof(int);
    void *wire=&journal;
    if(bytes>sizeof journal){
        wire=malloc(bytes);if(!wire){historyError=true;return;}
        memcpy(wire,&journal,sizeof journal);
        int *dst=(int*)((char*)wire+sizeof journal);
        for(int i=0;i<HISTORY_LIMIT;i++)if(longDecks[i]){
            int n=journal.rows[i].deck;memcpy(dst,longDecks[i],n*sizeof *dst);dst+=n;
        }
        if(hermit.tag)memcpy(dst,&hermit,sizeof hermit);
    }
    ps_status status=ps_save(&io,wire,bytes,6,&info);
    if(wire!=&journal)free(wire);
    historyError=run_close(&stream)!=0||status!=PS_OK;
#endif
}

// Collection state is separate from eligibility. Looking at a locked library
// entry never counts as discovering it. Only inventory items count as owned.
static bool discovered(const uint8_t *bits,int id){return (bits[id>>3]>>(id&7))&1;}
static bool discover(uint8_t *bits,int id){
    if(discovered(bits,id))return false;
    bits[id>>3]|=1u<<(id&7);return true;
}
static bool discover_card(int id){
    id=BASE(id);
    if(slot5_card(id)){hermit.tag=HERM_HISTORY;return discover(hermit.cards,id-S5_FIRST);}
    return (unsigned)id<CARD_TOTAL&&discover(journal.seenCards,id);
}
static void progress_snapshot(Run*r){
    if(slot5_run(r))r->hUnlock=track_rank(hermit.points);
    for(int i=0;i<4;i++)r->unlocks[i]=1+track_rank(journal.points[i]);
}
static int library_extra(int id){
    if(slot5_card(id))return slot5_present()?6:-1;
    if((id>=C_WOUND&&id<C_APOTHEOSIS)||(id>=K_INJURY&&id<W_ALPHA)||id>=K_CURSE_OF_THE_BELL)return 5;
    if((id>=C_APOTHEOSIS&&id<G_A_THOUSAND_CUTS)||id==G_SHIV||
        (id>=S_RITUAL_DAGGER&&id<K_INJURY)||id>=W_BETA)return 4;
    return 0;
}
static bool library_locked(int id){
    if(slot5_card(id))return !slot5_present()||track_rank(hermit.points)<hermit_tier(BASE(id),false);
    if(library_extra(BASE(id)))return false;
    Run profile={0};progress_snapshot(&profile);
    int h=id>=W_ALPHA?3:id>=D_AGGREGATE?2:id>=G_A_THOUSAND_CUTS?1:0;
    return !hero_open(h)||!pool_card(&profile,id);
}
static bool library_hidden(int id){
    if(slot5_card(id))return library_locked(id)||(!discovered(hermit.cards,BASE(id)-S5_FIRST)&&card_def(id)->rarity!=R_STARTER);
    return library_locked(id)||(!discovered(journal.seenCards,BASE(id))&&card_def(id)->rarity!=R_STARTER);
}
static bool note_owned(Run*r){
    if(r->variant)return false;
    bool changed=false;
    if(slot5_run(r))hermit.tag=HERM_HISTORY;
    for(int i=0;i<r->deckN;i++)changed|=discover_card(DECK_OF(r)[i]);
    for(int i=0;i<r->relicN;i++){
        int id=r->relics[i];
        changed|=id>=I_OldLocket?discover(hermit.items,id-I_OldLocket):discover(journal.seenRelics,id);
    }
    for(int i=0;i<slots(r);i++){
        int id=*slot(r,i);
        if(id)changed|=id>=P_Tonic?discover(hermit.potions,id-P_Tonic):discover(journal.seenPotions,id);
    }
    return changed;
}
static DailyScore *day_score(unsigned day,bool create){
    if(!day)return NULL;
    for(int i=0;i<DAILY_RECORDS;i++)if(journal.scores[i].day==day)return journal.scores+i;
    if(!create)return NULL;
    memmove(journal.scores+1,journal.scores,(DAILY_RECORDS-1)*sizeof(DailyScore));
    journal.scores[0]=(DailyScore){.day=day};
    return journal.scores;
}
static void record_details(const Run*r,bool win){
    memmove(journal.details+1,journal.details,(HISTORY_LIMIT-1)*sizeof(RunDetails));
    RunDetails*d=journal.details;
    *d=(RunDetails){.known=1,.hero=hero_id(r),.mode=r->variant,.score=finalPoints,.seconds=r->playMs/1000,
        .day=r->challengeDay,.mods=r->modifiers,.kills=r->foesKilled,.elites=r->eliteWins,.bosses=r->bossWins,
        .perfects=r->perfects,.keys=(r->seenEvents&ALL_KEYS)/RUBY};
    memmove(journal.highMods+1,journal.highMods,(HISTORY_LIMIT-1)*sizeof(unsigned));
    journal.highMods[0]=r->modifiers>>32;
    free(longDecks[HISTORY_LIMIT-1]);
    memmove(longDecks+1,longDecks,(HISTORY_LIMIT-1)*sizeof(int*));longDecks[0]=NULL;
    if(r->deckN>DECK_INLINE){
        longDecks[0]=malloc(r->deckN*sizeof(int));
        if(longDecks[0])memcpy(longDecks[0],DECK_OF(r),r->deckN*sizeof(int));
        else d->known=false;
    }else for(int i=0;i<r->deckN;i++)d->deck[i]=DECK_OF(r)[i];
    for(int i=0;i<r->relicN;i++)d->relics[i]=r->relics[i];
    newBadges=0;
    if(r->variant==1){
        DailyScore *day=day_score(r->challengeDay,true);
        if(day){
            if(!day->attempts)day->ranked=d->score;
            else if(d->score>day->practice)day->practice=d->score;
            day->attempts++;day->wins+=win;
            if(d->score>day->best)day->best=d->score;
        }
    }
    if(r->variant)return;
    HeroStats *s=hero_stats(hero_id(r));
    s->completed++;s->wins+=win;s->hearts+=win&&r->act==4;
    s->seconds+=d->seconds;s->foes+=r->foesKilled;
    if(s->high<d->score)s->high=d->score;
    s->streak=win?s->streak+1:0;
    if(s->streak>s->longest)s->longest=s->streak;
    bool conditions[BADGE_COUNT]={r->foesKilled>0,r->eliteWins>0,r->bossWins>0,r->perfects>0,
        r->goldEarned>=1000,r->relicN>=20,r->combo!=0,r->overkill!=0,win,
        win&&r->act==4,win&&r->difficulty==20,
        journal.stats[0].wins&&journal.stats[1].wins&&journal.stats[2].wins&&journal.stats[3].wins};
    for(int j=0;j<BADGE_COUNT;j++)if(conditions[j]&&!(journal.badges&(1u<<j)))newBadges|=1u<<j;
    journal.badges|=newBadges;
}
static void log_result(const Run*r,bool wonRun){
    int h=hero_id(r);
    int scores[6];finalPoints=run_scores(r,wonRun,scores);
    if(finalPoints<0)finalPoints=0;
    unlockedHero=unlockedLevel=unlockedPack=0;
    if(h==4)hermit.tag=HERM_HISTORY;
    unsigned *points=h==4?&hermit.points:&journal.points[h];
    unsigned *level=h==4?&hermit.level:&journal.level[h];
    if(!r->variant){
        if(h<2&&!journal.plays[h])unlockedHero=h+1;
        bool hadWatcher=hero_open(3);
        if(h==4)hermit.plays++;else journal.plays[h]++;
        if(floor_number(r)>=16)journal.blessings|=1u<<h;
        else journal.blessings&=~(1u<<h);
        unsigned rank=track_rank(*points);
        *points+=finalPoints;
        if(rank<5&&track_rank(*points)>rank){
            unlockedPack=rank+1;
            if(rank<4&&*points>=trackSteps[rank+2])*points=trackSteps[rank+2]-1;
        }
        if((wonRun||r->act==4)&&r->difficulty==*level&&r->difficulty<MAX_ASCENSION)
            unlockedLevel=++*level;
        if(!hadWatcher&&hero_open(3))unlockedHero=3;
    }else if(r->variant==1)journal.daily++;

    memmove(journal.rows+1,journal.rows,(HISTORY_LIMIT-1)*sizeof(RunResult));
    journal.rows[0]=(RunResult){start_seed(r),floor_number(r),wonRun?1+(r->act==4):0,r->deckN,r->relicN,r->gold,r->difficulty};
    record_details(r,wonRun);
    journal.total++;journal.wins+=wonRun;journal.hearts+=wonRun&&r->act==4;
    write_history();
}
