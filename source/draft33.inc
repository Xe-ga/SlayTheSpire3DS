// Build the offer only from the run seed, round and eligible card pool.
// Looking at a card or reloading cannot advance the combat or map streams.
static int draftOffer[30],draftCursor;
static bool sealed_pick(void){return daily_has(&run,MOD_SEALED);}
static void draft_offer(void){
    bool sealed=sealed_pick();
    unsigned seed=mix(run.seed^(sealed?0x333311u:0x677b21u+run.draftTurn));
    int pool[CARD_TOTAL],total=0;
    for(int j=0;j<W_BETA;j++)if(colour_allowed(&run,j)&&pool_card(&run,j)&&CARDS[j].rarity<R_STARTER)
        pool[total++]=j;
    int pity=-5;
    for(int k=0;k<(sealed?30:3);k++){
        int roll=(seed=mix(seed+1))%100;
        int rarity=roll<3+pity?R_RARE:roll<40+pity?R_UNCOMMON:R_COMMON;
        if(rarity==R_RARE)pity=-5;else if(rarity==R_COMMON)pity++;
        int n=0;
        for(int j=0;j<total;j++)if(CARDS[pool[j]].rarity==rarity)n++;
        int at=(seed=mix(seed+1))%(n?n:total);
        if(n)for(int j=0;j<total;j++)if(CARDS[pool[j]].rarity==rarity&&!at--){at=j;break;}
        draftOffer[k]=pool[at];pool[at]=pool[--total];
    }
}
static void draft_open(bool first){
    if(first){run.draftTurn=1;memset(run.draftPicks,0,sizeof run.draftPicks);}
    st=ST_DRAFT;actTime=0;deckOpen=false;gridDrag=thumbDrag=false;
    draftCursor=deckIndex=gridY=0;browserN=sealed_pick()?30:3;
    draft_offer();
    if(first)saved=save_run(&run);
}
static int draft_marked(int i){
    for(int j=0;j<run.draftTurn-1;j++)if(run.draftPicks[j]==i)return j;
    return -1;
}
static void draft_finish(void){
    bool sealed=sealed_pick();
    run.deckN=run.difficulty>=10;
    for(int j=0;j<run.draftTurn-1;j++){
        int pick=run.draftPicks[j];
        int card=sealed?draftOffer[pick]:pick;
        if(sealed)add_opening_card(&run,card);
        else acquire_card(&run,card);
    }
    run.draftTurn=0;memset(run.draftPicks,0,sizeof run.draftPicks);
    mode=stamp=0;deckIndex=gridY=0;gridDrag=thumbDrag=false;
    enter_map();act_begin();
}
static void draft_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH,foot=tap&&p.py>=195;
    bool sealed=sealed_pick();
    int picked=run.draftTurn-1;
    if(sealed){
        if(!foot)grid_input(k,p);
        draftCursor=deckIndex;
        if((k&KEY_X)||(foot&&p.px>=209)){
            if(picked==10)draft_finish();else sound(S_REJECT);
            return;
        }
    }else{
        if(k&(KEY_L|KEY_DLEFT))draftCursor=(draftCursor+2)%3;
        if(k&(KEY_R|KEY_DRIGHT))draftCursor=(draftCursor+1)%3;
        if(tap&&p.py>=33&&p.py<193){draftCursor=p.px*3/320;return;}
    }
    if((k&KEY_B)||(foot&&p.px<99)){
        if(!picked)return;
        run.draftTurn--;run.draftPicks[run.draftTurn-1]=0;
        if(!sealed)draft_offer();
    }else if((k&KEY_A)||(foot&&p.px>=99)){
        if(sealed){
            int j=draft_marked(draftCursor);
            if(j>=0){
                memmove(run.draftPicks+j,run.draftPicks+j+1,(picked-j-1)*sizeof(int));
                run.draftPicks[picked-1]=0;run.draftTurn--;
            }else if(picked<10){run.draftPicks[picked]=draftCursor;run.draftTurn++;}
            else{sound(S_REJECT);return;}
        }else{
            run.draftPicks[picked]=draftOffer[draftCursor];run.draftTurn++;
            if(picked==14){draft_finish();return;}
            draft_offer();
        }
    }else return;
    saved=save_run(&run);sound(S_CARD);
}
static void draft_draw(bool top){
    if(top){glossary_draw(draftOffer[draftCursor]);return;}
    bool sealed=sealed_pick();int n=run.draftTurn-1;
    if(sealed){
        for(int i=gridY/83*5;i<30;i++){
            int x=5+i%5*62,y=31+i/5*83-gridY;
            if(y>=195)break;
            if(i==draftCursor)card_focus(x,y,54,76,AMBER);
            card_face(NULL,draftOffer[i],x,y,54,76,0);
            if(draft_marked(i)>=0){
                art(DAY29_BOX,x+32,y+52,22,22);art(DAY29_TICK,x+32,y+51,22,22);
            }
        }
        box(313,30,3,162,0x345160,1);box(312,thumb_y(),5,thumb_height(),AMBER,1);
        box(0,0,320,28,0x0c1826,1);
        center(160,5,16,n==10?0xb0ffa0:AMBER,"Отмечено  %d / 10",n);
    }else{
        center(160,11,16,AMBER,"%s   %d / 15",tr("Выберите одну карту"),run.draftTurn);
        for(int i=0;i<3;i++){
            int x=8+106*i,y=i==draftCursor?42:51;
            if(i==draftCursor)card_focus(x,y,92,123,AMBER);
            card_face(NULL,draftOffer[i],x,y,92,123,0);
            center(x+46,y+126,12,ICE,"%s",tier_name(card_def(draftOffer[i])->rarity));
        }
    }
    box(0,195,320,45,0x0c1826,1);
    button(3,197,94,40,"B  Отменить",false);
    button(99,197,sealed?108:216,40,sealed?"A  Отметить":"A  Выбрать",true);
    if(sealed)button(210,197,107,40,"X  Готово",n==10);
}
