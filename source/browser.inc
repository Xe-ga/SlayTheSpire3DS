// Bottom screen navigation. The master deck is mutated only after smith confirmation.

static int smallBrowser[MAX_PILE],*browserIds=smallBrowser,browserN,browserKind;
static void browser_reserve(int n){
    static int capacity=MAX_PILE;
    if(n<=capacity)return;
    int *ids=realloc(browserIds==smallBrowser?NULL:browserIds,n*sizeof(int));
    if(!ids)abort();
    browserIds=ids;capacity=n;
}
static bool glossaryOpen;
static int libraryHero,gridY,gridStart,gridBase;
static bool gridDrag,thumbDrag;
static int thumbOffset;
static int grid_max(void){return browserN>10?((browserN+4)/5-2)*83:0;}
static int thumb_height(void){return fmaxf(16,162.f*166/(166+grid_max()));}
static int thumb_y(void){return 30+(grid_max()?((162-thumb_height())*gridY+grid_max()/2)/grid_max():0);}
static void grid_input(u32 k,touchPosition p){
    if(k&KEY_TOUCH){
        gridDrag=p.py>=28&&p.py<195;gridStart=p.py;gridBase=gridY;
        thumbDrag=gridDrag&&grid_max()&&p.px>=306;
        if(thumbDrag){
            thumbOffset=(int)p.py-thumb_y();
            if(thumbOffset<0||thumbOffset>=thumb_height())thumbOffset=thumb_height()/2;
        }else if(gridDrag&&p.px<310){
            int i=((p.py-28+gridY)/83)*5+p.px/62;
            if(i<browserN)deckIndex=i;
        }
    }
    if(gridDrag&&((hidKeysHeld()|k)&KEY_TOUCH)){
        if(thumbDrag){
            int travel=162-thumb_height();
            int y=clamp((int)p.py-30-thumbOffset,0,travel);
            if(y!=thumb_y()-30)gridY=(y*grid_max()+travel/2)/travel;
        }else gridY=clamp(gridBase+gridStart-p.py,0,grid_max());
        int row=deckIndex/5;
        if(row*83+42<gridY)row=(gridY+41)/83;
        if(row*83+42>gridY+165)row=(gridY+123)/83;
        deckIndex=clamp(row*5+deckIndex%5,0,browserN-1);
        return;
    }
    if(gridDrag){
        gridY=clamp(((gridY+41)/83)*83,0,grid_max());
        if(deckIndex/5<gridY/83)deckIndex=gridY/83*5+deckIndex%5;
        if(deckIndex/5>gridY/83+1)deckIndex=(gridY/83+1)*5+deckIndex%5;
    }
    deckIndex=clamp(deckIndex,0,browserN-1);
    gridDrag=thumbDrag=false;
    int d=k&KEY_DUP?-5:k&KEY_DDOWN?5:k&KEY_DLEFT?-1:k&KEY_DRIGHT?1:0;
    if(!d)return;
    deckIndex=clamp(deckIndex+d,0,browserN-1);
    int y=deckIndex/5*83;
    gridY=clamp(gridY,y-83,y);sound(S_HOVER);
}
static const Battle *browser_battle(void){
    return deckOpen&&browserKind>=DRAW_PILE&&browserKind<=BURNT_PILE?&bt:NULL;
}
static void unknown_card(int id){
    art(SLATE,0,0,400,240);
    paint(GLOW,105,10,190,190,0,0x7eabc2,.45f);
    art(ROOM_BACK,151,25,98,138);
    if(library_locked(id))art(SELECT_locked,182,76,36,36);
    center(200,184,17,ICE,library_locked(id)?"Заблокировано":"Карта ещё не встречалась");
}
static void grid_draw(void){
    if(!gridDrag)gridY=clamp(gridY,deckIndex/5*83-83,deckIndex/5*83);
    gridY=clamp(gridY,0,grid_max());
    for(int i=gridY/83*5;i<browserN;i++){
        int x=i%5*62+5,y=31+i/5*83-gridY;
        if(y>=195)break;
        if(i==deckIndex)card_focus(x,y,54,76,AMBER);
        if(browserKind==LIBRARY&&library_hidden(browserIds[i])){
            art(ROOM_BACK,x,y,54,76);
            if(library_locked(browserIds[i]))art(SELECT_locked,x+15,y+26,24,24);
            continue;
        }
        card_face(browser_battle(),browserIds[i],x,y,54,76,0);
        if((browserKind>=COPY_CARD&&!selectable(i))||(browserKind==SMITH&&!upgradable(browserIds[i]))||
           ((browserKind==PURGE||browserKind==CHANGE||browserKind==WING_POOL)&&bottled(&run,i)))
            box(x,y,54,76,0x091222,.55f);
    }
    if(grid_max()){
        box(313,30,3,162,0x345160,1);
        box(thumbDrag?310:312,thumb_y(),thumbDrag?9:5,thumb_height(),thumbDrag?ICE:0xe6c47e,1);
    }
    box(0,195,320,45,0x0c1826,1);
}
static void library_page(int hero){
    static const int first[]={0,G_A_THOUSAND_CUTS,D_AGGREGATE,W_ALPHA};
    static const int last[]={C_WOUND,G_SHIV,S_RITUAL_DAGGER,W_BETA};
    gridY=0;gridDrag=thumbDrag=false;libraryHero=hero;
    deckIndex=0;glossaryOpen=true;
    if(hero>=4){
        browserN=0;
        for(int id=0;id<S5_END;id++)if(library_extra(id)==hero)browserIds[browserN++]=id;
        return;
    }
    browserN=last[hero]-first[hero];
    for(int i=0;i<browserN;i++)browserIds[i]=first[hero]+i;
}
static int purgePrice,books[20];
static void stock_books(void){
    bool used[S5_END]={0};
    for(int i=0;i<20;i++){
        int candidates[S5_END],n=0,roll=roll_at(run.floor,800+i)%100;
        int tier=roll<3?R_RARE:roll<40?R_UNCOMMON:R_COMMON;
        for(int pass=0;pass<2&&!n;pass++)for(int j=color_first(&run);j<color_end(&run);j++)
            if(!used[j]&&pool_card(&run,j)&&card_def(j)->rarity<=R_RARE&&(pass||card_def(j)->rarity==tier))candidates[n++]=j;
        if(!n){
            // Recycle prior options only when even the complete pack is too small.
            books[i]=i?books[roll_at(run.floor,900+i)%i]:DECK_OF(&run)[0];
            continue;
        }
        int card=candidates[roll_at(run.floor,900+i)%n];used[card]=true;
        books[i]=egg(&run,card);
    }
}

