static const char *const ruleNames[RULE_COUNT]={
    "Наследство",
    "Блеск",
    "Полёт",
    "Смертоносность",
    "Двоичный код",
    "Лепра",
    "Капитал",
    "Четыре туза",
    "Разноцветье",
    "Прилив сил",
    "Свирепость",
    "Хрупкость",
    "Звёздный состав",
    "Специализация",
    "Химера",
    "Сумасшествие",
    "Бесцветные карты",
    "Искривление времени",
    "Ясное будущее",
    "Раритет",
    "Проклятая вылазка",
    "Опасные тайны",
    "Мидас",
    "Ночные кошмары",
    "Красные карты",
    "Зелёные карты",
    "Синие карты",
    "Фиолетовые карты",
    "Барахольщик",
    "Управляемый хаос",
    "Сезон охоты",
    "Отбор",
    "Запечатанная колода"
};
static const char *const ruleTips[RULE_COUNT]={
    "Начните с редкой реликвией.",
    "Вместо стартовых карт получите все редкие карты героя.",
    "Можно выбрать любую комнату следующего этажа.",
    "У всех участников боя +3 Силы.",
    "В наградах на одну карту меньше.",
    "В каждой комнате теряете 1 макс. ОЗ. Начинайте бой с 5 ед. Панциря.",
    "Начните с 250 дополнительными монетами.",
    "Получите четыре одинаковые бесплатные атаки своего героя.",
    "В наградах карты всех цветов. Минимум одно место для сфер.",
    "Каждый ход берите ещё одну карту.",
    "Враги начинают бой с +2 Силы.",
    "Начните бой с 2 Хрупкости.",
    "Добавьте к начальной колоде 5 бесцветных карт.",
    "Добавьте к начальной колоде 5 копий одной случайной карты.",
    "Вместо стартовой колоды получите 10 карт четырёх героев.",
    "Вместо стартовой колоды получите 50 случайных карт.",
    "После боя среди наград могут появляться бесцветные карты.",
    "У всех врагов Медлительность. Каждая сыгранная карта усиливает урон следующих атак на 10% до конца хода.",
    "В каждом акте только один путь.",
    "Обычные враги оставляют реликвию вместо карт.",
    "Вместо стартовой реликвии получите Проклятый ключ, Амулет из тёмного камня и Куклу ду-ву. За победу над боссом получите проклятие.",
    "В тайных комнатах можно встретить элиту. Сокровища попадаются чаще.",
    "Враги оставляют втрое больше золота. Кузница у костра недоступна.",
    "Отдых у костра полностью восстанавливает ОЗ, но отнимает 5 макс. ОЗ.",
    "Красные карты появляются в наградах и у торговца.",
    "Зелёные карты появляются в наградах и у торговца.",
    "Синие карты появляются в наградах и у торговца.",
    "Фиолетовые карты появляются в наградах и у торговца.",
    "При получении карты добавьте ещё две копии. Торговец больше не удаляет карты.",
    "Начните с Ледяным глазом. В начале каждого хода 10 случайных карт уходят под стопку добора.",
    "На карте больше элитных врагов. Они оставляют редкие карты и чаще дают ценные реликвии.",
    "Соберите стартовую колоду. Выберите одну карту из трёх 15 раз.",
    "Выберите 10 карт из 30 для стартовой колоды."
};
static const char *const badgeNames[BADGE_COUNT]={
    "Первый удар",
    "Охотник",
    "Рубеж",
    "Неуловимый",
    "Казначей",
    "Коллекционер",
    "Комбинация",
    "Сокрушение",
    "Вершина",
    "Последний удар",
    "Возвышение 20",
    "Четыре пути"
};
static const char *const badgeTips[BADGE_COUNT]={
    "Победите врага.",
    "Победите элиту.",
    "Победите босса.",
    "Победите босса без потери ОЗ.",
    "Заработайте 1000 золота за забег.",
    "Соберите 20 реликвий за забег.",
    "Сыграйте 20 карт за один ход.",
    "Нанесите 99 урона одним ударом.",
    "Выиграйте обычный забег.",
    "Победите Сердце.",
    "Победите на 20-м возвышении.",
    "Выиграйте каждым из четырёх героев."
};

