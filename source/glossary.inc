// The definitions follow the selected edition, including changes on upgrade.
typedef struct { const char *term,*help; int icon; } Gloss;
static int card_terms(int id,Gloss rows[32]){
    int n=0;
    const CardDef *c=card_def(id);
    #define HAS_TEXT(k) strstr(c->desc,k)
    #define TERM(test,icon,title,body) if(test)rows[n++]=(Gloss){title,body,icon}
    if(slot5_card(id)){
        int k=BASE(id);
        int power=hermit_card_power(id);
        // Show the actual applied effect first, including the three AOE sources.
        #define HM_TERM(icon) TERM(true,icon,hermit_power_name(icon),hermit_power_help(icon))
        if(k==H_ImpendingDoom){
            TERM(true,HM_POW_snipe,S5_TXT_CENTER,uiLang?
                 "End your turn with this Curse in the middle of your hand. Either middle slot counts.":
                 "В конце хода проклятие должно быть в середине руки. Подходит любая из двух центральных позиций.");
            return n;
        }
        if(k==H_Brawl||k==H_Horror||k==H_NoHoldsBarred)HM_TERM(HM_POW_bruise);
        if(power)HM_TERM(power);
        if(k==H_TakeAim||(k==H_Snipe&&LEVEL(id)))HM_TERM(HM_POW_concentration);
        TERM(slot5_bonus(k)||k==H_Combo||k==H_BigShot||k==H_Ricochet||k==H_CalledShot||k==H_Snipe,
             HM_POW_snipe,S5_TXT_CENTER,S5_TXT_CENTER_HELP);
        TERM(k==H_Spite||k==H_Grudge||k==H_Malice||k==H_Covet||is_curse(k)||k==H_FinalCanter,
             POW_noDraw,uiLang?"Curse":"Проклятие",S5_TXT_CURSE_HELP);
        #undef HM_TERM
        // Dissolve also needs the normal Block and Exhaust entries.
        if(n&&k!=H_Dissolve)return n;
    }
    TERM(HAS_TEXT("Гнев"),POW_master_smite,"Гнев","Удваивает урон ваших атак и атак врагов.");
    TERM(HAS_TEXT("Спокойств"),POW_master_protect,"Спокойствие","При выходе даёт 2 энергии.");
    TERM(HAS_TEXT("Мантр"),POW_mantra,"Мантра","10 Мантры переводят в Божественность.");
    TERM(HAS_TEXT("Божеств"),POW_fading,"Божественность","Даёт 3 энергии и утраивает урон атак до следующего хода.");
    TERM(HAS_TEXT("редска"),FX_combat_stance_eye3,"Предвидение","Посмотрите верхние карты добора и сбросьте любые из них.");
    TERM(HAS_TEXT("Остав"),POW_establishment,"Оставляется","Карта остаётся в руке в конце хода.");
    TERM(HAS_TEXT("Метк"),POW_pressure_points,"Метка","Болевые точки активируют метки всех врагов в обход защиты.");
    TERM(HAS_TEXT("Фокус"),POW_focus,"Фокус","Меняет силу Молнии и Льда и прирост Тьмы. На Плазму не влияет.");
    TERM(HAS_TEXT("Молни")||BASE(id)==D_RAINBOW,SLOT_lightning,"Молния","Бьёт случайную цель на 3 в конце хода или на 8 при разрядке.");
    TERM(HAS_TEXT("Льда")||BASE(id)==D_RAINBOW,SLOT_frostMid,"Лёд","В конце хода даёт 2 защиты. При разрядке даёт 5.");
    TERM(HAS_TEXT("Тьм")||BASE(id)==D_RAINBOW,SLOT_dark,"Тьма","Копит по 6 урона. При разрядке бьёт врага с наименьшими ОЗ.");
    TERM(HAS_TEXT("Плазм"),SLOT_plasma,"Плазма","В начале хода даёт 1 энергию, при разрядке даёт 2.");
    TERM(HAS_TEXT("азряж")||HAS_TEXT("азряд"),SLOT_empty1,"Разрядка","Первая сфера применяет усиленный эффект и покидает очередь.");
    TERM(HAS_TEXT("Захват"),POW_lockon,"Захват цели","Эта цель получает на 50% больше урона от сфер.");
    TERM(HAS_TEXT("язвим"),POW_vulnerable,"Уязвимость","Атаки наносят цели на 50% больше урона.");
    TERM(HAS_TEXT("лабост"),POW_weak,"Слабость","Атаки ослабленного существа наносят на 25% меньше урона.");
    TERM(HAS_TEXT("Яд")||HAS_TEXT("отрав"),POW_poison,"Яд","В начале хода цель теряет ОЗ в обход защиты. Затем яд уменьшается на 1.");
    TERM(HAS_TEXT("Сил"),POW_strength,"Сила","Каждая единица добавляет 1 урон к каждому попаданию атаки.");
    TERM(HAS_TEXT("Ловк"),POW_dexterity,"Ловкость","Меняет количество защиты, которую дают карты.");
    TERM(HAS_TEXT("Неосяз"),POW_intangible,"Неосязаемость","Каждый отдельный урон или потеря ОЗ снижается до 1.");
    TERM(HAS_TEXT("Артефакт"),POW_artifact,"Артефакт","Один заряд отменяет наложение одного негативного эффекта.");
    TERM(HAS_TEXT("Заточ"),POW_infiniteBlades,"Заточка","Бесплатная атака. Наносит 4 урона и сжигается.");
    TERM(HAS_TEXT("Ожог"),POW_firebreathing,"Ожог","Карта статуса. Наносит урон в конце хода, если осталась в руке.");
    TERM(HAS_TEXT("Головокруж"),POW_confusion,"Головокружение","Нельзя сыграть. Сгорает, если остаётся в руке в конце хода.");
    TERM(HAS_TEXT("Ран"),POW_painfulStabs,"Рана","Карта статуса. Занимает место в руке и не разыгрывается.");
    TERM(HAS_TEXT("ставляете"),POW_establishment,"Сохранение","Выбранные карты остаются в руке до следующего хода.");
    TERM(HAS_TEXT("брасыва")||HAS_TEXT("бросили")||HAS_TEXT("брошен"),DISCARD,"Сброс","Карта уходит из руки в сброс. Её можно снова добрать после перемешивания.");
    TERM(c->block||HAS_TEXT("Защит"),SHIELD,"Защита","Поглощает урон. Обычно исчезает в начале следующего хода.");
    TERM(c->cost==-1,POW_energized_green,"Цена X","Тратит всю оставшуюся энергию. Её количество задаёт X.");
    TERM(c->innate,DRAW,"Врождённая","Попадает в стартовую руку в начале боя.");
    TERM(c->ethereal,POW_phantasmal,"Эфирная","Сгорает, если остаётся в руке в конце хода.");
    TERM(c->exhaust||HAS_TEXT("жига")||HAS_TEXT("ожжён"),FIRE0,"Сжигание","Карта уходит в стопку сожжённых и больше не участвует в обычном доборе.");
    TERM(HAS_TEXT("ерёте")||HAS_TEXT("добира")||HAS_TEXT("озьмёте"),POW_carddraw,"Добор","Берёте карты из стопки добора. В руке помещается до 10 карт.");
    TERM(c->type==T_POWER,POW_demonForm,"Талант","После розыгрыша действует в этом бою. Карта не попадает в сброс.");
    TERM(c->type==T_ATTACK&& !n,SWORD,"Атака","Сила меняет урон каждого попадания. Защита поглощает урон от атак.");
    TERM(!n&&c->cost==-2,POW_noDraw,"Неиграбельная","Эту карту нельзя разыграть обычным способом.");
    TERM(!n,DECK,"Навык","После розыгрыша карта обычно отправляется в сброс.");
    #undef TERM
    #undef HAS_TEXT
    return n;
}
// Only deterministic products. Inspecting a card must never consume the battle RNG.
static int generated_card(const Battle *live,int id){
    if(slot5_card(id)){
        int x=live?live->energy:0;
        if(live&&live->run&&BASE(id)==H_TakeCover&&has_relic(live->run,I_ChemicalX))x+=2;
        return hermit_product(id,x);
    }
    switch(BASE(id)){
    case W_ALPHA:return W_BETA;
    case W_BETA:return W_OMEGA;
    case W_BATTLE_HYMN:case W_CARVE_REALITY:return W_SMITE;
    case W_DECEIVE_REALITY:return W_SAFETY;
    case W_COLLECT:return W_MIRACLE+UPGRADE;
    case W_DEUS_EX_MACHINA:return W_MIRACLE;
    case W_EVALUATE:case W_STUDY:case W_PRAY:return W_INSIGHT;
    case W_REACH_HEAVEN:return W_THROUGH_VIOLENCE;
    case W_CONJURE_BLADE:return W_EXPUNGER;
    case C_POWER_THROUGH:case C_WILD_STRIKE:return C_WOUND;
    case C_RECKLESS_CHARGE:return C_DAZED;
    case C_IMMOLATE:case D_OVERCLOCK:return C_BURN;
    case D_TURBO:return C_VOID;
    case G_INFINITE_BLADES:case G_CLOAK_AND_DAGGER:case G_BLADE_DANCE:return G_SHIV;
    case G_STORM_OF_STEEL:return G_SHIV+(LEVEL(id)?UPGRADE:0);
    case C_ANGER:case G_ENDLESS_AGONY:return id;
    default:return -1;
    }
}
static void glossary_draw(int id){
    const Battle *live=deckOpen?browser_battle():st==ST_BATTLE?&bt:NULL;
    int product=generated_card(live,id);
    if(product==id)product=-1; // Self-copies already have their full description above.
    Gloss rows[32];int count=card_terms(id,rows);
    char name[96];card_title(id,name,sizeof name);
    art(SLATE,0,0,400,240);
    // A short description gets a larger portrait. Multi-keyword cards keep
    // the full lower half for text and use the same left and right margins.
    bool roomy=product<0&&count==1;
    int split=roomy?137:112, w=roomy?80:66,h=roomy?112:93,x=20+w+17;
    card_face(live,id,20,(split-h)/2,w,h,0);
    CardText rules;
    printed_text(&rules,NULL,id,0);
    tl_box textBox={382-x,split-43,9,16,1,0,TL_LEFT};
    tl_result bodySize=fit_text(rules.s,rules.span,rules.count,0,0,textBox,WHITE,false);
    int top=(split-30-bodySize.height)/2;
    fit_text(name,NULL,0,x,top,(tl_box){382-x,23,12,20,1,1,TL_LEFT},LEVEL(id)?0x91f8aa:AMBER,true);
    fit_text(rules.s,rules.span,rules.count,x,top+30,textBox,WHITE,true);
    paint(DAY29_DIV,16,split-3,368,6,0,0xa1c9d2,.85f);
    if(product>=0){
        card_title(product,name,sizeof name);
        if(BASE(id)==H_TakeCover){
            draw_face(product,0,20,127,66,93,0,1);
            if(!live){
                size_t len=strlen(name);
                snprintf(name+len,sizeof name-len,"  (X = 0)");
            }
        }else card_face(live,product,20,127,66,93,0);
        fit_text(name,NULL,0,x,124,(tl_box){382-x,19,11,17,1,0,TL_LEFT},LEVEL(product)?0x91f8aa:ICE,true);
        effect_text(NULL,product,0,x,146,382-x,39);
        if(card_terms(product,rows)){
            keyword_icon(rows[0].icon,x,199,16);
            fit_text(rows[0].help,NULL,0,x+22,191,(tl_box){360-x,40,9,12,1,4,TL_LEFT},ICE,true);
        }
        return;
    }
    if(!count)return;
    int height=(234-split)/count;
    for(int i=0;i<count;i++){
        int y=split+2+i*height;
        const char *help=rows[i].help;
        char full[1024];
        int kind=rows[i].icon-SLOT_empty1;
        if(live&&kind>=O_LIGHTNING&&kind<=O_PLASMA){
            // A newly channelled Dark starts at six. The inspector reads an existing charge.
            Orb orb={kind,kind==O_DARK?6:0};
            char left[512],right[512];
            orb_description(left,sizeof left,live,orb,false);
            orb_description(right,sizeof right,live,orb,true);
            snprintf(full,sizeof full,"%s %s",left,right);
            help=full;
        }
        if(roomy){
            keyword_icon(rows[i].icon,20,y+14,19);
            fit_text(rows[i].term,NULL,0,46,y+15,(tl_box){334,20,11,16,1,1,TL_LEFT},ICE,true);
            fit_text(help,NULL,0,21,y+42,(tl_box){358,52,10,14,2,4,TL_LEFT},WHITE,true);
        }else{
            if(i)paint(DAY29_DIV,17,y-2,366,4,0,0x79baca,.45f);
            int d=count==2?18:16;
            keyword_icon(rows[i].icon,18,y+(height-d)/2,d);
            tl_box term={88,height-3,9,14,1,2,TL_LEFT};
            tl_result tag=fit_text(rows[i].term,NULL,0,0,0,term,ICE,false);
            fit_text(rows[i].term,NULL,0,41,y+(height-tag.height)/2,term,ICE,true);
            tl_box body={246,height-3,9,14,1,4,TL_LEFT};
            tl_result desc=fit_text(help,NULL,0,0,0,body,WHITE,false);
            fit_text(help,NULL,0,136,y+(height-desc.height)/2,body,WHITE,true);
        }
    }
}
