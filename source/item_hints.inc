// An acquisition can swap the starter relic or replace a full potion slot.
// Only the first object of each kind matters, even with several nested rewards.
static void queue_item_hint(unsigned flag,int id){
    if((seenHints&flag)||pendingHintN>=2)return;
    for(int j=0;j<pendingHintN;j++)if(pendingHints[j].flag==flag)return;
    pendingHints[pendingHintN++]=(ItemHint){flag,id};
}
static void check_item_gains(const GainBefore *before,State prev){
    if(prev==ST_TITLE||st==ST_TITLE||st==ST_OVER||run.variant||
       (seenHints&ITEM_HINTS)==ITEM_HINTS||pendingHintN==2)return;
    if(!(seenHints&HINT_RELIC))for(int i=0;i<run.relicN;i++){
        int id=run.relics[i];
        if(i<before->n&&before->ids[i]==id)continue;
        int j=0;
        while(j<before->n&&before->ids[j]!=id)j++;
        if(j==before->n&&RELICS[id].rarity!=R_STARTER){queue_item_hint(HINT_RELIC,id);break;}
    }
    if(!(seenHints&HINT_POTION))for(int i=0;i<slots(&run);i++){
        int id=*potion_slot(i);
        if(id&&before->pot[i]!=id){queue_item_hint(HINT_POTION,id);break;}
    }
}
static bool item_hint_ready(void){
    if(!pendingHintN||run.variant||overlay||deckOpen||actTime||tutorial||upgradeFx.n||returnPage)return false;
    // The slot should be visible before pausing the animation clock.
    for(int i=0;i<16;i++)if(gains[i].kind)return false;
    if(obtainedId>=0&&cardMotion&&tick-obtainedAt<(unsigned)duration(43))return false;
    if(st==ST_REWARD)return !rewardCompare&&(page==LIST||page==STORE);
    if(st==ST_MAP)return !mode&&!stamp&&!dragging&&!drawing;
    if(st==ST_BATTLE)return !intro&&!outro&&!enemyPhase&&!aiming&&!mode&&!bt.pick&&!cardReady&&
        !intentN&&!endWarning&&!flight&&!fxTime&&!orb_busy()&&!pending_strikes(&bt);
    return false;
}
static void start_tutorial(void){
    if(overlay||deckOpen||actTime||tutorial)return;
    run.hints&=~seenHints;
    if(st==ST_MAP&&(run.hints&HINT_MAP))tutorial=1;
    else if(st==ST_BATTLE&&!intro&&(run.hints&HINT_BATTLE))tutorial=2;
    else if(item_hint_ready())tutorial=ITEM_TUTORIAL;
}
static void mark_tutorial_slot(void){
    ItemHint h=pendingHints[0];
    bool relic=h.flag==HINT_RELIC;
    int limit=relic?run.relicN:slots(&run);
    int w=slots(&run)>3?16:21;
    for(int i=0;i<limit;i++){
        if((relic?run.relics[i]:*potion_slot(i))!=h.id)continue;
        if(relic&&i>=(st==ST_BATTLE&&bt.eN&&bt.e[0].kind==COLLECTOR?12:17))return;
        int x=relic?14+i*23:144+i*w+w/2,y=relic?35:12;
        float a=.5f+.13f*sinf(menuClock*.085f);
        paint(GLOW,x-23,y-23,46,46,0,0xffc754,softFx?.44f:a);
        if(relic){
            art(relic_art(h.id),x-10,25,21,21);
            relic_badge(h.id,x+12,37,11);
        }else art(bottle_art(h.id),x-w/2,(24-w)/2,w,w);
        break;
    }
}
static bool item_hint_draw(void){
    ItemHint h=pendingHints[0];
    bool relic=h.flag==HINT_RELIC;
    int id=h.id;
    const char *name=relic?relic_name(id):hm_potion_name(id);
    const char *effect=relic?relic_desc(id):hm_potion_desc(id);
    const char *body=relic?
        "Реликвии разбросаны по всему Шпилю и дают уникальные бонусы в течение всей вылазки. Их можно найти в сундуках и после боёв с сильными врагами.":
        "Пейте или бросайте зелья во время боя! Неиспользованные зелья остаются у вас после сражения.";
    art(SLATE,0,0,320,240);
    paint(GLOW,-18,-14,165,148,0,relic?0xffb94d:0x39ddd8,.22f);
    panel(6,7,308,98);
    paint(GLOW,1,14,81,81,0,relic?0xffb94d:0x39ddd8,.5f);
    art(relic?relic_art(id):bottle_art(id),18,31,47,47);
    tl_result title=fit_text(name,NULL,0,75,14,(tl_box){227,22,10,17,1,1,TL_LEFT},AMBER,true);
    tl_result info=fit_text(effect,NULL,0,75,38,(tl_box){227,60,9,14,1,6,TL_LEFT},WHITE,true);
    tl_box area={284,64,9,14,1,6,TL_CENTER};
    tl_result textSize=fit_text(body,NULL,0,0,0,area,WHITE,false);
    fit_text(body,NULL,0,18,109+(64-textSize.height)/2,area,WHITE,true);
    box(24,176,272,1,0x96bdcb,.36f);
    art(PAD_DOWN,23,183,16,16);
    fit_text("Бой",NULL,0,43,184,(tl_box){69,15,9,13,1,1,TL_LEFT},ICE,true);
    fit_text("Предметы",NULL,0,110,183,(tl_box){100,16,9,14,1,1,TL_CENTER},WHITE,true);
    art(PAD_X,224,183,16,16);
    fit_text("Карта",NULL,0,244,184,(tl_box){67,15,9,13,1,1,TL_LEFT},ICE,true);
    button(65,201,190,38,"A  Понятно",true);
    return textSize.consumed==strlen(tr(body))&&title.consumed==strlen(tr(name))&&info.consumed==strlen(tr(effect));
}