static int rule_art(int id){return id<12?MOD29_0+id:id<24?MOD32_0+id-12:MOD33_0+id-24;}
enum { RULE_PAGE=12, RULE_PAGES=(RULE_COUNT+RULE_PAGE-1)/RULE_PAGE };
static int dayFocus;
static int next_rule(RuleMask mask,int current,int dir){
    if(!mask)return 0;
    for(int j=0;j<RULE_COUNT;j++){
        current=(current+dir+RULE_COUNT)%RULE_COUNT;
        if(mask&RULE_BIT(current))return current;
    }
    return 0;
}
static void select_today(void){
    selectedDay=day_number();seedValue=seed_for_day(selectedDay);
    selectedSilent=seedValue%4;variant=1;useSeed=true;chosenLevel=dayFocus=0;
}
static unsigned day_remaining(void){
#ifdef UI_TEST
    return 32756;
#else
    return 86400u-(unsigned)(osGetTime()/1000u%86400u);
#endif
}
static void day_date(char out[16],unsigned day){
    unsigned year=1900,month=0;
    unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(day>3652424u){*out=0;return;}
    for(;;year++){
        days[1]=28+(!(year%4)&&((year%100)||!(year%400)));
        if(day<337+days[1])break;
        day-=337+days[1];
    }
    while(month<11&&day>=days[month])day-=days[month++];
    snprintf(out,16,"%02u.%02u.%04u",day+1,month+1,year);
}
static void day_title(int x,int y,unsigned day){
    DailyScore *d=day_score(day,false);
    char date[16];day_date(date,day);
    center(x,y,14,AMBER,"%s    %s %u    %s %u",date,tr("Зачёт"),d?d->ranked:0,tr("Попытки"),d?d->attempts:0);
}
static bool daily_focus(u32 k,touchPosition p){
    int j=dayFocus;
    if(k&(KEY_DLEFT|KEY_L|KEY_DUP))j=(j+2)%3;
    else if(k&(KEY_DRIGHT|KEY_R|KEY_DDOWN))j=(j+1)%3;
    else if((k&KEY_TOUCH)&&p.py<121)j=p.px*3/320;
    else return false;
    if(j!=dayFocus)sound(S_HOVER);
    dayFocus=j;return true;
}
static void rule_detail(int rule,int y){
    box(0,y,400,240-y<91?240-y:91,0x071421,.87f);
    paint(DAY29_DIV,12,y-2,376,5,0,0x92ccda,.82f);
    paint(GLOW,6,y+4,78,78,0,0x59dedd,.55f);
    art(rule_art(rule),18,y+18,52,52);
    fit_text(ruleNames[rule],NULL,0,82,y+9,(tl_box){301,22,10,18,1,1,TL_LEFT},AMBER,true);
    fit_text(ruleTips[rule],NULL,0,82,y+33,(tl_box){301,53,9,14,1,5,TL_LEFT},WHITE,true);
}
static void daily_draw(bool top){
    unsigned remain=day_remaining();
    DailyScore*d=day_score(selectedDay,false);
    bool played=d&&d->attempts;
    if(top){
        char date[16];day_date(date,selectedDay);
        art(selectedSilent==3?WATCH_PORTRAIT:selectedSilent==2?DEFECT_TITLE:selectedSilent?SILENT_TITLE:IRON_TITLE,0,0,400,240);
        for(int j=0;j<32;j++)box(j*8,0,8,240,0x040711,.8f*clamp((32-j)/15.f,0,1));
        art(UI_SCROLL,3,1,216,37);
        fit_text("Забег дня",NULL,0,20,10,(tl_box){176,22,10,18,1,1,TL_CENTER},AMBER,true);
        center(109,43,14,WHITE,"%s    %s",date,tr("Без сети"));
        fit_text(hero_label(selectedSilent),NULL,0,18,65,(tl_box){202,25,13,21,1,1,TL_LEFT},AMBER,true);
        art(DAY29_TIME,16,96,20,20);
        fit_text("До смены",NULL,0,41,97,(tl_box){88,18,9,14,1,1,TL_LEFT},ICE,true);
        text(132,97,.49f,ICE,0,"%02u:%02u:%02u",remain/3600,remain/60%60,remain%60);
        text(19,121,.44f,WHITE,0,"Код забега   %08X",seedValue);
        rule_detail(daily_rule(seedValue,dayFocus),145);
        return;
    }
    art(SLATE,0,0,320,240);
    art(PAD_LB,15,4,19,19);art(PAD_RB,286,4,19,19);
    center(160,5,15,ICE,"Выберите правило для подсказки");
    for(int j=0;j<3;j++){
        int rule=daily_rule(seedValue,j),x=5+105*j,y=25+(j==dayFocus?0:5);
        bool on=j==dayFocus;
        if(on){
            paint(GLOW,x-14,y-17,128,137,0,0xffbf60,.83f+.1f*sinf(menuClock*.06f));
            paint(DAY29_DIV,x+2,y+88,96,6,0,0xffcb66,1);
        }
        paint(SUB_PANEL,x,y,100,91,0,on?0xffdda0:j==2?0xdc9592:0x9ecad8,on?1:.85f);
        int size=on?47:40;
        art(rule_art(rule),x+(100-size)/2,y+6,size,size);
        fit_text(ruleNames[rule],NULL,0,x+3,y+53,(tl_box){94,32,9,14,1,3,TL_CENTER},on?AMBER:WHITE,true);
    }
    art(DAY29_DIV,24,124,272,6);
    if(played){
        center(160,133,14,AMBER,"%s %u    %s %u",tr("Зачёт"),d->ranked,tr("Попытки"),d->attempts);
        if(d->attempts>1)center(160,153,13,WHITE,"Лучший результат тренировок   %u",d->practice);
        else center(160,153,13,WHITE,"Повторные попытки идут вне зачёта");
    }else{
        center(160,133,14,AMBER,"В зачёт идёт только первая попытка");
        center(160,153,13,WHITE,"Герой и три правила меняются в полночь");
    }
    center(160,173,13,ICE,"Без прогресса и достижений");
    button(5,196,97,39,"B  Назад",false);
    button(108,196,206,39,played?"A  Тренировка":"A  В путь",true);
}
static void rules_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH,foot=tap&&p.py>=196;
    if((k&(KEY_B|KEY_START))||(foot&&p.px<96)){change_menu(MODES);return;}
    if((k&KEY_X)||(foot&&p.px>=96&&p.px<201)){digit=0;change_menu(SEED_ENTRY);return;}
    if((k&KEY_R)||(foot&&p.px>=201)){
        useSeed=true;variant=2;change_menu(HERO_PICK);preview_level(seedLevel);return;
    }
    if(k&KEY_Y){customRules=0;sound(S_CLICK);return;}
    if((k&KEY_L)||(tap&&in(p,0,0,67,22))){
        int next=(ruleIndex/RULE_PAGE+1)%RULE_PAGES*RULE_PAGE+ruleIndex%RULE_PAGE;
        ruleIndex=next<RULE_COUNT?next:RULE_COUNT-1;sound(S_HOVER);return;
    }
    if((k&(KEY_DLEFT|KEY_DRIGHT))&&(ruleIndex^1)<RULE_COUNT)ruleIndex^=1;
    if(k&KEY_DDOWN)ruleIndex=ruleIndex+2<RULE_COUNT?ruleIndex+2:ruleIndex%2;
    if(k&KEY_DUP)ruleIndex=ruleIndex>=2?ruleIndex-2:RULE_COUNT-1-ruleIndex;
    if(tap&&p.py>=22&&p.py<190){
        int col=p.px>=160;
        int touched=ruleIndex/RULE_PAGE*RULE_PAGE+2*((p.py-22)/28)+col;
        if(touched>=RULE_COUNT)return;
        ruleIndex=touched;
        if(in(p,9+157*col,26+28*((p.py-22)/28),18,18))k|=KEY_A;
        else{sound(S_HOVER);return;}
    }
    if(k&KEY_A){
        RuleMask bit=RULE_BIT(ruleIndex);
        // A deck can only be replaced once, and Flight needs branching paths.
        RuleMask groups[]={
            RULE_BIT(DAILY_SHINY)|RULE_BIT(MOD_CHIMERA)|RULE_BIT(MOD_INSANITY)|RULE_BIT(MOD_DRAFT)|RULE_BIT(MOD_SEALED),
            RULE_BIT(MOD_DRAFT)|RULE_BIT(MOD_SEALED)|RULE_BIT(MOD_SPECIALIZED)|RULE_BIT(MOD_FAMILY),
            RULE_BIT(MOD_DRAFT)|RULE_BIT(MOD_SEALED)|RULE_BIT(MOD_ALLSTAR),
            RULE_BIT(DAILY_FLIGHT)|RULE_BIT(MOD_SINGLE_PATH),
            RULE_BIT(MOD_DIVERSE)|RULE_BIT(MOD_RED)|RULE_BIT(MOD_GREEN)|RULE_BIT(MOD_BLUE)|RULE_BIT(MOD_PURPLE)
        };
        if(!(customRules&bit))for(unsigned j=0;j<sizeof groups/sizeof *groups;j++)
            if(groups[j]&bit)customRules&=~groups[j];
        customRules^=bit;sound(S_CLICK);
    }else if(k&(KEY_DLEFT|KEY_DRIGHT|KEY_DUP|KEY_DDOWN))sound(S_HOVER);
}
static int detail_pages(void){
    const RunResult*r=journal.rows+historyIndex;
    return journal.details[historyIndex].known?1+(r->deck+9)/10+(r->relics+19)/20+
        (__builtin_popcountll(history_rules(historyIndex))+RULE_PAGE-1)/RULE_PAGE:1;
}
static void records_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH,foot=tap&&p.py>=196;
    if((k&(KEY_B|KEY_START))||(foot&&p.px<96)){
        parent=NO_MENU;customEditor=useSeed=false;customRules=0;change_menu(NO_MENU);return;
    }
    if((k&(KEY_L|KEY_R))||(tap&&p.py<33)){
        historyTab=tap?p.px*3/320:(historyTab+((k&KEY_L)?2:1))%3;
        sound(S_CLICK);return;
    }
    int dy=!!(k&KEY_DDOWN)-!!(k&KEY_DUP),dx=!!(k&KEY_DRIGHT)-!!(k&KEY_DLEFT);
    int row=tap&&p.py>=36&&p.py<192?(p.py-36)/39:-1;
    if(historyTab==1){
        int n=slot5_present()?5:4;
        if(n==5)row=tap&&p.py>=36&&p.py<191?(p.py-36)/31:-1;
        profileHero=row>=0?row:(profileHero+n+dy+dx)%n;
    }else if(historyTab==2){
        badgeIndex=tap&&p.py>=36&&p.py<192?4*((p.py-36)/52)+p.px/80:
            (badgeIndex+BADGE_COUNT+4*dy+dx)%BADGE_COUNT;
    }else{
        int n=recent_count();
        if(!n)return;
        if(row>=0&&((p.px<23&&historyIndex>=4)||(p.px>=297&&historyIndex/4*4+4<n))){
            dx=p.px<23?-1:1;row=-1;
        }
        if(row>=0){
            int i=historyIndex/4*4+row;
            if(i<n&&i!=historyIndex){historyIndex=i;detailPage=0;}
        }
        if(dy){historyIndex=(historyIndex+n+dy)%n;detailPage=0;}
        if(dx){historyIndex=(historyIndex/4+((n+3)/4)+dx)%((n+3)/4)*4;detailPage=0;}
        if((k&KEY_X)||(foot&&p.px>=96&&p.px<201))detailPage=(detailPage+1)%detail_pages();
        if((k&KEY_A)||(foot&&p.px>=201)){
            const RunResult*r=journal.rows+historyIndex;
            const RunDetails*d=journal.details+historyIndex;
            seedValue=r->seed;digit=0;variant=2;customEditor=false;
            seedLevel=r->ascension>0&&r->ascension<=MAX_ASCENSION?r->ascension:0;
            ascend=seedLevel>0;customRules=d->known?history_rules(historyIndex):0;
            if(d->known)selectedSilent=d->hero;
            parent=HISTORY;change_menu(SEED_ENTRY);return;
        }
    }
    if(k)sound(S_HOVER);
}
static void row_label(const char*s,int x,int y,int w,int size,u32 color){
    fit_text(s,NULL,0,x,y,(tl_box){w,size+4,9,size,1,1,TL_CENTER},color,true);
}
static void row_bg(int x,int y,int w,int h,bool on){
    if(w<85){
        if(on)paint(GLOW,x-8,y-14,w+16,h+26,0,0xffcc6b,.99f);
        return;
    }
    if(w>250){
        paint(DAY29_BAR,x,y,w,h,0,on?0x246877:0x254257,on?.97f:.79f);
    }else paint(DAY29_RULE,x,y,w,h,0,on?0x51a7b9:0x557587,on?1:.85f);
    if(on)paint(DAY29_DIV,x+6,y+h-4,w-12,4,0,0xffcb66,.94f);
}
static const char *const modeNames[]={"Обычный","Забег дня","Свой забег"};
static const char *const recordTabs[]={"История","Статистика","Достижения"};
static void summary_top(void){
    const RunResult*r=journal.rows+historyIndex;
    const RunDetails*d=journal.details+historyIndex;
    if(!recent_count()){center(200,102,17,WHITE,"Завершённых забегов пока нет");return;}
    int deckPages=(r->deck+9)/10,relicPages=(r->relics+19)/20;
    if(detailPage&&d->hero==4&&!slot5_present()){center(200,102,16,ICE,"%s",S5_TXT_MISSING);return;}
    if(detailPage){
        int page=detailPage-1;
        center(200,4,15,AMBER,"%s   %d / %d",tr(page<deckPages?"Колода":page<deckPages+relicPages?"Реликвии":"Правила"),detailPage,detail_pages()-1);
        if(page<deckPages){
            for(int j=0;j<10&&page*10+j<r->deck;j++){
                int id=history_card(historyIndex,page*10+j);draw_face(id,card_def(id)->cost,26+72*(j%5),30+103*(j/5),60,89,0,1);
            }
        }else if(page<deckPages+relicPages){
            for(int j=0;j<20&&(page-deckPages)*20+j<r->relics;j++)
                art(relic_art(d->relics[(page-deckPages)*20+j]),34+73*(j%5),31+51*(j/5),44,44);
        }else{
            int slot=-(page-deckPages-relicPages)*RULE_PAGE;
            for(int i=0;i<RULE_COUNT&&slot<RULE_PAGE;i++)if(history_rules(historyIndex)&RULE_BIT(i)){
                if(slot>=0){
                    int x=12+194*(slot%2),y=34+33*(slot/2);
                    art(rule_art(i),x,y,26,26);
                    row_label(ruleNames[i],x+28,y+6,154,14,ICE);
                }
                slot++;
            }
        }
        return;
    }
    center(200,10,17,AMBER,"%s   /   %s   A%d",tr(r->win?"Победа":"Поражение"),tr(d->known?modeNames[d->mode]:"История"),r->ascension);
    tooltip(14,40,372,163);
    if(d->known){
        row_label(hero_label(d->hero),20,50,167,17,WHITE);
        art(DAY29_SCORE,192,51,19,19);
        center(277,52,15,AMBER,"%s %u    %u:%02u",tr("Очки"),d->score,d->seconds/60,d->seconds%60);
        center(200,82,15,ICE,"Враги %u    Элита %u    Боссы %u",d->kills,d->elites,d->bosses);
    }
    center(200,115,15,WHITE,"Этаж %d    /    Карт %d    /    Реликвий %d    /    A%d",r->floor,r->deck,r->relics,r->ascension);
    center(200,148,15,AMBER,"Золото %d         Код %08X",r->gold,r->seed);
    if(d->known&&d->day)day_title(200,177,d->day);
    else if(d->known){
        if(r->ascension){
            art(KEYART_slots,188,171,24,24);
            for(int j=0;j<3;j++)if(d->keys&(1u<<j))art(KEYART_red+j,188,171,24,24);
        }
    }
    if(historyError)center(200,210,13,WHITE,"Ошибка записи истории на SD");
    else center(200,210,13,ICE,"%u / %d",historyIndex+1,recent_count());
}