static const char *browserNames[]={"Колода","Добор","Сброс","Сожжённые","Латоносец","Кузница","Удаление","Замена","Библиотека","Дубликатор","Золотое крыло","Духи костра","Копия","В бутылку","Убрать карту","Преобразить"};
// One level of read-only deck inspection. Never overwrite the pending action.
static int inspectKind,inspectIndexSaved,inspectScroll;
static bool inspectGlossary;
static void open_browser(int kind){
    inspectKind=0;
    const int *src=DECK_OF(&run);
    browserN=run.deckN;
    if(kind==DRAW_PILE){src=DRAW_OF(&bt);browserN=bt.drawN;}
    if(kind==DISCARD_PILE){src=DISC_OF(&bt);browserN=bt.discN;}
    if(kind==BURNT_PILE){src=BURNT_OF(&bt);browserN=bt.burntN;}
    if(kind==LIBRARY)library_page(run.silent);
    if(kind==BOOKS){src=books;browserN=20;}
    browser_reserve(browserN);
    if(kind!=LIBRARY)for(int i=0;i<browserN;i++)browserIds[i]=src[i];
    if(kind==DRAW_PILE&&has_relic(&run,I_FrozenEye)){
        for(int i=0;i<browserN;i++)browserIds[i]=src[browserN-1-i];
    }else if(kind==DRAW_PILE)for(int i=1;i<browserN;i++){
        int j=i,id=browserIds[i];
        while(j&&BASE(browserIds[j-1])>BASE(id)){browserIds[j]=browserIds[j-1];j--;}
        browserIds[j]=id;
    }
    gridY=0;gridDrag=thumbDrag=false;deckOpen=true;browserKind=kind;deckIndex=0;glossaryOpen=kind<=LIBRARY;
}
static void compare_draw(int id){
    art(SLATE,0,0,400,240);
    for(int i=0;i<2;i++){
        int x=i*200,card=i?upgraded(id):id;
        if(!i&&!upgradable(id)&&LEVEL(id))card=BASE(id);
        char name[96];card_title(card,name,sizeof name);
        panel(x+4,4,192,232);
        int titleSize=16;while(titleSize>11&&measure(name,titleSize,false)>176)titleSize--;
        center(x+100,12,titleSize,i?0x93f5a0:AMBER,"%s",name);
        card_face(browser_battle(),card,x+65,35,70,101,0);
        if(!upgradable(id)&&i&&LEVEL(id))center(x+100,139,13,ICE,"Уже улучшена");
        else center(x+100,139,13,ICE,"%s  /  %s",card_type(card),tier_name(card_def(card)->rarity));
        effect_text(browser_battle(),card,target,x+14,160,173,72);
    }
}
#include "glossary.inc"
static void browser_update(u32 k,touchPosition p){
    bool smith=browserKind==SMITH;
    if(browserKind>LIBRARY&&((k&KEY_L)||((k&KEY_TOUCH)&&in(p,4,0,78,28)))){
        int pending=browserKind;
        inspectIndexSaved=deckIndex;inspectScroll=gridY;inspectGlossary=glossaryOpen;
        open_browser(MASTER);inspectKind=pending;return;
    }
    if((k&(KEY_B|KEY_SELECT))||((k&KEY_TOUCH)&&p.py>=196&&p.px<85)){
        if(inspectKind){
            open_browser(inspectKind);deckIndex=inspectIndexSaved;gridY=inspectScroll;
            glossaryOpen=inspectGlossary;return;
        }
        if(browserKind>LIBRARY&&glossaryOpen&&!(k&KEY_SELECT)){glossaryOpen=false;return;}
        if(browserKind>=COPY_CARD){sound(S_REJECT);return;}
        if(st==ST_EVENT&&browserKind>LIBRARY)room_cancel();
        deckOpen=false;return;
    }
    bool piles=st==ST_BATTLE&&browserKind<=BURNT_PILE;
    bool tab=(k&KEY_TOUCH)&&p.py<28&&(p.px<51||p.px>=269);
    if((piles||browserKind==LIBRARY)&&((k&(KEY_L|KEY_R))||tab)){
        int step=((k&KEY_L)||(tab&&p.px<51))?3:1;
        if(browserKind==LIBRARY){
            int pages=slot5_present()?7:6;
            library_page((libraryHero+(step==3?pages-1:1))%pages);
        }
        else open_browser((browserKind+step)%4);
        gridDrag=thumbDrag=false;
        sound(S_HOVER);return;
    }
    if(!browserN)return;
    grid_input(k,p);
    if(browserKind<=LIBRARY){
        if(browserKind==LIBRARY&&library_hidden(browserIds[deckIndex]))return;
        if((k&(KEY_A|KEY_Y))||((k&KEY_TOUCH)&&in(p,152,199,163,39)))glossaryOpen=!glossaryOpen;
        return;
    }
    if((k&KEY_Y)||((k&KEY_TOUCH)&&in(p,224,199,95,39))){glossaryOpen=!glossaryOpen;return;}
    if(browserKind==BOOKS||browserKind==MIRROR_POOL||browserKind==WING_POOL){

        if(!(k&KEY_A)&&!((k&KEY_TOUCH)&&p.py>=196&&p.px>=85&&p.px<223))return;
        int id=browserIds[deckIndex];char name[96];card_title(id,name,sizeof name);
        if(browserKind==WING_POOL){
            if(bottled(&run,deckIndex)||run.deckN<=1){sound(S_REJECT);return;}
            pickedCard=id;remove_card(&run,deckIndex);event_damage(7);
            ui_print(msg,sizeof msg,"Убрана карта %s. Потеряно 7 ОЗ.",name);
        }else{
            if(!acquire_card(&run,id)){sound(S_REJECT);return;}
            ui_print(msg,sizeof msg,"В колоду добавлена карта %s.",name);
        }
        deckOpen=false;sound(S_CARD);
        if(run.hp<=0){eventPending=false;won=false;clear_run();st=ST_OVER;return;}
        exit_choice();return;
    }
    if(browserKind>=COPY_CARD){
        if(!(k&KEY_A)&&!((k&KEY_TOUCH)&&p.py>=196&&p.px>=85&&p.px<223))return;
        if(!selectable(deckIndex)){sound(S_REJECT);return;}
        if(browserKind==COPY_CARD)acquire_card(&run,DECK_OF(&run)[deckIndex]);
        if(browserKind==BOTTLE)run.bottled[relicChoice-I_BottledFlame]=deckIndex+1;
        if(browserKind==CAGE)remove_card(&run,deckIndex);
        if(browserKind==ASTRO){
            DECK_OF(&run)[deckIndex]=upgraded(transformed(&run,DECK_OF(&run)[deckIndex]));replaced[deckIndex]=true;
            if(has_relic(&run,I_CeramicFish))gain_gold(&run,9);
        }
        sound(S_CARD);
        if(--remaining)for(int i=0;i<run.deckN;i++)if(selectable(i)){open_browser(browserKind);deckIndex=i;return;}
        resume_room();return;
    }
    if(browserKind==OFFER_FIRE){
        if((k&KEY_A)||((k&KEY_TOUCH)&&p.py>=196&&p.px>=85&&p.px<223)){
            if(run.deckN<=1||bottled(&run,deckIndex)){sound(S_REJECT);return;}
            int id=DECK_OF(&run)[deckIndex],tier=card_def(id)->rarity;
            pickedCard=id;remove_card(&run,deckIndex);
            if(is_curse(id))take_relic(&run,I_SpiritPoop);
            else if(tier==R_RARE){run.maxhp+=10;heal_run(&run,run.maxhp);}
            else if(tier==R_UNCOMMON)heal_run(&run,run.maxhp);
            else if(tier!=R_STARTER)heal_run(&run,5);
            if(run.hp>run.maxhp)run.hp=run.maxhp;
            deckOpen=false;sound(S_CARD);exit_choice();
        }
        return;
    }
    if(browserKind==PURGE||browserKind==CHANGE){
        if((k&KEY_A)||((k&KEY_TOUCH)&&p.py>=196&&p.px>=85&&p.px<223)){
            if(bottled(&run,deckIndex)){sound(S_REJECT);return;}
            if(shop&&browserKind==PURGE){
                if(!purchase(&run,&merchant,13,deckIndex)){sound(S_REJECT);return;}
                thank_customer();
                deckOpen=false;sound(S_CARD);return;
            }
            if(st==ST_EVENT&&!room_select(deckIndex))return;
            if(browserKind==CHANGE){
                if(BASE(DECK_OF(&run)[deckIndex])==K_PARASITE&&run.maxhp>3){run.maxhp-=3;if(run.hp>run.maxhp)run.hp=run.maxhp;}
                DECK_OF(&run)[deckIndex]=egg(&run,transformed(&run,DECK_OF(&run)[deckIndex]));
                if(has_relic(&run,I_CeramicFish))gain_gold(&run,9);
            }
            else if(run.deckN>1&&run.gold>=purgePrice){
                pickedCard=DECK_OF(&run)[deckIndex];run.gold-=purgePrice;remove_card(&run,deckIndex);
            }else{sound(S_REJECT);return;}
            if(st==ST_EVENT)room_paid();
            deckOpen=false;sound(S_CARD);exit_choice();
        }
        return;
    }
    if((k&KEY_A)||((k&KEY_TOUCH)&&p.py>=196&&p.px>=85&&p.px<223)){
        if(!smith)return;
        if(!upgradable(DECK_OF(&run)[deckIndex])){sound(S_REJECT);return;}
        if(st==ST_EVENT)room_paid();
        int id=DECK_OF(&run)[deckIndex]=upgraded(DECK_OF(&run)[deckIndex]);
        ui_print(msg,sizeof msg,"Улучшена карта %s.",card_def(id)->name);
        deckOpen=false;sound(S_CARD);exit_choice();
    }
}
static void deck_draw(void){
    bool smith=browserKind==SMITH;
    if(browserN)grid_draw();
    bool tabs=browserKind==LIBRARY||(st==ST_BATTLE&&browserKind<=BURNT_PILE);
    box(0,0,320,28,0x0b1620,1);
    paint(DAY29_BAR,6,1,308,26,0,0x244353,.94f);
    if(tabs){
        button(4,0,46,28,"L",false);button(270,0,46,28,"R",false);
    }
    const char *title=browserKind==LIBRARY&&libraryHero==6?(S5_TXT_NAME):
        browserKind==LIBRARY&&libraryHero==5?"Проклятия и статусы":
        browserKind==LIBRARY&&libraryHero==4?"Бесцветные":
        browserKind==LIBRARY&&libraryHero==3?"Созерцательница":browserKind==LIBRARY&&libraryHero==2?"Дефект":browserKind==LIBRARY&&libraryHero?"Безмолвная":browserNames[browserKind];
    if(browserKind>LIBRARY)keyed_button(4,0,78,28,'L',"Колода",false);
    int start=browserKind>LIBRARY?83:tabs?52:12;
    fit_text(title,NULL,0,start,5,(tl_box){browserKind>LIBRARY?147:246-2*start,19,10,16,1,1,TL_CENTER},AMBER,true);
    box(browserKind>LIBRARY?233:249-start,6,1,16,0x8db5bf,.58f);
    center(browserKind>LIBRARY?273:285-start,7,13,WHITE,"%d / %d",browserN?deckIndex+1:0,browserN);
    if(!browserN)center(160,110,18,WHITE,"Пусто");
    if(browserKind>LIBRARY&&browserN)button(224,199,95,39,glossaryOpen?"Y  Сравнить":"Y  Подробнее",true);
    if(browserKind>=COPY_CARD){
        center(44,210,13,ICE,"Ещё %d",remaining);
        button(85,199,137,39,"A  Выбрать",selectable(deckIndex));return;
    }
    button(2,199,82,39,"B  Назад",false);
    if(browserKind==BOOKS||browserKind==MIRROR_POOL||browserKind==WING_POOL)
        button(85,199,137,39,browserKind==WING_POOL?"A  Удалить":browserKind==BOOKS?"A  Взять":"A  Копировать",true);
    else if(browserKind==OFFER_FIRE)button(85,199,137,39,"A  Отдать",true);
    else if(browserKind==PURGE||browserKind==CHANGE)button(85,199,137,39,browserKind==PURGE?"A  Удалить":"A  Заменить",true);
    else if(browserN&&browserKind<=LIBRARY&&(browserKind!=LIBRARY||!library_hidden(browserIds[deckIndex])))button(152,199,163,39,glossaryOpen?"Y  Сравнить":"Y  Подробнее",true);
    else if(smith&&browserN)button(85,199,137,39,"A  Улучшить",upgradable(browserIds[deckIndex]));

}
static int camp_actions(int ids[6]){
    int n=2;ids[0]=ids[1]=-1;
    if(keys_enabled()&&!(run.seenEvents&RUBY))ids[n++]=-2;
    if(has_relic(&run,I_PeacePipe)&&run.deckN>1)ids[n++]=I_PeacePipe;
    if(has_relic(&run,I_Shovel))ids[n++]=I_Shovel;
    if(has_relic(&run,I_Girya)&&run.count[I_Girya]<3)ids[n++]=I_Girya;
    return n;
}
static const char *const ruleTips[RULE_COUNT];
static bool smith_blocked(void){
    return has_relic(&run,I_FusionHammer)||daily_has(&run,MOD_MIDAS);
}
static int rest_cost(void){
    return daily_has(&run,MOD_NIGHT)?(run.maxhp>5?5:run.maxhp-1):0;
}
static int rest_amount(void){
    if(has_relic(&run,I_MarkOfBloom))return 0;
    int cap=run.maxhp-rest_cost();
    int n=daily_has(&run,MOD_NIGHT)?cap:run.maxhp*3/10+15*has_relic(&run,I_RegalPillow);
    if(run.hp>=cap)return 0;
    return n>cap-run.hp?cap-run.hp:n;
}
// Commit only after a successful choice. The deck picker can still be cancelled.
static void finish_camp(void){
    campReward=false;campSpent=true;campEnd=tick;
    st=ST_CAMP;shop=deckOpen=false;
}
static bool camp_ready(void){
    return tick-campEnd>=(unsigned)duration(48)&&!upgradeFx.n;
}
static void camp_update(u32 k,touchPosition p){
    if(campSpent){
        if(camp_ready()&&((k&KEY_A)||((k&KEY_TOUCH)&&in(p,57,175,206,50)))){
            msg[0]=0;enter_map();
        }
        return;
    }
    int ids[6],n=camp_actions(ids);
    if(n==2&&has_relic(&run,I_CoffeeDripper)){
        bool smith=false;
        if(!smith_blocked())for(int i=0;i<run.deckN;i++)if(upgradable(DECK_OF(&run)[i])){smith=true;break;}
        if(!smith){campSel=-1;finish_camp();return;}
    }
    if(k&(KEY_DLEFT|KEY_DUP))campSel=(campSel+n-1)%n;
    if(k&(KEY_DRIGHT|KEY_DDOWN))campSel=(campSel+1)%n;
    if(k&KEY_TOUCH){
        if(n==2&&in(p,76,197,168,37)){camp_update(KEY_A,p);return;}
        if(!in(p,7,35,306,n==2?90:164))return;
        int next=p.py>=126&&n>2?2+p.px*(n-2)/320:p.px>=160;
        if(next!=campSel){campSel=next;sound(S_HOVER);return;}
    }else if(!(k&KEY_A))return;
    if(campSel>=2){
        int action=campAction=ids[campSel];
        if(action==-2){run.seenEvents|=RUBY;strcpy(msg,"Получен рубиновый ключ");sound(S_CARD);finish_camp();return;}
        if(action==I_PeacePipe){purgePrice=0;open_browser(PURGE);return;}
        if(action==I_Girya){run.count[I_Girya]++;finish_camp();return;}
        campReward=true;reset_page(LIST,"Раскопки");give(GOODS_RELIC,gen_relic_reward(&run));return;
    }
    if(campSel){
        if(!smith_blocked())for(int i=0;i<run.deckN;i++)if(upgradable(DECK_OF(&run)[i])){open_browser(SMITH);deckIndex=i;return;}
        sound(S_REJECT);return;
    }
    if(has_relic(&run,I_CoffeeDripper)){sound(S_REJECT);return;}
    int hp=rest_amount();
    run.maxhp-=rest_cost();
    run.hp+=hp;
    if(run.hp>run.maxhp)run.hp=run.maxhp;
    ui_print(msg,sizeof msg,"Отдых восстановил %d ОЗ.",hp);
    if(has_relic(&run,I_DreamCatcher)){campReward=true;reset_page(LIST,"Ловец снов");offer_cards(ROOM_NORMAL,0);return;}
    finish_camp();
}
static void camp_draw(bool top){
    if(top){
        int stage=run.act<2?0:run.act-1;
        float t=campSpent?clamp((tick-campEnd)/(float)duration(40),0,1):0;
        float heat=1-t*t*(3-2*t);
        backdrop(REST_SCENE0+stage);
        if(heat>0){
            paint(GLOW,131,33,295,251,0,0xffa43d,(.65f+.09f*sinf(tick*.055f))*heat);
            for(int i=0;i<5;i++){
                float h=(102-abs(i-2)*19+6*sinf(tick*.044f+i))*heat;
                paint(FIRE0+(tick/10+i)%6,206+i*23,187-h,60,h,.13f*(i-2),i%2?0xff982c:0xffcf52,.83f*heat);
            }
            for(int i=0;i<11;i++){
                int age=(tick/2+17*i)%109;
                paint(GLOW,246+i*7+9*sinf(.05f*age+i),166-age,8,8,0,0xffbe44,(1-age/110.f)*heat);
            }
        }
        if(t>0){
            float pulse=.84f+.16f*sinf(.061f*tick);
            if(!softFx)additive_blend(true);
            paint(GLOW,222,155,130,66,0,0xff621a,t*.75f*pulse);
            paint(GLOW,249,167,68,39,0,0xffbe24,t*pulse);
            if(!softFx)additive_blend(false);
            for(int i=0;i<4;i++){
                float u=((tick-campEnd+24*i)%96)/96.f,d=26+44*u;
                paint(FX_env_smoke1+i%3,281+12*sinf(i+u*4)-d*.5f,188-u*78-d*.5f,d,d,u+i,0xb6c1ce,t*.28f*sinf(u*3.14159f));
            }
        }
        if(t>0)art(slot5_run(&run)?HM_REST_DARK:run.silent==3?REST_DARK3:REST_DARK0+run.silent,0,76,180,164);
        if(heat>0)paint(slot5_run(&run)?HM_REST_LIT:run.silent==3?REST_LIT3:REST_LIT0+run.silent,0,76,180,164,0,0xffffff,heat);
        header();
        if(!campSpent)center(200,47,19,AMBER,"У костра");
        return;
    }
    art(SITE_BG,0,0,320,240);
    if(campSpent){
        box(0,0,320,240,0x100b12,.48f);
        int icon=campSel==1?SITE_smith:SITE_sleep;
        if(campSel>=2){
            int id=campAction;
            icon=id==-2?SITE_recall:id==I_PeacePipe?SITE_toke:id==I_Shovel?SITE_dig:SITE_train;
        }
        if(campSel>=0)paint(icon,112,36,96,63,0,0xffffff,.96f);
        const char *summary=msg[0]?msg:campAction>=0?RELICS[campAction].name:"У костра";
        fit_text(summary,NULL,0,17,106,(tl_box){286,65,11,17,2,3,TL_CENTER},WHITE,true);
        if(camp_ready())button(57,175,206,50,"A   К карте",true);
        return;
    }
    bool can=false;for(int i=0;i<run.deckN;i++)can|=upgradable(DECK_OF(&run)[i]);
    can&=!smith_blocked();
    center(160,8,20,0xfff8de,"Чем заняться?");
    for(int i=0;i<2;i++){
        int x=41+133*i;
        bool active=i==campSel;
        if(active){
            paint(GLOW,x-28,1,161,130,0,0xffdc42,1);
            paint(SITE_outline,x-7,30,120,80,0,0xffd442,1);
        }
        paint(SITE_sleep+i,x,36,106,68,0,(i?!can:has_relic(&run,I_CoffeeDripper))?0x777777:0xffffff,1);
        center(x+53,105,16,active?0xffcc48:0xfff8de,i?"Кузница":"Отдых");
    }
    int ids[6],n=camp_actions(ids);
    for(int i=2;i<n;i++){
        int w=320/(n-2);
        int x=w*(i-2)+w/2;
        int icon=ids[i]==-2?SITE_recall:ids[i]==I_PeacePipe?SITE_toke:ids[i]==I_Shovel?SITE_dig:SITE_train;
        if(campSel==i)paint(SITE_outline,x-40,124,80,54,0,0xffda54,1);
        art(icon,x-35,128,70,46);
        center(x,176,13,campSel==i?AMBER:WHITE,ids[i]==-2?"Вспомнить":ids[i]==I_PeacePipe?"Удаление":ids[i]==I_Shovel?"Раскопки":"Тренировка");
    }
    const char*label=campSel>1?(ids[campSel]==-2?"Получить рубиновый ключ":RELICS[ids[campSel]].name):campSel?(can?"Улучшить одну карту":"Кузница недоступна"):has_relic(&run,I_CoffeeDripper)?"Отдых недоступен":"Восстановить %d ОЗ";
    if(!campSel&&rest_cost()&&!has_relic(&run,I_CoffeeDripper)){
        int y=n>2?199:162;
        center(160,y-5,14,WHITE,label,rest_amount());
        fit_text(ruleTips[MOD_NIGHT],NULL,0,8,y+11,(tl_box){304,28,9,12,1,2,TL_CENTER},0xffa88a,true);
    }else center(160,n>2?199:162,15,0xfff2d0,label,rest_amount());
    if(n==2)button(76,197,168,37,"A   Подтвердить",true);
}
