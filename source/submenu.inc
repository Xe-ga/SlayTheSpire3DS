static bool subpage(void){return overlay>=MODES&&overlay<=ABOUT_GAME;}
static const char *const subTitles[]={"Обычный","Забег дня","Свой забег","Карты","Реликвии","Зелья","Общие","Управление","Титры"};
static void sub_draw(bool top){
    if(overlay==ABOUT_GAME){credits_draw(top);return;}
    int group=overlay-MODES;
    int id=group*3+menuSel;
    float t=clamp((menuClock-panelAt)/14.f,0,1);
    int shift=roundf(30*(1-t)*(1-t));
    if(top){
        title_reveal();
        box(0,0,400,240,0x08101c,.59f);
        center(200,13,20,AMBER,group==0?"Выберите режим":group==1?"Справочник":"Настройки");
        art(SUB_standard+id,118,48+shift,164,103);
        art(UI_RIM,114,44+shift,172,111);
        const char *tip=id==0?"Обычный забег":id==1?"Один герой и код на весь день. Без сети.":id==2?"Выберите правила, код и героя.":subTitles[id];
        fit_text(tip,NULL,0,30,164,(tl_box){340,36,11,16,1,2,TL_CENTER},WHITE,true);
        if(id==1)center(200,205,15,AMBER,"%s   %08X",tr(hero_label(daily_seed()%4)),daily_seed());
        else center(200,208,14,ICE,"Забеги   %u       Победы   %u",journal.total,journal.wins);
        return;
    }
    art(MENU_GROUND,0,0,320,240);box(0,0,320,240,0x071323,.60f);
    for(int i=0;i<3;i++){
        bool active=menuSel==i;
        int x=5+105*i,y=19+shift+(active?0:9);
        paint(SUB_PANEL,x,y,100,161,0,active?0xffe9b7:0x99bfd3,active?1:.82f);
        const char *caption=group?subTitles[3*group+i]:PATCH_TEXT.modes[i];
        tl_box bounds={92,34,9,15,1,2,TL_CENTER};
        tl_result label=fit_text(caption,NULL,0,0,0,bounds,WHITE,false);
        fit_text(caption,NULL,0,x+4,y+23-label.height/2,bounds,active?AMBER:WHITE,true);
        art(SUB_standard+group*3+i,x+8,y+44,84,53);
        art(UI_RIM,x+6,y+42,88,58);
        if(active)art(PAD_A,x+39,y+108,22,22);
    }
    button(7,199,92,36,"B  Назад",false);
    button(167,199,146,36,"A  Выбрать",true);
}
static void sub_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    if((k&(KEY_B|KEY_START))||(tap&&p.py>=195&&p.px<(overlay==ABOUT_GAME?119:106))){
        if(overlay==ABOUT_GAME&&st==ST_OVER)change_menu(NO_MENU);
        else if(overlay==ABOUT_GAME){change_menu(PREFERENCES);menuSel=2;}
        else{parent=NO_MENU;variant=0;useSeed=ascend=false;change_menu(NO_MENU);}
        return;
    }
    if(overlay==ABOUT_GAME){credits_move(k,p);return;}
    if(k&(KEY_DLEFT|KEY_DRIGHT|KEY_L|KEY_R)){
        menuSel=(menuSel+((k&(KEY_DLEFT|KEY_L))?2:1))%3;sound(S_HOVER);
    }
    if(tap&&p.py>=16&&p.py<195){
        int i=clamp(((int)p.px-5)/105,0,2);
        if(!in(p,5+105*i,19+(menuSel==i?0:9),100,161))return;
        if(i!=menuSel){
            menuSel=i;sound(S_HOVER);
            if(overlay!=MODES)return;
        }
    }else if(!(k&KEY_A)&&!(tap&&p.py>=195&&p.px>=167))return;
    if(overlay==MODES){
        if(selectedSilent==4)selectedSilent=0;
        variant=menuSel;ascend=false;useSeed=variant==1;
        if(variant==2){customEditor=true;ruleIndex=seedLevel=digit=0;customRules=0;seedValue=mix(menuClock^day_number());change_menu(RULES);return;}
        if(variant==1)select_today();
        else if(!hero_open(selectedSilent))selectedSilent=0;
        change_menu(HERO_PICK);
    }else if(overlay==CATALOG){
        if(!menuSel){change_menu(NO_MENU);open_browser(LIBRARY);}
        else{archivePotions=menuSel==2;archiveGroup=archiveIndex=0;change_menu(COLLECTION);}
    }else change_menu(menuSel==0?OPTIONS:menuSel==1?CONTROLS:ABOUT_GAME);
}
#include "item_hints.inc"
static void dismiss_hints(unsigned mask){
    seenHints|=mask;
    run.hints&=~mask;
    tutorial=0;
    save_options();
}
static void hint_update(u32 k,touchPosition p){
    if(tutorial==ITEM_TUTORIAL){
        if((k&(KEY_A|KEY_B))||((k&KEY_TOUCH)&&in(p,65,201,190,38))){
            unsigned mask=pendingHints[0].flag;
            if(--pendingHintN)pendingHints[0]=pendingHints[1];
            dismiss_hints(mask);
            sound(S_CLICK);
        }
        return;
    }
    if((k&KEY_B)||((k&KEY_TOUCH)&&in(p,13,194,135,40))){
        dismiss_hints(3u);return;
    }
    if(tutorial>2&&(k&(KEY_L|KEY_DLEFT))){tutorial--;return;}
    if((k&(KEY_A|KEY_R|KEY_DRIGHT))||((k&KEY_TOUCH)&&in(p,160,194,148,40))){
        if(tutorial>=2&&tutorial<4)tutorial++;
        else dismiss_hints(tutorial==1?1u:2u);
    }
}
static bool hint_draw(void){
    if(tutorial==ITEM_TUTORIAL)return item_hint_draw();
    static const char *pages[]={"Побеждайте врагов с помощью карт в своей руке! Чтобы разыгрывать карты, нужна Энергия. Когда карты кончатся — завершите свой ход. В начале следующего хода вы возьмёте новые карты, и ваша энергия восстановится.","Когда враг собирается атаковать, разыгрывайте оборонительные карты, чтобы получить Защиту. Защита снижает получаемый урон, но исчезает в начале следующего хода.","Во время своего хода вы можете видеть Намерения врагов над их головами. Если враг собирается вас атаковать, не забудьте набрать Защиты!"};
    bool battle=tutorial>=2;
    art(SLATE,0,0,320,240);
    panel(5,5,310,184);
    art(UI_SCROLL,46,2,228,35);
    center(160,11,16,AMBER,"Обучение");
    if(battle){
        if(tutorial==2){
            int orb=run.silent==3?ORB_W0:run.silent==2?ORB_BLUE1:run.silent?ORB_GREEN1:ORB1;
            for(int i=0;i<5;i++)art(orb+i,20,9,25,25);
            art(run.silent==3?ORB_W4:run.silent==2?BLUE_GLASS:run.silent?ORB_GREEN6:RED_GLASS,20,9,25,25);
        }else art(tutorial==3?SHIELD:SWORD,23,10,23,23);
        center(282,14,13,ICE,"%d / 3",tutorial-1);
    }
    const char *body=battle?pages[tutorial-2]:"Выберите связанную комнату. SELECT открывает режим рисования.";
    tl_box area={284,112,9,15,2,10,TL_CENTER};
    tl_result lines=fit_text(body,NULL,0,0,0,area,WHITE,false);
    fit_text(body,NULL,0,18,40+(112-lines.height)/2,area,WHITE,true);

    if(tutorial==2)fit_text("Выберите карту. Атака требует второго нажатия для выбора цели.",NULL,0,14,156,(tl_box){292,29,9,12,1,2,TL_CENTER},ICE,true);
    if(tutorial==3)key_hint(160,162,277,13,ICE,swapXY?"Y  Конец хода":"X  Конец хода");
    if(tutorial==4){art(PAD_LB,106,160,18,18);center(160,163,13,ICE,"Цель");art(PAD_RB,196,160,18,18);}
    button(13,194,135,40,"B  Пропустить",false);
    button(160,194,148,40,tutorial==4?"A  Понятно":"A  Дальше",true);
    return lines.consumed==strlen(tr(body));
}
