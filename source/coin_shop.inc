// A charm on the free seam beside the removal service, not a stock slot.
// Keep the irreversible action away from the charm and the normal Buy button.
// The touch target and the drawn control share the same bounds.
enum { COIN_CANCEL_X=26, COIN_OK_X=152, COIN_ROW=152, COIN_BTN_H=36,
       COIN_NO_W=116, COIN_YES_W=142 };
static void coin_prompt(void){
    box(0,0,320,240,0x020712,.74f);
    tooltip(10,31,300,177);
    const char *question="Потратить 1 системную Play Coin и получить 25 золота?";
    tl_box region={260,60,11,17,1,4,TL_CENTER};
    tl_result textSize=fit_text(question,NULL,0,0,0,region,WHITE,false);
    fit_text(question,NULL,0,30,51+(60-textSize.height)/2,region,WHITE,true);
    art(PLAY_COIN,57,115,24,24);
    center(108,117,18,AMBER,"%d",coinBalance);
    // A simple arrow between current and remaining system balance.
    box(144,126,30,2,0x82dafa,1);
    for(int i=0;i<7;i++){
        box(166+i,120+i,3,2,0x82dafa,1);
        box(166+i,132-i,3,2,0x82dafa,1);
    }
    art(PLAY_COIN,198,115,24,24);
    center(249,117,18,AMBER,"%d",coinBalance-1);
    button(COIN_CANCEL_X,COIN_ROW,COIN_NO_W,COIN_BTN_H,"B  Назад",false);
    button(COIN_OK_X,COIN_ROW,COIN_YES_W,COIN_BTN_H,"A  Подтвердить",true);
}
static bool coin_input(u32 k,touchPosition p){
    if(!has_relic(&run,I_DimensionalCoin))return false;
    if(coinBusy)return true;
    bool tap=k&KEY_TOUCH,hit=tap&&in(p,289,96,31,53);
    if(coinConfirm){
        if((k&KEY_B)||(tap&&in(p,COIN_CANCEL_X,COIN_ROW,COIN_NO_W,COIN_BTN_H))){
            coinConfirm=false;sound(S_CLICK);
        }else if((k&KEY_A)||(tap&&in(p,COIN_OK_X,COIN_ROW,COIN_YES_W,COIN_BTN_H)))coin_pay();
        return true;
    }
    if(!coinFocus){
        if(!hit&&!(cursor==13&&(k&KEY_DRIGHT))&&!(cursor==0&&(k&KEY_DLEFT)))return false;
        coinFocus=true;feedback[0]=0;
        if(!hit){sound(S_HOVER);return true;}
    }
    if((k&KEY_B)||(tap&&in(p,0,202,108,38))||(k&(KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT))){
        coinFocus=false;cursor=k&KEY_DRIGHT?0:k&KEY_DUP?4:13;
        pointTick=tick;sound(S_HOVER);return true;
    }
    if(hit||(k&KEY_A)||(tap&&in(p,166,202,154,38))){
        if(coin_available()){coinConfirm=true;coinFailed=false;sound(S_CLICK);}
        else if(!(run.dimFlags&DIM_PAID)&&saved&&!has_relic(&run,I_Ectoplasm)){
            coinFailed=!coin_launch(0);sound(S_HOVER);
        }else sound(S_REJECT);
        return true;
    }
    if(tap&&p.py<202){
        coinFocus=false;cursor=shop_at(p);pointTick=tick;sound(S_HOVER);
    }
    return true;
}
static void coin_details(void){
    tooltip(14,58,372,163);
    paint(GLOW,19,76,87,87,0,0xffc453,.38f);
    art(DIM_COIN,32,89,61,61);
    fit_text(RELICS[I_DimensionalCoin].name,NULL,0,103,75,(tl_box){266,38,12,18,1,2,TL_LEFT},AMBER,true);
    fit_text(relic_desc(I_DimensionalCoin),
        NULL,0,103,115,(tl_box){261,54,11,15,1,4,TL_LEFT},WHITE,true);
    if(coinBalance>=0){art(PLAY_COIN,20,166,14,14);center(67,165,14,ICE,"%d / 300",coinBalance);}
    const char *label=coinBusy?"...":(run.dimFlags&DIM_PAID)?"Обмен выполнен":
        !saved?"Ошибка сохранения на SD":(coinFailed||coinBalance<0)?"Ошибка обмена":!coinBalance?"Нет Play Coins":
        has_relic(&run,I_Ectoplasm)?RELICS[I_Ectoplasm].name:"Play Coins";
    center(230,181,15,ICE,"%s",tr(label));
}
static void coin_charm(void){
    int d=coinFocus?27:24,x=302-d/2,y=119-d/2;
    bool used=run.dimFlags&DIM_PAID;
    // Start under the merchant's sewn label. The coin stays clear of purge.
    box(301,82,3,29,0x433524,.92f);
    box(302,82,1,29,0xdec47d,.95f);
    box(300,105,5,3,0xb89953,.92f);
    paint(DIM_COIN,x+1,y+2,d,d,0,0x10100b,.72f);
    if(coinFocus||dimPulse){
        paint(GLOW,281,98,42,42,0,0xffcb62,dimPulse?.9f:.55f);
        if(coinFocus)reticle(302,119,11,13,AMBER);
    }
    paint(DIM_COIN,x,y,d,d,0,used&&!dimPulse?0x9d9584:0xffffff,used&&!dimPulse?.74f:1);
}
