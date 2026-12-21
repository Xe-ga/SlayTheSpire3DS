// Multi-page rooms have a separate phase from resultPage and deck selection.
static int giftPotion,giftCard,giftGold,faces[2],skullPrice[4],finds[3],smithFee,smithCount;
static int noteCard;
#ifdef UI_TEST
static int storedNote=C_IRON_WAVE;
#endif
static bool is_strike(int id){id=BASE(id);return id==C_STRIKE||id==G_STRIKE||id==D_STRIKE;}
static int read_note(void){
#ifdef UI_TEST
    int card=storedNote;
#else
    int card=C_IRON_WAVE;
    FILE *f=fopen(RUN_DIR "/note.bin","rb");
    if(f){int value;
        if(fread(&value,sizeof value,1,f)==1&&value>=0&&value<1<<17&&BASE(value)<CARD_TOTAL&&
           (BASE(value)<K_NECRONOMICURSE||(BASE(value)>=W_ALPHA&&BASE(value)<W_BETA))&&(LEVEL(value)<=1||BASE(value)==C_SEARING_BLOW))card=value;
        fclose(f);
    }
#endif
    return card;
}
static bool write_note(int id){
#ifdef UI_TEST
    storedNote=id;
#else
    FILE *f=fopen(RUN_DIR "/note.bin","wb");
    if(!f)return false;
    bool ok=fwrite(&id,sizeof id,1,f)==1;
    if(fclose(f)||!ok)return false;
#endif
    noteCard=id;return true;
}
static int vampire_loss(void){int v=(run.maxhp*3+9)/10;return v>=run.maxhp?run.maxhp-1:v;}
static int ghost_loss(void){return run.maxhp>1?(run.maxhp+1)/2:0;}
static int highest_ascension(void);
static int face_damage(void);
static bool extra_allowed(int id){
    if((id==SHROOMS||id==DEAD_HERO)&&run.floor<7)return false;
    if(id==NOTE&&(run.difficulty>=15||run.variant==1||run.deckN<2||
                 (run.difficulty&&run.difficulty>=highest_ascension())))return false;
    // A seeded run can leave a card from an unrestricted pool on the SD.
    // Leave it there until this profile is eligible to collect it.
    if(id==NOTE&&!pool_card(&run,read_note()))return false;
    if(id==NOTE||id==DESIGNER){
        bool eligible=false;
        for(int j=0;j<run.deckN;j++)if(!bottled(&run,j)){eligible=true;break;}
        if(!eligible)return false;
    }
    if(id==ARENA&&run.floor<9)return false;
    if(id==SKULL&&(run.act!=2||run.hp<=12))return false;
    if(id==NLOTH&&(run.act!=2||run.relicN<2||has_relic(&run,I_NlothsGift)))return false;
    if(id==DESIGNER&&(run.act<2||run.gold<75))return false;
    if(id==FACE_SHOP&&run.act>2)return false;
    if(id==DARK_FORGE&&has_relic(&run,I_WarpedTongs))return false;
    return true;
}
static void extra_finish(void){
    if(run.maxhp<1)run.maxhp=1;
    if(run.hp<=0){eventPending=false;won=false;clear_run();st=ST_OVER;return;}
    if(run.hp>run.maxhp)run.hp=run.maxhp;
    sound(S_CARD);exit_choice();
}
#include "minigames.inc"
static void prepare_extra(void){
    extraField=smithFee=smithCount=0;extraAnswer=1;answerOverride=-1;skullReturn=deadReturn=false;
    eventPending=false;returnPage=0;
    memset(&mini,0,sizeof mini);
    if(eventId<MATCH_GAME)return;
    if(eventId==SHROOMS||eventId==MATCH_GAME)extraField=2;
    if(eventId==DEAD_HERO)extraField=(int[]){4,5,3}[(run.seed+run.floor)%3];
    if(eventId==WHEEL_GAME){
        eventPending=true;deck_snapshot(&beforeEvent,&run);chosenOption=0;mini_start();
    }
    if(eventId==NOTE)noteCard=read_note();
    if(eventId==VAMPIRES)extraField=run.silent==1?1:run.silent==2?5:0;
    for(int j=0;j<4;j++)skullPrice[j]=6;
    giftCard=giftPotion=-1;giftGold=run.gold<50?0:50+roll_at(run.floor,1523)%((run.gold>150?150:run.gold)-49);
    int *pool=index_pool(run.deckN+5),n=0;
    for(int j=0;j<slots(&run);j++)if(*potion_slot(j))pool[n++]=j;
    if(n)giftPotion=pool[roll_at(run.floor,1570)%n];
    n=0;
    for(int i=0;i<run.deckN;i++)if(!bottled(&run,i)&&card_def(DECK_OF(&run)[i])->rarity!=R_STARTER&&!is_curse(DECK_OF(&run)[i]))pool[n++]=i;
    if(n&&run.deckN>1)giftCard=pool[roll_at(run.floor,1571)%n];
    if(run.relicN>1){
        faces[0]=roll_at(run.floor,1487)%run.relicN;
        faces[1]=(faces[0]+1+roll_at(run.floor,1488)%(run.relicN-1))%run.relicN;
    }
    for(int j=0;j<3;j++)finds[j]=j;
    for(int j=2;j;j--){int k=roll_at(run.floor,1490+j)%(j+1),v=finds[j];finds[j]=finds[k];finds[k]=v;}
}
static int upgrade_pool(int *pool){
    int n=0;for(int i=0;i<run.deckN;i++)if(upgradable(DECK_OF(&run)[i]))pool[n++]=i;
    return n;
}
static void smith_random(int count){
    int *pool=index_pool(run.deckN+5),n=upgrade_pool(pool);
    while(n&&count--){
        int k=roll_at(run.floor,1565+count)%n,i=pool[k];
        DECK_OF(&run)[i]=upgraded(DECK_OF(&run)[i]);pool[k]=pool[--n];
    }
}
static int trap_chance(void){return (run.difficulty>=15?35:25)+tries*25;}
static int deal_price(int i){
    return run.difficulty>=15?(int[]){50,75,110}[i]:(int[]){40,60,90}[i];
}
static void extra_page(int step,int field){
    roomStep=step;extraField=field;storyPages=1;storyPage=eventSel=0;
    event_options();sound(S_HOVER);
}
static void arena_next(void){
    st=ST_EVENT;eventId=ARENA;resultPage=eventPending=false;
    extra_page(2,4);
}
static void surrender_relic(int index){
    int id=run.relics[index];
    if(id>=I_BottledFlame&&id<=I_BottledTornado)run.bottled[id-I_BottledFlame]=0;
    if(id==I_PotionBelt)for(int i=slots(&run)-2;i<slots(&run);i++)*potion_slot(i)=0;
    if(id<I_DimensionalCoin)run.count[id]=0;
    run.relicN--;
    memmove(&run.relics[index],&run.relics[index+1],sizeof(int)*(run.relicN-index));
}
static void extra_choose(int i){
    if(!eventPending){
        deck_snapshot(&beforeEvent,&run);eventPending=true;pickedCard=-1;
        purgePrice=smithFee=smithCount=0;
    }
    chosenOption=i;extraAnswer=1;
    int *pool=index_pool(run.deckN+5),high=run.difficulty>=15;
    switch(eventId){
    case MATCH_GAME:case WHEEL_GAME:
        if(!roomStep&&eventId==MATCH_GAME){extra_page(1,0);return;}
        mini_start();return;
    case SERPENT:
        if(!i&&!roomStep){extra_page(1,1);return;}
        if(!i){gain_gold(&run,high?150:175);acquire_card(&run,K_DOUBT);extraAnswer=3;}
        else extraAnswer=2;
        break;
    case SHROOMS:
        if(!i&&!roomStep){extra_page(1,1);return;}
        if(!i){eventPending=false;start_battle(ROOM_FUNGI);return;}
        heal_run(&run,run.maxhp/4);acquire_card(&run,K_PARASITE);extraAnswer=0;break;
    case DARK_FORGE:
        if(!i){
            if(!upgrade_pool(pool)){sound(S_REJECT);return;}
            open_browser(SMITH);deckIndex=pool[0];return;
        }
        if(i==1){take_relic(&run,I_WarpedTongs);acquire_card(&run,K_PAIN);extraAnswer=4;}
        else extraAnswer=5;
        break;
    case DEAD_HERO:
        if(i){extraAnswer=1;break;}
        if(roomStep==4){
            ambushGold=ambushRelic=false;
            for(int j=tries;j<3;j++){
                ambushGold|=finds[j]==0;
                ambushRelic|=finds[j]==2;
            }
            eventPending=false;start_battle(ROOM_AMBUSH);return;
        }
        if((int)(roll_at(run.floor,1501+tries)%100)<trap_chance()){
            extra_page(4,0);return;
        }else{
            int found=finds[tries++];
            if(!found)gain_gold(&run,30);
            extraAnswer=tries==3?6:7+found;
            if(tries<3)extra_page(tries,extraAnswer);
            if(found==2&&event_relic()){deadReturn=tries<3;return;}
            if(tries<3)return;
        }
        break;
    case SKULL:
        if(!roomStep){extra_page(1,1);return;}
        if((!i&&has_relic(&run,I_Sozu))){sound(S_REJECT);return;}
        event_damage(skullPrice[i]++);
        if(run.hp<=0)break;
        if(!i){
            int slot=empty_slot(&run),potion=roll_potion(&run);
            if(slot<0){
                extra_page(roomStep+1,4);skullReturn=true;
                reset_page(LIST,event_line(-1));give(GOODS_POTION,potion);page=SWAP;swapIndex=0;return;
            }
            *potion_slot(slot)=potion;
        }
        if(i==1)acquire_card(&run,room_card(C_APOTHEOSIS,G_A_THOUSAND_CUTS,R_UNCOMMON,NULL,0,1579+roomStep));
        if(i==2)gain_gold(&run,90);
        if(i<3){extra_page(roomStep+1,4+i);return;}
        extraAnswer=7;break;
    case STONE:
        if(!roomStep){extra_page(1,1);return;}
        event_damage(5*i);if(run.hp<=0)break;
        extraAnswer=2+roll_at(run.floor,1582)%4;
        reset_page(LIST,event_line(-1));
        for(int j=0;j<=i;j++){
            draftN[j]=3;
            for(int k=0;k<3;k++)drafts[j][k]=neutral_offer(drafts[j],k,1600+3*j+k);
            give(GOODS_PICK,j);
        }
        return;
    case AGAIN:
        if((!i&&giftPotion<0)||(i==1&&!giftGold)||(i==2&&giftCard<0)){sound(S_REJECT);return;}
        if(!i)*potion_slot(giftPotion)=0;
        else if(i==1)run.gold-=giftGold;
        else if(i==2){pickedCard=DECK_OF(&run)[giftCard];remove_card(&run,giftCard);}
        extraAnswer=i+1;
        if(i<3&&event_relic())return;
        break;
    case DESIGNER:
        if(!roomStep){extra_page(1,1);return;}
        if(i==3){event_damage(high?5:3);extraAnswer=3;break;}
        if(run.gold<deal_price(i)||(!i&&!upgrade_pool(pool))||(i&&run.deckN<2)){sound(S_REJECT);return;}
        extraAnswer=2;
        if(!i&&!(roll_at(run.floor,1670)&1)){run.gold-=deal_price(0);smith_random(2);break;}
        smithFee=deal_price(i);smithCount=i==2?1:0;
        if(i==1&&!(roll_at(run.floor,1671)&1)){
            int count=0;for(int j=0;j<run.deckN;j++)count+=!bottled(&run,j);
            if(count<2){sound(S_REJECT);return;}
            smithCount=2;open_browser(CHANGE);return;
        }
        open_browser(i?PURGE:SMITH);if(!i)deckIndex=pool[0];return;
    case ARENA:
        if(!roomStep){extra_page(1,1);return;}
        eventPending=false;
        if(roomStep==1||i)start_battle(roomStep==1?ROOM_SLAVERS:ROOM_ARENA);
        else enter_map();
        return;
    case NLOTH:
        if(i==2){extraAnswer=2;break;}
        surrender_relic(faces[i]);take_relic(&run,I_NlothsGift);break;
    case FACE_SHOP:
        if(!roomStep){extra_page(1,1);return;}
        if(!i){event_damage(face_damage());if(run.hp>0)gain_gold(&run,high?50:75);extraAnswer=2;}
        else if(i==1){
            int n=0;
            for(int j=I_FaceOfCleric;j<=I_CultistMask;j++)if(!has_relic(&run,j))pool[n++]=j;
            take_relic(&run,n?pool[roll_at(run.floor,1690)%n]:I_Circlet);extraAnswer=3;
        }else extraAnswer=4;
        break;
    case GHOSTS:
        if(i){extraAnswer=3;break;}
        run.maxhp-=ghost_loss();extraAnswer=2;
        for(int j=0;j<(high?3:5);j++)acquire_card(&run,S_APPARITION);
        break;
    case VAMPIRES:
        if(i==optionCount-1){extraAnswer=3;break;}
        if(i){
            for(int j=0;j<run.relicN;j++)if(run.relics[j]==I_BloodVial){surrender_relic(j);break;}
            extraAnswer=4;
        }else{run.maxhp-=vampire_loss();extraAnswer=2;}
        for(int j=run.deckN-1;j>=0;j--)if(is_strike(DECK_OF(&run)[j])&&!bottled(&run,j))remove_card(&run,j);
        for(int j=0;j<5;j++)acquire_card(&run,S_BITE);
        break;
    case AUGMENTER:
        extraAnswer=i+1;
        if(!i)acquire_card(&run,S_JAX);
        else if(i==1){
            int count=0;for(int j=0;j<run.deckN;j++)count+=!bottled(&run,j);
            if(count<2){sound(S_REJECT);return;}
            smithCount=2;open_browser(CHANGE);return;
        }else take_relic(&run,I_MutagenicStrength);
        break;
    case TOME:
        if(!roomStep){if(i){extraAnswer=6;break;}extra_page(1,1);return;}
        if(roomStep<4){
            event_damage(roomStep);
            if(run.hp>0){extra_page(roomStep+1,roomStep+1);return;}
        }else if(i){event_damage(3);extraAnswer=7;}
        else{
            event_damage(high?15:10);extraAnswer=5;
            if(run.hp>0){
                int n=0;
                for(int j=I_Necronomicon;j<=I_Enchiridion;j++)if(!has_relic(&run,j))pool[n++]=j;
                int id=n?pool[roll_at(run.floor,1632)%n]:I_Circlet;
                take_relic(&run,id);
                if(id==I_Necronomicon)acquire_card(&run,K_NECRONOMICURSE);
            }
        }
        break;
    case BLOOM:
        if(!i){eventPending=false;start_battle(ROOM_WAR);return;}
        if(i==1){
            for(int j=0;j<run.deckN;j++)DECK_OF(&run)[j]=upgraded(DECK_OF(&run)[j]);
            take_relic(&run,I_MarkOfBloom);extraAnswer=2;
        }else if(run.floor<=6){
            gain_gold(&run,999);acquire_card(&run,K_NORMALITY);acquire_card(&run,K_NORMALITY);
        }else{heal_run(&run,run.maxhp);acquire_card(&run,K_DOUBT);}
        break;
    case NOTE:
        if(!roomStep){extra_page(1,1);return;}
        if(i){eventPending=false;enter_map();return;}
        extraAnswer=3;open_browser(CHANGE);return;
    default:eventPending=false;enter_map();return;
    }
    extra_finish();
}

