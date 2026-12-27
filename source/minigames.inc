// Both games use a local deterministic deal. Reading or redrawing never rolls loot.
static struct {
    int cards[12],first,second,cursor,attempts,prize,age,span;
    unsigned gone;
    bool playing,spinning,landed,drag;
    int lastX,lastY,travel;
    float angle,initial,sweep,velocity;
} mini;
static int room_card(int lo,int hi,int rarity,const int *exclude,int n,int salt){
    int pool[CARD_TOTAL],count=0;
    for(int i=lo;i<hi;i++){
        if(!pool_card(&run,i)||card_def(i)->rarity!=rarity)continue;
        int j=0;while(j<n&&BASE(exclude[j])!=i)j++;
        if(j==n)pool[count++]=i;
    }
    if(count)return pool[roll_at(run.floor,salt)%count];
    // Even an exhausted pool must not fall back to a locked first ID.
    for(int i=lo;i<hi;i++)if(pool_card(&run,i)&&card_def(i)->rarity==rarity)return i;
    return C_STRIKE;
}
static int neutral_offer(int *exclude,int n,int salt){
    return room_card(C_APOTHEOSIS,G_A_THOUSAND_CUTS,roll_at(run.floor,salt+55)%10<3?R_RARE:R_UNCOMMON,exclude,n,salt);
}
static void mini_start(void){
    memset(&mini,0,sizeof mini);
    mini.first=mini.second=-1;mini.playing=true;mini.attempts=5;
    if(eventId==WHEEL_GAME){
        mini.prize=roll_at(run.floor,1669)%6;
        mini.span=duration(138);
    }else{
        for(int i=0;i<3;i++)mini.cards[i]=room_card(color_first(&run),color_end(&run),i,NULL,0,1270+i);
        mini.cards[3]=room_card(C_APOTHEOSIS,G_A_THOUSAND_CUTS,R_UNCOMMON,NULL,0,1298);
        mini.cards[4]=K_INJURY+roll_at(run.floor,1299)%(K_NORMALITY-K_INJURY+1);
        mini.cards[5]=run.silent==1?G_NEUTRALIZE:run.silent==3?W_ERUPTION:run.silent==2?D_ZAP:C_BASH;
        if(run.difficulty>=15)mini.cards[3]=K_INJURY+roll_at(run.floor,1300)%(K_NORMALITY-K_INJURY+1);
        for(int i=0;i<6;i++)mini.cards[i]=egg(&run,mini.cards[i]);
        for(int i=0;i<6;i++)mini.cards[i+6]=mini.cards[i];
        for(int i=11;i;i--){
            int j=roll_at(run.floor,1300+i)%(i+1),v=mini.cards[i];
            mini.cards[i]=mini.cards[j];mini.cards[j]=v;
        }
    }
    if(eventId!=WHEEL_GAME)sound(S_OPEN);
}
enum {WHEEL_X=160,WHEEL_Y=100};
static void spin_wheel(float speed){
    // Lock the award on entry. The gesture controls direction and inertia only.
    const float tau=6.283185307f;
    float v=fminf(fabsf(speed),.7f);
    int sign=speed<0?-1:1,turns=3+(int)(v*5);
    float arc=fmodf(-mini.prize*tau/6-mini.angle,tau);
    if(sign*arc<0)arc+=sign*tau;
    mini.initial=mini.angle;mini.sweep=arc+sign*turns*tau;
    mini.age=0;mini.span=duration(121+(int)(v*38));
    mini.drag=false;mini.spinning=true;sound(S_OPEN);
}
static void wheel_gesture(u32 k,touchPosition p){
    if((k&KEY_A)||((k&KEY_TOUCH)&&in(p,53,198,214,42))){spin_wheel(.38f);return;}
    int x=(int)p.px-WHEEL_X,y=(int)p.py-WHEEL_Y;
    if(k&KEY_TOUCH){
        int rr=x*x+y*y;
        mini.drag=rr<=104*104||in(p,13,119,62,72);
        mini.lastX=x;mini.lastY=y;mini.travel=0;mini.velocity=0;
        return;
    }
    if(!mini.drag)return;
    if(!(hidKeysHeld()&KEY_TOUCH)){
        mini.drag=false;
        if(mini.travel>=14&&fabsf(mini.velocity)>=.045f)spin_wheel(mini.velocity);
        return;
    }
    int dx=x-mini.lastX,dy=y-mini.lastY;
    int cross=mini.lastX*y-mini.lastY*x,dot=mini.lastX*x+mini.lastY*y;
    int r2=mini.lastX*mini.lastX+mini.lastY*mini.lastY;
    float delta=0;
    if(dx||dy){
        // A straight flick through the hub has no stable tangent.
        if(r2<22*22||x*x+y*y<22*22||(dot<0&&abs(cross)<-dot/2))
            delta=(abs(dx)>abs(dy)?dx:dy)/76.f;
        else delta=atan2f((float)cross,(float)dot);
        if(abs(dx)+abs(dy)>12&&fabsf(delta)<.06f)
            delta=(abs(dx)>abs(dy)?dx:dy)/105.f;
        delta=clamp(delta,-1.4f,1.4f);
        mini.travel+=abs(dx)+abs(dy);
        mini.angle+=delta;
    }
    mini.velocity=mini.velocity*.48f+delta*.52f;
    mini.lastX=x;mini.lastY=y;
}
static int wheel_loss(void){return (run.maxhp*(run.difficulty>=15?15:10))/100;}
static void wheel_finish(void){
    // The pointer is fixed at three o'clock. Prizes follow the printed sectors clockwise.
    mini.playing=false;extraAnswer=(int[]){1,2,3,4,5,6}[mini.prize];
    switch(mini.prize){
    case 0:gain_gold(&run,100*(run.act?run.act:1));break;
    case 1:{
        int id=gen_relic_reward(&run);
        if(id>=0){reset_page(LIST,event_line(-1));give(GOODS_RELIC,id);return;}
        break;}
    case 2:heal_run(&run,run.maxhp);break;
    case 3:acquire_card(&run,K_DECAY);break;
    case 4:
        if(run.deckN>1){purgePrice=0;open_browser(PURGE);return;}
        break;
    case 5:event_damage(wheel_loss());extraAnswer=7;break;
    }
    extra_finish();
}
static bool mini_input(u32 k,touchPosition p){
    if(!mini.playing)return false;
    if(eventId==WHEEL_GAME){
        if(mini.spinning){
            mini.age++;
            float remain=1.f-(float)mini.age/mini.span;
            mini.angle=mini.initial+mini.sweep*(1-remain*remain*remain);
            if(mini.age>=mini.span){
                mini.angle=-mini.prize*1.04719755f;mini.landed=true;mini.spinning=false;sound(S_CARD);
                switch(mini.prize){
                case 0:ui_print(options[0],sizeof options[0],"%s +%d","Золото",100*(run.act?run.act:1));break;
                case 1:case 2:case 3:case 4:wheel_caption(mini.prize);break;
                case 5:ui_print(options[0],sizeof options[0],"%s -%d","ОЗ",wheel_loss());break;
                }}
        }else if(!mini.landed)wheel_gesture(k,p);
        else if((k&KEY_A)||((k&KEY_TOUCH)&&in(p,53,198,214,42)))wheel_finish();
        return true;
    }
    if(mini.second>=0){
        if(++mini.age<mini.span)return true;
        if(mini.cards[mini.first]==mini.cards[mini.second]){
            mini.gone|=1u<<mini.first|1u<<mini.second;
            acquire_card(&run,mini.cards[mini.first]);sound(S_CARD);
            for(int j=0;j<12&&(mini.gone>>mini.cursor&1);j++)mini.cursor=(mini.cursor+1)%12;
        }
        mini.first=mini.second=-1;
        if(!--mini.attempts){
            mini.playing=false;extraAnswer=1;
            if(!mini.gone)ui_print(options[0],sizeof options[0],"0 / 5");
            extra_finish();
        }
        return true;
    }
    if(k&KEY_TOUCH){
        if(p.px<18||p.px>=302||p.py<7||p.py>=232)return true;
        int x=p.px-18,y=p.py-7;
        if(x%71>=55||y%75>=69)return true;
        mini.cursor=y/75*4+x/71;
    }else if(!(k&KEY_A)){
        int dx=(k&KEY_DLEFT)?3:(k&KEY_DRIGHT)?1:0,dy=(k&KEY_DUP)?2:(k&KEY_DDOWN)?1:0;
        mini.cursor=((mini.cursor/4+dy)%3)*4+(mini.cursor+dx)%4;return true;
    }
    int j=mini.cursor;
    if(j==mini.first||(mini.gone>>j&1))return true;
    if(mini.first<0)mini.first=j;
    else{mini.second=j;mini.age=0;mini.span=duration(54);}
    sound(S_HOVER);return true;
}
static bool mini_draw(bool top){
    if(!mini.playing)return false;
    if(top){
        art(scene_bg(),0,0,400,240);box(0,0,400,240,0x070c16,.74f);header();
        panel(10,53,380,177);
        if(eventId==MATCH_GAME&&mini.first>=0){
            int id=mini.cards[mini.second>=0?mini.second:mini.first];
            card_face(NULL,id,24,67,94,132,0);
            fit_text(card_def(id)->name,NULL,0,130,77,(tl_box){242,37,12,19,2,2,TL_LEFT},AMBER,true);
            effect_text(NULL,id,0,130,117,241,75);
        }else{
            art(ALT_ROOM0+eventId-MATCH_GAME,22,72,120,120);
            paint(ROOM_FRAME,22,72,120,120,0,0x142231,1);
            fit_text(event_line(-1),NULL,0,154,84,(tl_box){216,54,13,19,2,2,TL_LEFT},AMBER,true);
            if(eventId==WHEEL_GAME&&mini.landed)
                fit_text(options[0],NULL,0,154,137,(tl_box){214,50,12,16,2,2,TL_LEFT},ICE,true);
            else if(eventId==WHEEL_GAME)
                fit_text(mini.spinning?"Колесо вращается...":"Проведите стилусом по колесу и отпустите.",NULL,0,154,134,(tl_box){214,57,11,15,2,3,TL_LEFT},ICE,true);
            else if(eventId==MATCH_GAME)
                fit_text("Найдите пары. Совпавшие карты попадут в колоду.",NULL,0,154,135,(tl_box){216,54,11,15,3,2,TL_LEFT},WHITE,true);
        }
        if(eventId==MATCH_GAME)center(200,201,15,ICE,"Осталось попыток  %d",mini.attempts);
        return true;
    }
    if(eventId==WHEEL_GAME){
        paint(PRIZE_WHEEL,WHEEL_X-96,WHEEL_Y-96,192,192,mini.angle,0xffffff,1);
        float bob=mini.spinning&&!softFx?.09f*sinf(mini.angle*6):0;
        paint(WHEEL_PIN,244,84,42,33,bob,0xffffff,1);
        if(!mini.spinning&&!mini.landed){
            float sway=softFx?0:sinf(tick*.089f);
            if(!mini.drag)paint(WHEEL_FLICK,23+3*sway,124+3*sway,49,39,.22f+.06f*sway,0xffffff,1);
            button(52,198,216,41,"A  Крутить колесо",true);
        }else if(mini.landed)button(52,198,216,41,"A  Продолжить",true);
        return true;
    }
    for(int i=0;i<12;i++){
        int x=18+i%4*71,y=7+i/4*75;
        if(mini.gone>>i&1){if(i==mini.cursor)reticle(x+26,y+34,34,44,AMBER);continue;}
        if(i==mini.cursor)card_focus(x,y,53,69,0xffdc64);
        if(i==mini.first||i==mini.second)card_face(NULL,mini.cards[i],x,y,53,69,0);
        else{
            paint(ROOM_BACK,x+1,y,51,69,0,i==mini.cursor?0xfffbdb:0xd1d8de,1);
            if(i==mini.cursor)reticle(x+26,y+34,38,50,AMBER);
        }
    }
    return true;
}
