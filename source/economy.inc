// Per-run pools. Drawing a relic reserves it even if the offer is declined.
bool has_relic(const Run*r,int id){
    for(int i=0;i<r->relicN;i++)if(r->relics[i]==id)return true;
    return false;
}
int slots(const Run*r){return 3+2*has_relic(r,I_PotionBelt)-(r->difficulty>=11);}
int *slot(Run*r,int i){return i<2?r->potions+i:i==2?&r->thirdPotion:r->extra+i-3;}
int empty_slot(Run*r){
    if(!has_relic(r,I_Sozu))for(int j=0;j<slots(r);j++)if(!*slot(r,j))return j;
    return -1;
}
int roll_potion(const Run*r){
    int n=0,pool[P_END],x=rand()%100,t=x<65?R_COMMON:x<90?R_UNCOMMON:R_RARE;
    for(int j=1;j<P_END;j++){
        int owner=j>=P_Tonic?4:j>=P_BottledMiracle?3:j>=P_FocusPotion?2:j>=P_PoisonPotion?1:j>=P_BloodPotion&&j<=P_HeartOfIron?0:-1;
        if((owner<0||owner==(slot5_run(r)?4:r->silent))&&POTIONS[j].rarity==t)pool[n++]=j;
    }
    return pool[rand()%n];
}
void heal_run(Run *r,int amount){
    if(amount<=0||has_relic(r,I_MarkOfBloom))return;
    r->hp+=amount;if(r->hp>r->maxhp)r->hp=r->maxhp;
}
void gain_gold(Run*r,int n){if(!has_relic(r,I_Ectoplasm)){
    r->gold+=n;
    if(n>0)r->goldEarned=n>65535-r->goldEarned?65535:r->goldEarned+n;
    if(n>0&&has_relic(r,I_BloodyIdol)){heal_run(r,5);}
}}
int egg(const Run*r,int id){
    int type=card_def(id)->type;
    if(!LEVEL(id)&&type<T_STATUS&&has_relic(r,(int[]){I_MoltenEgg2,I_ToxicEgg2,I_FrozenEgg2}[type]))return upgraded(id);
    return id;
}
bool add_opening_card(Run*r,int id){
    if(!deck_reserve(r,r->deckN+1))return false;
    DECK_OF(r)[r->deckN++]=id;
    return true;
}
bool acquire_card(Run*r,int id){
    if(id>=0&&is_curse(id)&&has_relic(r,I_Omamori)&&r->count[I_Omamori]<2){
        r->count[I_Omamori]++;return true;
    }
    int copies=daily_has(r,MOD_HOARDER)?3:1;
    if(!deck_reserve(r,r->deckN+copies))return false;
    id=egg(r,id);
    for(int i=0;i<copies;i++)DECK_OF(r)[r->deckN++]=id;
    if(is_curse(id)&&has_relic(r,I_DarkstonePeriapt)){r->maxhp+=6;heal_run(r,6);}
    if(has_relic(r,I_CeramicFish))gain_gold(r,9);
    return true;
}
int reward_cards(Run*r,RoomType room,int*out){return roll_cards(r,room,out,true);}
int roll_cards(Run*r,RoomType room,int*out,bool combat){
    int n=3-daily_has(r,DAILY_BINARY)+has_relic(r,I_QuestionCard)-2*has_relic(r,I_BustedCrown);
    if(n<1)n=1;
    for(int i=0;i<n;i++){
        int id=random_card_of(r,choose_card_tier(r,room,rand()%100),out,i,combat);
        if(r->act>=2&&card_def(id)->rarity!=R_RARE&&rand()%(r->difficulty>=12?8:4)<(r->act>=3?2:1))id=upgraded(id);
        out[i]=egg(r,id);
    }
    return n;
}
bool bottled(const Run*r,int index){
    if(index>=0&&index<r->deckN&&BASE(DECK_OF(r)[index])==K_CURSE_OF_THE_BELL)return true;
    if(index>=0&&index<r->deckN&&BASE(DECK_OF(r)[index])>=K_NECRONOMICURSE&&BASE(DECK_OF(r)[index])<W_ALPHA)return true;
    for(int i=0;i<3;i++)if(r->bottled[i]==index+1)return true;
    return false;
}
void remove_card(Run*r,int index){
    if(has_relic(r,I_StraightRazor))heal_run(r,15);
    if(BASE(DECK_OF(r)[index])==K_PARASITE&&r->maxhp>3){r->maxhp-=3;if(r->hp>r->maxhp)r->hp=r->maxhp;}
    r->deckN--;
    for(int j=index;j<r->deckN;j++)DECK_OF(r)[j]=DECK_OF(r)[j+1];
    for(int j=0;j<3;j++)if(r->bottled[j]>index+1)r->bottled[j]--;
}
int transformed(const Run*r,int old){
    int id;
    int first=is_curse(old)?K_INJURY:BASE(old)>=W_BETA?C_APOTHEOSIS:BASE(old)>=W_ALPHA?W_ALPHA:BASE(old)>=S_RITUAL_DAGGER?C_APOTHEOSIS:BASE(old)>=D_AGGREGATE?D_AGGREGATE:BASE(old)>=G_A_THOUSAND_CUTS?G_A_THOUSAND_CUTS:BASE(old)>=C_APOTHEOSIS?C_APOTHEOSIS:0;
    int end=first==W_ALPHA?W_BETA:first==K_INJURY?K_NECRONOMICURSE:first==D_AGGREGATE?S_RITUAL_DAGGER:first==G_A_THOUSAND_CUTS?G_SHIV:first?G_A_THOUSAND_CUTS:CARD_COUNT;
    if(slot5_run(r)&&slot5_card(old)){first=S5_FIRST;end=S5_END;}
    do id=first+rand()%(end-first);
    while(!pool_card(r,id)||id==BASE(old)||card_def(id)->rarity==R_STARTER);
    return id;
}
static bool class_relic(const Run*r,int i){
    if(i>=I_OldLocket)return slot5_run(r)&&(i!=I_ClaspedLocket||has_relic(r,I_OldLocket));
    if(i>=I_PureWater&&i<=I_Duality)return r->silent==3&&(i!=I_HolyWater||has_relic(r,I_PureWater));
    if(i>=I_CrackedCore&&i<=I_SymbioticVirus)return r->silent==2&&(i!=I_FrozenCore||has_relic(r,I_CrackedCore));
    if(i>=I_HoveringKite&&i<=I_WristBlade)
        return r->silent==1&&(i!=I_RingOfTheSerpent||has_relic(r,I_SnakeRing));
    switch(i){
    case I_BlackBlood:case I_Brimstone:case I_BurningBlood:case I_ChampionsBelt:
    case I_CharonsAshes:case I_MagicFlower:case I_MarkOfPain:case I_PaperFrog:
    case I_RedSkull:case I_RunicCube:case I_SelfFormingClay:return !r->silent&&!slot5_run(r);
    default:return true;
    }
}
static int roll_relic(Run*r,int tier,bool screenless){
    if(r->relicN>=MAX_RELICS)return -1;
    int pool[I_END],n=0;
    for(int pass=0;pass<4&&!n;pass++){
        for(int i=1;i<I_END;i++){
            if(i>=I_Circlet&&i<I_Omamori)continue;
            if(!pool_relic(r,i)||!class_relic(r,i)||RELICS[i].rarity!=tier||relic_used(r,i)||has_relic(r,i))continue;
            if(i==I_DarkstonePeriapt&&floor_number(r)>48)continue;
            if(i==I_CallingBell&&(r->relicN>MAX_RELICS-4))continue;
            if(i>=I_BottledFlame&&i<=I_BottledTornado){
                if(screenless)continue;
                bool found=false;
                for(int j=0;j<r->deckN;j++)if(!bottled(r,j)&&card_def(DECK_OF(r)[j])->type==i-I_BottledFlame&&card_def(DECK_OF(r)[j])->rarity!=R_STARTER)found=true;
                if(!found)continue;
            }
            if(i==I_BlackBlood&&!has_relic(r,I_BurningBlood))continue;
            
            if((i==I_Girya||i==I_Shovel||i==I_PeacePipe)&&
               has_relic(r,I_Girya)+has_relic(r,I_Shovel)+has_relic(r,I_PeacePipe)>=2)continue;
            pool[n++]=i;
        }
        if(tier==R_BOSS)break;
        tier=tier==R_SHOP?R_COMMON:(tier+1)%3;
    }
    if(!n)return I_Circlet;
    int id=pool[rand()%n];mark_relic_used(r,id);return id;
}
int relic_of_tier(Run*r,int tier){return roll_relic(r,tier,false);}
int bell_relic(Run*r,int tier){return roll_relic(r,tier,true);}
int gen_relic_reward(Run*r){
    int x=rand()%100;
    return relic_of_tier(r,x<50?R_COMMON:x<83?R_UNCOMMON:R_RARE);
}
void take_relic(Run*r,int id){
    if(id<0||id>=I_END||r->relicN>=MAX_RELICS)return;
    if(id>=I_OldLocket){
        if(!slot5_run(r)||has_relic(r,id))return;
        if(id==I_ClaspedLocket){
            for(int j=0;j<r->relicN;j++)if(r->relics[j]==I_OldLocket){
                r->relics[j]=id;acquire_card(r,K_INJURY);acquire_card(r,K_INJURY);return;
            }
            return;
        }
        mark_relic_used(r,id);r->relics[r->relicN++]=id;
        return;
    }
    if(id>=I_DimensionalCoin){
        if(!has_relic(r,id))r->relics[r->relicN++]=id;
        return;
    }
    if(id==I_Circlet)r->count[id]++;
    if(has_relic(r,id))return;
    if(id==I_BlackBlood||id==I_RingOfTheSerpent||id==I_FrozenCore||id==I_HolyWater){
        for(int j=0;j<r->relicN;j++)if(r->relics[j]==(id==I_HolyWater?I_PureWater:id==I_BlackBlood?I_BurningBlood:id==I_FrozenCore?I_CrackedCore:I_SnakeRing)){r->relics[j]=id;return;}
        return;
    }
    mark_relic_used(r,id);r->relics[r->relicN++]=id;
    if(id==I_CallingBell)acquire_card(r,K_CURSE_OF_THE_BELL);
    int gain=id==I_Strawberry||id==I_Waffle?7:id==I_Pear?10:id==I_Mango?14:0;
    r->maxhp+=gain;heal_run(r,gain);
    if(id==I_TinyHouse){
        r->maxhp+=5;heal_run(r,5);gain_gold(r,50);
        int *pool=index_pool(r->deckN),n=0;
        for(int i=0;i<r->deckN;i++)if(upgradable(DECK_OF(r)[i]))pool[n++]=i;
        if(n){int j=pool[rand()%n];DECK_OF(r)[j]=upgraded(DECK_OF(r)[j]);}
    }
    if(id==I_PandorasBox){
        for(int j=0;j<r->deckN;j++)if(!bottled(r,j)&&basic_card(DECK_OF(r)[j])){
            DECK_OF(r)[j]=egg(r,transformed(r,DECK_OF(r)[j]));
            if(has_relic(r,I_CeramicFish))gain_gold(r,9);
        }
    }
    if(id==I_Waffle)heal_run(r,r->maxhp);
    if(id==I_OldCoin)gain_gold(r,300);
    if(id==I_Whetstone||id==I_WarPaint){
        int *pool=index_pool(r->deckN),n=0;
        for(int j=0;j<r->deckN;j++)if(upgradable(DECK_OF(r)[j])&&card_def(DECK_OF(r)[j])->type==(id==I_WarPaint?T_SKILL:T_ATTACK))pool[n++]=j;
        for(int j=0;j<2&&n;j++){int k=rand()%n,index=pool[k];pool[k]=pool[--n];DECK_OF(r)[index]=upgraded(DECK_OF(r)[index]);}
    }
}
static int fluctuate(int base){return (base*(950+rand()%101)+500)/1000;}
static Offer stock_item(Run*r,Shop*s,int i,bool sale){
    Offer out={0};
    if(i<7){
        int roll=rand()%100-r->rareOffset,t=i==5?R_UNCOMMON:i==6?R_RARE:roll<9?R_RARE:roll<46?R_UNCOMMON:R_COMMON;
        if(i==4&&t==R_COMMON)t=R_UNCOMMON;
        int pool[S5_END],n=0;
        bool mixed=mixed_pool(r);
        int first=i<5?(mixed?0:color_first(r)):C_APOTHEOSIS;
        int end=i<5?(mixed?W_BETA:color_end(r)):G_A_THOUSAND_CUTS;
        for(int j=first;j<end;j++){
            if(i<5&&mixed&&!colour_allowed(r,j))continue;
            if(!pool_card(r,j)||card_def(j)->rarity!=t||(i<5&&card_def(j)->type!=i/2))continue;
            bool dup=false;
            for(int k=0;k<7;k++)if(BASE(s->stock[k].id)==j)dup=true;
            if(!dup)pool[n++]=j;
        }
        // A small pack can run out of a rarity. Keep the type, price the actual offer.
        if(!n&&i<5&&slot5_run(r)){
            for(int j=S5_FIRST;j<S5_END;j++){
                if(!pool_card(r,j)||card_def(j)->rarity>R_RARE||card_def(j)->type!=i/2)continue;
                bool dup=false;
                for(int k=0;k<5;k++)if(BASE(s->stock[k].id)==j)dup=true;
                if(!dup)pool[n++]=j;
            }
        }
        if(!n){out.sold=true;return out;}
        out.id=pool[rand()%n];out.type=GOODS_CARD;
        t=card_def(out.id)->rarity;
        int base=(int[]){50,75,150}[t];
        out.price=base*(900+rand()%201)*(i>=5?12:10)/10000;
        if(sale){out.sale=true;out.price/=2;}
    }else if(i<10){
        int x=rand()%100;
        out.type=GOODS_RELIC;
        out.id=relic_of_tier(r,i==9?R_SHOP:x<48?R_COMMON:x<82?R_UNCOMMON:R_RARE);
        out.sold=out.id<0;
        int t=out.sold?R_COMMON:RELICS[out.id].rarity;
        out.price=fluctuate(t==R_RARE?300:t==R_UNCOMMON?250:150);
    }else if(i<13){
        out.type=GOODS_POTION;out.id=roll_potion(r);
        out.price=fluctuate(50+25*POTIONS[out.id].rarity);
    }else{out.type=GOODS_PURGE;out.sold=daily_has(r,MOD_HOARDER);out.price=75+r->purges*25;}
    return out;
}
void shop_open(Run*r,Shop*s){
    *s=(Shop){0};
    if(has_relic(r,I_MealTicket)){heal_run(r,15);}
    int sale=rand()%5;
    for(int i=0;i<14;i++)s->stock[i]=stock_item(r,s,i,i==sale);
}
int price_of(const Run*r,Offer a){
    if(a.type==GOODS_PURGE&&has_relic(r,I_SmilingMask))return 50;
    int price=a.price;
    if(r->difficulty>=16&&a.type!=GOODS_PURGE)price=(price*11+5)/10;
    if(a.type==GOODS_PURGE&&has_relic(r,I_MembershipCard))return (price+1)/2;
    if(has_relic(r,I_Courier))price=(price*8+5)/10;
    if(has_relic(r,I_MembershipCard))price=(price+1)/2;
    return price;
}
// Validate every precondition before spending. 'index' selects a card or bottle.
bool purchase(Run*r,Shop*s,int i,int index){
    if((unsigned)i>=14)return false;
    Offer a=s->stock[i];
    int price=price_of(r,a);
    if(a.sold||r->gold<price)return false;
    if(a.type==GOODS_PURGE&&(daily_has(r,MOD_HOARDER)||r->deckN<=1||(unsigned)index>=r->deckN||bottled(r,index)))return false;
    if(a.type==GOODS_RELIC&&r->relicN>=MAX_RELICS)return false;
    if(a.type==GOODS_CARD&&!deck_reserve(r,r->deckN+3))return false;
    if(a.type==GOODS_POTION){
        if(index<0)index=empty_slot(r);
        if((unsigned)index>=slots(r)||has_relic(r,I_Sozu))return false;
    }
    r->gold-=price;
    if(has_relic(r,I_MawBank))r->count[I_MawBank]=1;
    if(a.type==GOODS_CARD)acquire_card(r,a.id);
    if(a.type==GOODS_RELIC)take_relic(r,a.id);
    if(a.type==GOODS_POTION)*slot(r,index)=a.id;
    if(a.type==GOODS_PURGE){
        r->purges++;remove_card(r,index);
    }
    s->stock[i].sold=true;
    if(i!=13&&has_relic(r,I_Courier))s->stock[i]=stock_item(r,s,i,false);
    return true;
}
