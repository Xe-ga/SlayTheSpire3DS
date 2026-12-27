// A short blessing after a failed climb, otherwise one offer from each pool.
// Keep the roll independent of how long the conversation is displayed.
enum NeowGift {
    NW_CHOOSE,NW_RANDOM,NW_REMOVE,NW_UPGRADE,NW_CHANGE,NW_NEUTRAL,
    NW_POTIONS,NW_COMMON,NW_HP,NW_LAMENT,NW_GOLD,
    NW_RARE_NEUTRAL,NW_REMOVE2,NW_RARE_RELIC,NW_RARES,NW_RICH,NW_CHANGE2,NW_HP2,NW_SWAP
};
enum NeowPrice { NW_NONE,NW_MAX,NW_POOR,NW_CURSE,NW_DAMAGE };
static int gifts[4],giftCount,neowPrice,neowFirst;
static void neow_plan(bool full){
    neowFirst=-1;neowPrice=NW_NONE;
    if(!full){
        gifts[0]=NW_LAMENT;gifts[1]=NW_HP;giftCount=2;return;
    }
    giftCount=4;gifts[3]=NW_SWAP;
    gifts[0]=roll_at(0,1901)%6;
    gifts[1]=NW_POTIONS+roll_at(0,1902)%5;
    neowPrice=1+roll_at(0,1903)%4;
    int pool[7],n=0;
    for(int g=NW_RARE_NEUTRAL;g<NW_SWAP;g++){
        if((g==NW_REMOVE2&&neowPrice==NW_CURSE)||(g==NW_RICH&&neowPrice==NW_POOR)||
           (g==NW_HP2&&neowPrice==NW_MAX))continue;
        pool[n++]=g;
    }
    gifts[2]=pool[roll_at(0,1904)%n];
}
static void neow_label(char*out,int i){
    static const char *titles[]={
        "Выбрать карту","Случайная редкая карта","Удалить карту","Улучшить карту","Заменить карту","Выбрать бесцветную карту",
        "Получить 3 зелья","Обычная реликвия",NULL,"Первые три боя   /   У врагов 1 ОЗ","Получить 100 золота",
        "Редкая бесцветная карта","Убрать 2 карты","Редкая реликвия","Выбрать редкую карту","Получить 250 золота","Преобразовать 2 карты",NULL,NULL
    };
    int g=gifts[i];
    char effect[288],loss[192]="";
    if(g==NW_HP||g==NW_HP2)ui_print(effect,sizeof effect,"Получить %d макс. ОЗ",(run.maxhp/10)*(g==NW_HP2?2:1));
    else if(g==NW_SWAP&&slot5_run(&run))snprintf(effect,sizeof effect,"%s",S5_TXT_SWAP);
    else if(g==NW_SWAP)ui_print(effect,sizeof effect,"%s",run.silent==3?"Отдать Чистую воду   /   Реликвия босса":run.silent==2?"Отдать ядро   /   Реликвия босса":run.silent?"Отдать Кольцо змеи   /   Реликвия босса":"Отдать Горящую кровь   /   Реликвия босса");
    else snprintf(effect,sizeof effect,"%s",tr(titles[g]));
    if(i==2)switch(neowPrice){
    case NW_MAX:ui_print(loss,sizeof loss,"Потерять %d макс. ОЗ",run.maxhp/10);break;
    case NW_DAMAGE:ui_print(loss,sizeof loss,"Потерять %d ОЗ",3*(run.hp/10));break;
    case NW_CURSE:snprintf(loss,sizeof loss,"%s",tr("Получить проклятие"));break;
    case NW_POOR:snprintf(loss,sizeof loss,"%s",tr("Отдать всё золото"));break;
    }
    snprintf(out,sizeof options[0],"%s%s%s",loss,*loss?"   /   ":"",effect);
}
static int neow_card(bool neutral,int rarity,int n){
    int pool[CARD_TOTAL],count=0;
    int first=neutral?C_APOTHEOSIS:color_first(&run),end=neutral?G_A_THOUSAND_CUTS:color_end(&run);
    for(int id=first;id<end;id++){
        if(card_def(id)->rarity!=rarity||(!neutral&&!pool_card(&run,id)))continue;
        int j=0;while(j<n&&drafts[0][j]!=id)j++;
        if(j==n)pool[count++]=id;
    }
    return count?pool[rand()%count]:-1;
}
static bool neow_take(int i){
    int gift=gifts[i],price=i==2?neowPrice:NW_NONE;
    deck_snapshot(&beforeEvent,&run);neowFirst=-1;
    srand(roll_at(0,1920+i));
    int hp=run.maxhp/10;
    if(price==NW_POOR)run.gold=0;
    if(price==NW_MAX){run.maxhp-=hp;if(run.hp>run.maxhp)run.hp=run.maxhp;}
    if(price==NW_DAMAGE)run.hp-=3*(run.hp/10);
    if(price==NW_CURSE)acquire_card(&run,K_INJURY+rand()%(K_NORMALITY-K_INJURY+1));
    switch(gift){
    case NW_LAMENT:take_relic(&run,I_NeowsLament);break;
    case NW_HP:case NW_HP2:
        if(gift==NW_HP2)hp*=2;
        run.maxhp+=hp;heal_run(&run,hp);break;
    case NW_GOLD:case NW_RICH:gain_gold(&run,gift==NW_RICH?250:100);break;
    case NW_RANDOM:{
        int id=neow_card(false,R_RARE,0);
        if(id>=0){acquire_card(&run,id);obtain_fx(id);}
        break;}
    case NW_COMMON:case NW_RARE_RELIC:case NW_SWAP:{
        if(gift==NW_SWAP&&run.relicN){
            --run.relicN;
            memmove(run.relics,run.relics+1,run.relicN*sizeof *run.relics);
        }
        int id=relic_of_tier(&run,gift==NW_COMMON?R_COMMON:gift==NW_SWAP?R_BOSS:R_RARE);
        if(id>=0){
            take_relic(&run,id);relic_followup(id);if(returnPage)return true;
        }
        break;}
    case NW_REMOVE:case NW_REMOVE2:case NW_CHANGE:case NW_CHANGE2:case NW_UPGRADE:
        open_browser(gift==NW_UPGRADE?SMITH:gift==NW_REMOVE||gift==NW_REMOVE2?PURGE:CHANGE);
        while(deckIndex+1<run.deckN&&bottled(&run,deckIndex))deckIndex++;
        return true;
    case NW_POTIONS:
        reset_page(LIST,"Дар Неоу");
        for(int j=0;j<3;j++)give(GOODS_POTION,roll_potion(&run));
        return true;
    case NW_CHOOSE:case NW_NEUTRAL:case NW_RARES:case NW_RARE_NEUTRAL:
        reset_page(LIST,"Дар Неоу");draftN[0]=0;
        for(int j=0;j<3;j++){
            int rarity=gift==NW_CHOOSE?(rand()%100<33?R_UNCOMMON:R_COMMON):gift==NW_NEUTRAL?R_UNCOMMON:R_RARE;
            int id=neow_card(gift==NW_NEUTRAL||gift==NW_RARE_NEUTRAL,rarity,j);
            if(id<0)break;
            drafts[0][draftN[0]++]=id;
        }
        if(draftN[0]){give(GOODS_PICK,0);accept_offer(-1);return true;}
        break;
    }
    return false;
}
