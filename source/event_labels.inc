// Never use localized option fragments as printf formats. A displayed percent
// sign, a bracketed choice and inserted item names are all literal text.
#include "event_options.h"
static tl_span optionStyle[4][32];
static int optionStyles[4];
static bool optionLocked[4];
static const char *part(int index){
    if(!uiLang)return ruOption[eventId][index];
    char key[20];snprintf(key,sizeof key,"!e%d.%d",eventId,index);
    const char *v=tr(key);
    return v==key?ruOption[eventId][index]:v;
}
static void add_label(bool locked,const char *const *pieces,int count){
    if(optionCount>=4)return;
    int row=optionCount++,n=0,spans=0;
    optionLocked[row]=locked;
    char *dest=options[row];
    u32 color=WHITE;bool action=false;
    for(int i=0;i<count;i++){
        const char *p=pieces[i];
        while(*p&&n<(int)sizeof options[0]-4){
            if(*p=='#'&&p[1]&&strchr("yrgbpo",p[1])){
                color=p[1]=='g'?0xb2f7a4:p[1]=='r'?0xff9885:p[1]=='y'?AMBER:ICE;
                p+=2;continue;
            }
            if(*p=='['){action=true;color=AMBER;}
            if(*p==' '&&(!n||dest[n-1]==' ')){p++;continue;}
            if(*p==' '&&!action)color=WHITE;
            if(!locked&&color!=WHITE){
                tl_span *v=optionStyle[row];
                if(spans&&v[spans-1].end==n&&v[spans-1].color==color)v[spans-1].end++;
                else if(spans<32)v[spans++]=(tl_span){n,n+1,color};
            }
            if(*p==']'){action=false;color=WHITE;}
            dest[n++]=*p++;
        }
    }
    dest[n]=0;optionStyles[row]=spans;
}
static int leavingField;
static bool can_forget(void){
    if(run.deckN<2)return false;
    for(int j=0;j<run.deckN;j++)if(!bottled(&run,j))return true;
    return false;
}
static int idol_damage(void){return run.maxhp*(run.difficulty>=15?35:25)/100;}
static int idol_max(void){
    int v=run.maxhp*(run.difficulty>=15?10:8)/100;
    return v>0?v:1;
}
static int light_damage(void){return (run.maxhp*(run.difficulty>=15?30:20)+50)/100;}
static int library_heal(void){return (run.maxhp*(run.difficulty>=15?20:33)+50)/100;}
static int altar_damage(void){return (run.maxhp*(run.difficulty>=15?35:25)+50)/100;}
static int hall_loss(void){return run.difficulty>=15?(run.maxhp*18+50)/100:(run.maxhp+4)/8;}
static int hall_heal(void){return run.difficulty>=15?(run.maxhp+2)/5:(run.maxhp+2)/4;}
static int scrap_damage(void){return (run.difficulty>=15?5:3)+tries;}
static int scrap_odds(void){return tries>=8?100:25+tries*10;}
static int face_damage(void){return run.maxhp<10?1:run.maxhp/10;}
static int removable_count(void){
    int n=0;for(int j=0;j<run.deckN;j++)n+=!bottled(&run,j);
    return n;
}
static void event_options(void){
    int *pool=index_pool(run.deckN);
    bool forge=upgrade_pool(pool)>0,forget=can_forget(),full=false,high=run.difficulty>=15;
    char name[100];
    labelsLang=uiLang;optionCount=0;leavingField=-1;
    memset(optionLocked,0,sizeof optionLocked);memset(optionStyles,0,sizeof optionStyles);
    #define O(i) part(i)
    #define NUM(v) (snprintf(number,16,"%d",(int)(v)),number)
    #define LABEL(locked,...) do{const char *bits[]={__VA_ARGS__};add_label(locked,bits,sizeof bits/sizeof *bits);}while(0)
    #define ADD(...) LABEL(false,__VA_ARGS__)
    #define LEAVE(idx,field) do{ADD(O(idx));leavingField=field;}while(0)
    char number[16];
    char numA[16],numB[16];
    #define AVAL(v) (snprintf(numA,sizeof numA,"%d",(int)(v)),numA)
    #define BVAL(v) (snprintf(numB,sizeof numB,"%d",(int)(v)),numB)
    switch(eventId){
    case FISH:
        ADD(O(0),NUM(run.maxhp/3),O(1));ADD(O(2),"5",O(3));LABEL(full,O(4));break;
    case CLERIC:{
        int price=high?75:50;
        if(run.gold>=35)ADD(O(0),NUM(run.maxhp/4),O(8));else LABEL(true,O(1),"35",O(2));
        if(run.gold>=price)LABEL(!forget,O(3),NUM(price),O(4));else LABEL(true,O(1),NUM(price),O(2));
        LEAVE(6,3);break;}
    case LIGHT:
        if(forge)ADD(O(0),NUM(light_damage()),O(1));else LABEL(true,O(3));
        LEAVE(2,2);break;
    case GOOP:ADD(O(0),"75",O(1),"11",O(2));ADD(O(3),NUM(goopGold),O(4));break;
    case WALL:LABEL(!forget,O(0));LABEL(!removable_count(),O(1));LABEL(!forge,O(forge?2:7));break;
    case SCRAP:ADD(O(tries?4:0),AVAL(scrap_damage()),O(1),BVAL(scrap_odds()),O(2));LEAVE(3,3);break;
    case PURIFIER:case TRANSMUTE:case FORGE:
        LABEL(eventId==FORGE?!forge:eventId==PURIFIER?!forget:!removable_count(),O(eventId==FORGE&&!forge?3:0));
        LEAVE(1,2);break;
    case NEOW:
        if(neowPhase==NEOW_HELLO||neowPhase==NEOW_GRANTED){
            ADD(scene_line(neowPhase==NEOW_HELLO?5:7));break;
        }
        for(int i=0;i<giftCount;i++){
            neow_label(options[i],i);
            int length=strlen(options[i]);
            const char *split=i>=2?strchr(options[i],'/'):NULL;
            optionStyles[i]=1;
            optionStyle[i][0]=(tl_span){0,length,0xb2f7a4};
            if(split){
                optionStyle[i][0]=(tl_span){0,split-options[i],0xff9581};
                optionStyle[i][1]=(tl_span){1+split-options[i],length,0xb2f7a4};
                optionStyles[i]=2;
            }
        }
        optionCount=giftCount;break;
    case BASICS:LABEL(!forget,O(0));ADD(O(1));break;
    case BEGGAR:
        if(roomStep)ADD(O(4));
        else{LABEL(!forget||run.gold<75,O(0),"75",O(1));LEAVE(5,3);}
        break;
    case JOUST:
        if(roomStep!=1)ADD(O(roomStep?6:0));
        else{ADD(O(1),"50",O(2),"100",O(3));ADD(O(4),"50",O(5),"250",O(3));}
        break;
    case ALTAR:
        ADD(O(2),"5",O(3),NUM(altar_damage()),O(4));LABEL(full,O(6));
        LABEL(!has_relic(&run,I_GoldenIdol),O(has_relic(&run,I_GoldenIdol)?0:1));break;
    case BANDITS:eventSel=1;ADD(O(0));ADD(O(1));break;
    case GOLD_WING:{
        bool strong=false;
        for(int j=0;j<run.deckN;j++)if(card_def(DECK_OF(&run)[j])->type==T_ATTACK&&card_def(DECK_OF(&run)[j])->damage>=10)strong=true;
        LABEL(!forget,O(0),"7",O(1));
        if(strong)ADD(O(2),"50",O(3),"80",O(4));else LABEL(true,O(5),"10",O(6));
        LEAVE(7,3);break;}
    case DUP_POOL:LABEL(full,O(0));LEAVE(1,2);break;
    case ALCHEMY:ADD(O(0));break;
    case BLUE_LADY:
        for(int j=0;j<3;j++)LABEL(run.gold<20+j*10,O(j),NUM(20+j*10),O(3));
        if(high){ADD(O(5),NUM((run.maxhp+19)/20),O(6));leavingField=2;}
        else LEAVE(4,-2);
        break;
    case BOOK_HALL:LABEL(full,O(0));ADD(O(1),NUM(library_heal()),O(2));break;
    case FALLING:{
        if(!roomStep){ADD(O(0));break;}
        bool any=false;
        for(int choice=0;choice<3;choice++){
            int t=(int[]){T_SKILL,T_POWER,T_ATTACK}[choice],n=0;
            for(int j=0;j<run.deckN;j++)if(!bottled(&run,j)&&card_def(DECK_OF(&run)[j])->type==t)pool[n++]=j;
            if(n&&run.deckN>1){
                int j=pool[roll_at(run.floor,650+t)%n];fallPick[choice]=j;any=true;
                card_title(DECK_OF(&run)[j],name,sizeof name);ADD(O(1+2*choice),name);
            }else LABEL(true,O(2+2*choice));
        }
        if(!any){optionCount=0;fallPick[0]=-1;ADD(O(8));}
        break;}
    case MOAI:
        ADD(O(0),NUM(hall_loss()),O(1));LABEL(!has_relic(&run,I_GoldenIdol),O(has_relic(&run,I_GoldenIdol)?2:3));LEAVE(4,3);break;
    case WINDING:
        if(!roomStep){ADD(O(0));break;}
        LABEL(false,O(1),NUM(hall_loss()),O(2));LABEL(full,O(3),NUM(hall_heal()),O(5));
        ADD(O(6),NUM((run.maxhp+10)/20),O(7));break;
    case SPHERE_EVENT:ADD(O(0));ADD(O(1));break;
    case PORTAL:if(roomStep)ADD(O(1));else{ADD(O(0));LEAVE(1,2);}break;
    case IDOL:
        if(!idolTrap){ADD(O(0));LEAVE(1,5);}
        else{ADD(O(3),NUM(idol_damage()),O(4));ADD(O(5),NUM(idol_max()),O(6));LABEL(full,O(2));}break;
    case GOLD_SHRINE:ADD(O(0),high?"50":"100",O(1));LABEL(full,O(2));LEAVE(3,3);break;
    case CRYPT:ADD(O(0),high?"100":"50",O(1));LEAVE(2,3);break;
    case RED_TOMB:
        if(has_relic(&run,I_RedMask))ADD(O(0));else ADD(O(2),NUM(run.gold),O(3));
        LEAVE(4,-2);break;
    case FOUNTAIN:LABEL(!cursed(),O(0));LEAVE(1,2);break;
    case BONFIRE:ADD(O(roomStep?2:0));break;
    case NEST:
        if(!roomStep){ADD(O(5));break;}
        ADD(O(2),high?"50":"99",O(3));LABEL(full,O(0),"6",O(1));break;
    case VAGRANT:
        if(run.gold>=85)ADD(O(0),"85",O(1));else LABEL(true,O(2),"85",O(3));
        LABEL(full,O(4));LEAVE(5,-2);break;
    case MATCH_GAME:ADD(O(roomStep?2:0));break;
    case WHEEL_GAME:ADD(O(0));break;
    case SERPENT:
        if(roomStep)ADD(O(3));else{LABEL(full,O(0),high?"150":"175",O(1));ADD(O(2));}break;
    case SHROOMS:if(roomStep)ADD(O(3));else{ADD(O(0));LABEL(full,O(1),NUM(run.maxhp/4),O(2));}break;
    case DARK_FORGE:LABEL(!forge,O(forge?0:4));LABEL(full,O(1));ADD(O(2));break;
    case DEAD_HERO:
        if(roomStep==4)ADD(O(2));else{ADD(O(tries?3:0),NUM(trap_chance()),O(4));ADD(O(1));}break;
    case SKULL:
        if(!roomStep){ADD(O(0));break;}
        LABEL(has_relic(&run,I_Sozu),O(4),NUM(skullPrice[0]),O(1));
        LABEL(full,O(3),NUM(skullPrice[1]),O(1));
        ADD(O(5),"90",O(6),NUM(skullPrice[2]),O(1));ADD(O(7),NUM(skullPrice[3]),O(1));break;
    case STONE:
        if(!roomStep){ADD(O(5));break;}
        ADD(O(0));ADD(O(1),"5",O(3));ADD(O(2),"10",O(3));break;
    case AGAIN:
        if(giftPotion>=0)ADD(O(0),tr(POTIONS[*potion_slot(giftPotion)].name),O(6));else LABEL(true,O(1));
        if(giftGold)ADD(O(2),NUM(giftGold),O(9),O(6));else LABEL(true,O(3));
        if(giftCard>=0){card_title(DECK_OF(&run)[giftCard],name,sizeof name);ADD(O(4),name,O(6));}else LABEL(true,O(5));
        ADD(O(7));break;
    case DESIGNER:
        if(!roomStep){ADD(O(0));break;}
        if(roll_at(run.floor,1670)&1)LABEL(!forge||run.gold<deal_price(0),O(1),NUM(deal_price(0)),O(6),O(9));
        else LABEL(!forge||run.gold<deal_price(0),O(1),NUM(deal_price(0)),O(6),O(7),"2",O(8));
        if(roll_at(run.floor,1671)&1)LABEL(!forget||run.gold<deal_price(1),O(2),NUM(deal_price(1)),O(6),O(10));
        else LABEL(removable_count()<2||run.gold<deal_price(1),O(2),NUM(deal_price(1)),O(6),O(11),"2",O(12));
        LABEL(!forget||run.gold<deal_price(2),O(3),NUM(deal_price(2)),O(6),O(13));
        ADD(O(4),high?"5":"3",O(5));break;
    case ARENA:if(roomStep==2){ADD(O(2));ADD(O(3));}else ADD(O(roomStep?1:0));break;
    case NLOTH:
        for(int j=0;j<2;j++)ADD(O(0),tr(RELICS[run.relics[faces[j]]].name),O(1));
        ADD(O(2));break;
    case FACE_SHOP:
        if(!roomStep){ADD(O(4));break;}
        ADD(O(0),NUM(face_damage()),O(5),high?"50":"75",O(1));ADD(O(2));ADD(O(3));break;
    case GHOSTS:ADD(O(high?3:0),NUM(ghost_loss()),O(1));ADD(O(2));break;
    case VAMPIRES:
        ADD(O(0),NUM(vampire_loss()),O(1));
        if(has_relic(&run,I_BloodVial))ADD(O(3),tr(RELICS[I_BloodVial].name),O(4));
        ADD(O(2));break;
    case AUGMENTER:ADD(O(0));LABEL(removable_count()<2,O(removable_count()<2?4:1));ADD(O(2));break;
    case TOME:
        if(!roomStep){ADD(O(0));ADD(O(7));}
        else if(roomStep<=3)ADD(O(roomStep));
        else{ADD(O(5),high?"15":"10",O(6));ADD(O(4));}
        break;
    case BLOOM:ADD(O(0));ADD(O(3));ADD(O(run.floor<=6?1:2));break;
    case NOTE:
        if(!roomStep)ADD(O(0));
        else{card_title(noteCard,name,sizeof name);ADD(O(1),name,O(2));ADD(O(3));}break;
    }
    if(eventSel>=optionCount)eventSel=0;
    if(optionLocked[eventSel])for(int j=0;j<optionCount;j++)if(!optionLocked[j]){eventSel=j;break;}
    #undef LEAVE
    #undef ADD
    #undef LABEL
    #undef O
    #undef NUM
    #undef AVAL
    #undef BVAL
}

static void wheel_caption(int prize){
    const char *v=part(1+prize);
    optionCount=0;
    add_label(false,&v,1);
}
