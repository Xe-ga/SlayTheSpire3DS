// Story indices follow the supplied language files. Header 0 is the event title.
#include "story_pages.h"
_Static_assert(LANG_COUNT==TEXT_LANGS+sizeof storyArt/sizeof storyArt[0],"language table");
_Static_assert(11*EVENT_COUNT==sizeof storyArt[0]/sizeof storyArt[0][0],"event table");
static int storyPage,storyPages,storyField,chosenOption;
static const struct StoryPage *art_page(int field){
    if(uiLang<TEXT_LANGS||uiLang>=LANG_COUNT||field< -1||field>9)return NULL;
    const struct StoryPage *p=&storyArt[uiLang-TEXT_LANGS][eventId*11+field+1];
    return p->count?p:NULL;
}
static bool resultPage;
static Run beforeEvent;
static char outcome[1024];
static const char *event_line(int field){
    if(eventId<0||eventId>=EVENT_COUNT||field< -1||field>9)return "";
#ifdef UI_TEST
    const unsigned char *buf=(const unsigned char *)(0x2100004u+uiLang*131072u);
    unsigned n;memcpy(&n,buf-4,4);
#else
    static unsigned char buf[114688];
    static int loaded=-1;
    static size_t n;
    if(loaded!=uiLang){
        char path[64];ui_print(path,sizeof path,"romfs:/lang/%s.bin",langCodes[uiLang]);
        FILE *f=fopen(path,"rb");n=0;
        if(f){n=fread(buf,1,sizeof buf,f);fclose(f);}
        loaded=uiLang;
    }
#endif
    if(n<4+44*EVENT_COUNT||memcmp(buf,"EV01",4))return "";
    uint32_t pos;
    memcpy(&pos,buf+4+4*(11*eventId+field+1),4);
    return pos<n&&memchr(buf+pos,0,n-pos)?(const char*)buf+pos:"";
}
static int answer_field(void){
    if(answerOverride>=0)return answerOverride;
    if(eventId>=MATCH_GAME)return extraAnswer;
    int i=chosenOption;
    switch(eventId){
    case FISH:return i==2?4:i+1;
    case CLERIC:case GOOP:case BASICS:case GOLD_SHRINE:return i+1;
    case SCRAP:return 2;
    case BEGGAR:return 2;
    case JOUST:return 1;
    case ALTAR:return !i?2:has_relic(&run,I_BloodyIdol)?1:3;
    case BANDITS:return 0;
    case GOLD_WING:return run.deckN<beforeEvent.deckN?1:2;
    case BOOK_HALL:return run.deckN>beforeEvent.deckN?2+roll_at(run.floor,807)%3:1;
    case FALLING:return pickedCard<0?5:card_def(pickedCard)->type==T_SKILL?2:card_def(pickedCard)->type==T_POWER?3:4;
    case MOAI:return i+1;
    case WINDING:return 2+i;
    case IDOL:return i==2?2:i+3;
    case CRYPT:return run.deckN>beforeEvent.deckN?1:2;
    case RED_TOMB:return has_relic(&beforeEvent,I_RedMask)?1:2;
    case BONFIRE:
        if(pickedCard<0)return 2;
        if(is_curse(pickedCard))return 3;
        return card_def(pickedCard)->rarity==R_STARTER?4:card_def(pickedCard)->rarity==R_RARE?7:card_def(pickedCard)->rarity==R_UNCOMMON?6:5;
    case NEST:return i?2:3;
    case VAGRANT:return i+1;
    default:return 1;
    }
}
static void event_report(void){
    outcome[0]=0;
    #define REPORT(...) ui_print(outcome+strlen(outcome),sizeof outcome-strlen(outcome),__VA_ARGS__)
    if(run.hp!=beforeEvent.hp)REPORT("ОЗ %+d    ",run.hp-beforeEvent.hp);
    if(run.maxhp!=beforeEvent.maxhp)REPORT("Макс. ОЗ %+d    ",run.maxhp-beforeEvent.maxhp);
    if(run.gold!=beforeEvent.gold)REPORT("Золото %+d    ",run.gold-beforeEvent.gold);
    for(int j=0;j<run.relicN;j++)if(!has_relic(&beforeEvent,run.relics[j]))REPORT("+ %s    ",relic_name(run.relics[j]));
    for(int j=0;j<beforeEvent.relicN;j++)if(!has_relic(&run,beforeEvent.relics[j]))REPORT("- %s    ",relic_name(beforeEvent.relics[j]));
    // Compare multisets, not array positions. Removing a card shifts everything
    // that follows it, and an exchange can leave the total deck size unchanged.
    char title[96];
    int changed=0;
    for(int side=0;side<2;side++){
        Run *src=side?&run:&beforeEvent,*dst=side?&beforeEvent:&run;
        for(int j=0;j<src->deckN;j++){
            int id=DECK_OF(src)[j],delta=0;
            bool seen=false;
            for(int k=0;k<j;k++)if(DECK_OF(src)[k]==id){seen=true;break;}
            if(seen)continue;
            for(int k=j;k<src->deckN;k++)delta+=DECK_OF(src)[k]==id;
            for(int k=0;k<dst->deckN;k++)delta-=DECK_OF(dst)[k]==id;
            if(delta<=0)continue;
            if(changed++>=6)continue;
            card_title(id,title,sizeof title);
            if(delta>1)REPORT("%s%d x %s    ",side?"+":"-",delta,title);
            else REPORT("%s %s    ",side?"+":"-",title);
        }
    }
    if(changed>6)REPORT("Ещё %d",changed-6);
    for(int j=0;j<5;j++){
        int from=*slot(&beforeEvent,j),to=*slot(&run,j);
        if(from==to)continue;
        if(from)REPORT("- %s    ",hm_potion_name(from));
        if(to)REPORT("+ %s    ",hm_potion_name(to));
    }
    if(!*outcome)REPORT("%s",options[chosenOption]);
    #undef REPORT
}
static void exit_choice(void){
    if(st==ST_CAMP||campReward){finish_camp();return;}
    if(eventId==NEOW&&neowPhase==NEOW_PICKING&&(st==ST_EVENT||st==ST_REWARD)){
        st=ST_EVENT;eventSel=0;deckOpen=shop=false;
        neow_speak(NEOW_GRANTED);event_options();return;
    }
    if(!eventPending){enter_map();return;}
    if(skullReturn||deadReturn){
        skullReturn=deadReturn=false;st=ST_EVENT;shop=deckOpen=false;return;
    }
    eventPending=false;st=ST_EVENT;resultPage=true;shop=deckOpen=false;
    storyPage=0;storyField=answer_field();
    event_report();
    if(run.deckN>beforeEvent.deckN)obtain_fx(DECK_OF(&run)[run.deckN-1]);
    saved=save_run(&run);
}
static void draw_story(const char *s,int left,int top){
    // Keep styles parallel to UTF-8 bytes so tags never take space during layout.
    static char plain[4096];
    static unsigned char styleAt[4096];
    const char *codes=" yrgbpcom";
    const u32 palette[]={WHITE,AMBER,0xff796b,0x93ee83,0x79d8ff,0xeaa0ff,0x83ffef,0xffa452,0xeaa0ff};
    int n=0,style=0;
    while(*s&&n<4095){
        if(*s=='#'&&s[1]){
            const char *c=strchr(codes,s[1]);
            if(c){style=(style&~15)|(int)(c-codes);s+=2;continue;}
        }
        if(*s=='~'||*s=='@'){style^=*s++=='~'?16:32;continue;}
        if(*s==' ')style=0;
        styleAt[n]=style;plain[n++]=*s++;
    }
    plain[n]=0;s=plain;
    const char *starts[64];int count=0;
    float size=14;
    while(*s&&count<64){
        starts[count++]=s;
        const char *end=s;
        float width=0;
        while(*s){
            const char *p=s;float advance=advances[letter(&p)]*size/25;
            if(width+advance>228&&s>starts[count-1])break;
            width+=advance;
            if(*s==' ')end=p;
            s=p;
        }
        if(*s&&end>starts[count-1])s=end;
        while(*s==' ')s++;
    }
    storyPages=count?(count+7)/8:1;
    if(storyPage>=storyPages)storyPage=storyPages-1;
    // Batch emphasized words on a single nearer plane. Keep the base text,
    // pagination and lower-screen room dialogs at screen depth.
    bool stereo=left==156&&stereo_strength()>0&&count>0;
    if(stereo){
        int row=storyPage*8;
        const char *end=row+8<count?starts[row+8]:s;
        stereo=false;
        for(const char *p=starts[row];p<end;p++)if(styleAt[p-plain]){stereo=true;break;}
    }
    for(int layer=0;layer<=(int)stereo;layer++){
        if(layer)scene_depth(-.85f);
        for(int i=0;i<8;i++){
            int j=8*storyPage+i;if(j>=count)break;
            const char *p=starts[j],*end=j+1<count?starts[j+1]:s;
            float x=left,k=size/25;
            while(p<end){
                int offset=p-plain,mask=styleAt[offset],g=letter(&p);
                float dx=0,dy=0;
                if(!softFx&&(mask&16))dy=1.55f*sinf((tick%360)*.10472f-x*.083f);
                if(!softFx&&shake&&(mask&32)){
                    unsigned v=(tick/4+offset*43u)*2654435761u;
                    dx=(int)((v>>15)%3)-1;dy=(int)((v>>21)%3)-1;
                }
                if(g&&(!stereo||(mask!=0)==layer))glyph(g,roundf(x-3*k+dx),roundf(top+i*16-4*k+dy),k,palette[mask&15]);
                x+=advances[g]*k;
            }
        }
    }
    if(stereo)scene_depth(0);
    if(left==156&&storyPages>1){page_keys(270,213,47);center(270,214,12,ICE,"%d / %d",storyPage+1,storyPages);}
}