static void records_draw(bool top){
    int width=top?400:320;
    if(top)title_reveal();else art(MENU_GROUND,0,0,width,240);
    box(0,0,width,240,0x07101a,.65f);
    if(overlay==RULES){
        if(top){
            art(UI_SCROLL,79,1,242,38);
            center(200,11,18,AMBER,"Свой забег");
            rule_detail(ruleIndex,43);
            int count=__builtin_popcountll(customRules);
            if(count){
                int size=count>12?22:29;
                int columns=count>12?(count+1)/2:count;
                int slot=0;
                for(int j=0;j<RULE_COUNT;j++)if(customRules&RULE_BIT(j)){
                    int y=count>12?139+(slot/columns)*23:146;
                    int width=slot<columns?columns:count-columns;
                    art(rule_art(j),200-width*size/2+slot%columns*size,y,size,size);
                    slot++;
                }
            }else center(200,151,15,ICE,"Обычные правила");
            center(200,191,15,AMBER,"Правила %d / %d       Код %08X",__builtin_popcountll(customRules),RULE_COUNT,seedValue);
            center(200,215,13,ICE,"Без прогресса и достижений");
        }else{
            int page=ruleIndex/RULE_PAGE;
            art(PAD_LB,7,2,18,17);center(45,4,13,AMBER,"%d / %d",page+1,RULE_PAGES);
            key_hint(131,3,125,13,WHITE,"A  Переключить");key_hint(256,3,110,13,ICE,"Y  Сбросить");
            for(int pos=0;pos<RULE_PAGE;pos++){
                int i=page*RULE_PAGE+pos;if(i>=RULE_COUNT)break;
                int x=5+157*(pos%2),y=22+28*(pos/2);
                bool on=customRules&RULE_BIT(i);
                row_bg(x,y,153,26,ruleIndex==i);
                art(DAY29_BOX,x+4,y+4,18,18);
                if(on)art(DAY29_TICK,x+4,y+3,18,18);
                tl_box area={126,24,9,14,1,2,TL_CENTER};
                tl_result size=fit_text(ruleNames[i],NULL,0,0,0,area,WHITE,false);
                fit_text(ruleNames[i],NULL,0,x+23,y+(26-size.height)/2,area,on?0xafffab:WHITE,true);
            }
            button(3,196,91,40,"B  Назад",false);
            button(97,196,101,40,"X  Код",false);
            button(201,196,116,40,"R  Герой",true);
        }
        return;
    }
    const HeroStats *s=hero_stats(profileHero);
    bool got=journal.badges&RULE_BIT(badgeIndex);
    if(top){
        if(historyTab==0)summary_top();
        else if(historyTab==1){
            center(200,9,18,AMBER,"%s   /   %s",tr("Статистика"),tr(hero_label(profileHero)));
            tooltip(16,42,368,160);
            center(200,53,16,WHITE,"Забеги   %u       Победы   %u",s->completed,s->wins);
            art(DAY29_CHAIN,44,80,22,22);
            center(200,83,16,ICE,"Серия %u    Лучшая серия %u",s->streak,s->longest);
            center(200,114,16,WHITE,"Сердце побеждено   %u",s->hearts);
            center(200,145,16,ICE,"Побеждено врагов   %u",s->foes);
            art(DAY29_SCORE,44,170,22,22);
            center(200,174,15,AMBER,"%s %u    %u:%02u:%02u",tr("Рекорд"),s->high,s->seconds/3600,s->seconds/60%60,s->seconds%60);
            center(200,212,13,WHITE,"Только обычные забеги");
        }else{
            center(200,8,18,AMBER,"%s    %d / %d",tr("Достижения"),__builtin_popcount(journal.badges),BADGE_COUNT);
            paint(GLOW,134,16,132,122,0,got?0xffc260:0x78a7d9,.65f);
            art(BADGE29_0+badgeIndex+12*got,169,38,62,62);
            art(DAY29_DIV,84,131,232,6);
            row_label(badgeNames[badgeIndex],16,105,368,20,got?AMBER:WHITE);
            fit_text(badgeTips[badgeIndex],NULL,0,36,142,(tl_box){328,58,12,16,2,3,TL_CENTER},WHITE,true);
            center(200,212,13,ICE,"Только обычные забеги");
        }
        return;
    }
    for(int i=0;i<3;i++){
        row_bg(2+i*106,2,104,29,historyTab==i);
        row_label(recordTabs[i],5+i*106,7,98,14,historyTab==i?AMBER:WHITE);
    }
    if(historyTab==2){
        for(int i=0;i<BADGE_COUNT;i++){
            int x=3+80*(i%4),y=36+52*(i/4);
            bool unlocked=journal.badges&RULE_BIT(i);
            row_bg(x,y,74,48,badgeIndex==i);
            if(badgeIndex==i)paint(SELECT_highlightButton2,x+17,y-3,40,40,0,0xffcf66,1);
            int size=badgeIndex==i?34:30;
            art(BADGE29_0+i+12*unlocked,x+(74-size)/2,y,size,size);
            row_label(badgeNames[i],x+2,y+35,70,11,unlocked?AMBER:ICE);
        }
    }else for(int j=0;j<(historyTab==1&&slot5_present()?5:4);j++){
        int step=historyTab==1&&slot5_present()?31:39;
        int y=36+j*step,idx=historyIndex/4*4+j;
        if(historyTab==1){
            const HeroStats *stats=hero_stats(j);
            row_bg(6,y,308,step-3,j==profileHero);
            art(j==4?HM_BUTTON:j==3?WATCH_BUTTON:j==2?SELECT_defect:j?SELECT_silent:SELECT_ironclad,14,y+2,step-7,step-7);
            row_label(hero_label(j),49,y+step/2-12,184,16,WHITE);
            center(271,y+step/2-11,15,AMBER,"%u / %u",stats->wins,stats->completed);
        }else if(idx<recent_count()){
            const RunDetails*d=journal.details+idx;const RunResult*r=journal.rows+idx;
            row_bg(6,y,308,36,idx==historyIndex);
            if(!j&&historyIndex>=4)art(DAY29_LEFT,8,y+11,13,13);
            if(j==3&&idx+1<recent_count())art(DAY29_RIGHT,298,y+11,13,13);
            row_label(d->known?hero_label(d->hero):"История",21,y+1,131,14,WHITE);
            char modeLine[96];
            snprintf(modeLine,sizeof modeLine,"%s   A%d",tr(d->known?modeNames[d->mode]:""),r->ascension);
            row_label(modeLine,16,y+18,134,12,ICE);
            center(202,y+9,14,r->win?AMBER:WHITE,"%s",tr(r->win?"Победа":"Поражение"));
            center(274,y+9,15,ICE,"%u",d->known?d->score:(unsigned)r->floor);
        }
    }
    button(3,196,91,40,"B  Назад",false);
    if(!historyTab&&recent_count()){
        if(detail_pages()>1)button(97,196,101,40,"X  Состав",false);
        button(201,196,116,40,"A  Повтор",true);
    }else{art(PAD_LB,119,206,20,20);art(PAD_RB,279,206,20,20);row_label(recordTabs[historyTab],143,207,128,15,WHITE);}
}