// No charge or transformation until both different cards have been picked.
static int firstChange;
static bool room_select(int index){
    if(eventId==NEOW&&neowPhase==NEOW_PICKING&&eventSel==2&&
       (gifts[2]==NW_REMOVE2||gifts[2]==NW_CHANGE2)){
        if(index==neowFirst){sound(S_REJECT);return false;}
        if(neowFirst<0){
            neowFirst=index;
            do deckIndex=(deckIndex+1)%run.deckN;while(bottled(&run,deckIndex));
            sound(S_HOVER);return false;
        }
        if(gifts[2]==NW_REMOVE2){
            // Remove the higher index first so the lower selection stays valid.
            if(neowFirst<index){int swap=neowFirst;neowFirst=index;deckIndex=swap;}
            remove_card(&run,neowFirst);
        }else DECK_OF(&run)[neowFirst]=transformed(&run,DECK_OF(&run)[neowFirst]);
        neowFirst=-1;return true;
    }
    if(!eventPending||browserKind!=CHANGE)return true;
    if(eventId==NOTE){
        int keep=noteCard;
        if(!write_note(DECK_OF(&run)[index])){sound(S_REJECT);return false;}
        remove_card(&run,index);acquire_card(&run,keep);
        deckOpen=false;extra_finish();return false;
    }
    if(eventId!=DESIGNER&&eventId!=AUGMENTER)return true;
    if(smithCount==2){
        firstChange=index;smithCount=3;deckIndex=(index+1)%run.deckN;
        sound(S_HOVER);return false;
    }
    if(index==firstChange){sound(S_REJECT);return false;}
    int old=DECK_OF(&run)[firstChange];
    if(BASE(old)==K_PARASITE&&run.maxhp>3){run.maxhp-=3;if(run.hp>run.maxhp)run.hp=run.maxhp;}
    DECK_OF(&run)[firstChange]=egg(&run,transformed(&run,old));
    if(has_relic(&run,I_CeramicFish))gain_gold(&run,9);
    return true;
}
static void room_paid(void){
    if(eventPending&&(eventId==DESIGNER||eventId==AUGMENTER)){
        run.gold-=smithFee;
        if(smithCount==1)smith_random(1);
        smithFee=smithCount=0;
    }
}
static void room_cancel(void){
    if(eventId==NEOW&&neowPhase==NEOW_PICKING){
        deck_snapshot(&run,&beforeEvent);neowPhase=NEOW_GIFTS;neowFirst=-1;event_options();
    }
    if(eventId==WHEEL_GAME&&eventPending){extra_finish();return;}
    if(eventId==BEGGAR&&roomStep)extra_page(0,0);
    smithCount=smithFee=0;eventPending=false;
}
