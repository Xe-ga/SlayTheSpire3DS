typedef struct {float from;int left;} HealthTrail;
static HealthTrail trail[1+MAX_ENEMIES];
static float trail_edge(int i,int hp){
    float q=clamp(trail[i].left/(float)duration(25),0,1);
    return hp+fmaxf(0,trail[i].from-hp)*q*q*(3-2*q);
}
static int poison_forecast(const Enemy*e){
    Enemy copy=*e;
    copy.f.block=0;
    int n=limit_enemy_damage(&bt,&copy,e->poison,false);
    return n<e->f.hp?n:e->f.hp;
}
// Both screen layouts read the same ordered status list.
typedef struct {int value,icon; const char *description,*key;} Condition;
static int conditions(const Enemy*e,Condition*out){
    int n=0;
    const Fighter*f=e?&e->f:&bt.p;
#define EFFECT(v,artId,fmt) do{int val=(v);if(val&&n<64)out[n++]=(Condition){val,artId,fmt,#v};}while(0);
        EFFECT(f->str,POW_strength,"Сила   %+d к каждому удару.")
        EFFECT(f->weak,POW_weak,e&&has_relic(&run,I_PaperCrane)?"Слабость   Урон ниже на 40%%, ходов %d":"Слабость   Урон ниже на 25%%. Ходы: %d")
        EFFECT(f->vuln,POW_vulnerable,"Уязвимость   +50%% урона. Ходы: %d")
        EFFECT(f->artifact,POW_artifact,"Артефакт   Отменит ослабления ×%d")
        EFFECT(f->frail,POW_frail,"Хрупкость   Блок карт -25%%, ходов %d")
        if(!e){
            EFFECT(bt.aim,HM_POW_concentration,S5_TXT_AIM_STAT)
            EFFECT(bt.ward,HM_POW_rugged,S5_TXT_WARD_STAT)
            EFFECT(bt.aimBlock,HM_POW_shadow_cloak,S5_TXT_SHADOW_CLOAK_STAT)
            EFFECT(bt.aimTurn,HM_POW_take_aim,S5_TXT_TAKE_AIM_STAT)
            EFFECT(bt.hDouble,HM_POW_snipe,S5_TXT_SNIPE_STAT)
            EFFECT(bt.hDrained,HM_POW_hold_barred,S5_TXT_HOLD_BARRED_STAT)
            EFFECT(bt.hDesire,HM_POW_fatal_desire,S5_TXT_FATAL_DESIRE_STAT)
            EFFECT(bt.hAdapt,HM_POW_adapt,S5_TXT_ADAPT_STAT)
            EFFECT(bt.hBrawl,HM_POW_brawl,S5_TXT_BRAWL_STAT)
            EFFECT(bt.hCombo,HM_POW_combo,S5_TXT_COMBO_STAT)
            EFFECT(bt.hBig,HM_POW_smoking_barrel,S5_TXT_SMOKING_BARREL_STAT)
            EFFECT(bt.hBonus,POW_vigor,S5_TXT_VIGOR_STAT)
            EFFECT(bt.hPower,HM_POW_overwhelming_power,S5_TXT_OVERWHELMING_POWER_STAT)
            EFFECT(bt.hStrike,HM_POW_maintenance,S5_TXT_MAINTENANCE_STAT)
            EFFECT(bt.hEternal,HM_POW_power_eternal,S5_TXT_POWER_ETERNAL_STAT)
            EFFECT(bt.hNoon,HM_POW_high_noon,S5_TXT_HIGH_NOON_STAT)
            EFFECT(bt.p.hDetermined,HM_POW_determination,S5_TXT_DETERMINATION_STAT)
            EFFECT(bt.hCoalesce,HM_POW_coalescence,S5_TXT_COALESCENCE_STAT)
            EFFECT(bt.stance==CALM?1:0,POW_master_protect,"Спокойствие   +2 энергии при выходе")
            EFFECT(bt.stance==WRATH?1:0,POW_master_smite,"Гнев   Обе стороны бьют вдвое сильнее")
            EFFECT(bt.stance==DIVINITY?1:0,POW_fading,"Божественность   Тройной урон до следующего хода")
            EFFECT(bt.mantra,POW_mantra,"Мантра   %d из 10 до Божественности")
            EFFECT(bt.devotion,POW_devotion,"Пыл   +%d Мантры в начале хода")
            EFFECT(bt.fortress,POW_mental_fortress,"Смена стойки даёт %d защиты")
            EFFECT(bt.rushdown,POW_rushdown,"Вход в Гнев даёт карт ×%d")
            EFFECT(bt.nirvana,POW_nirvana,"Предвидение даёт %d защиты")
            EFFECT(bt.likeWater,POW_like_water,"Спокойствие даёт %d защиты в конце хода")
            EFFECT(bt.hymn,POW_hymn,"В начале хода получите Кару ×%d")
            EFFECT(bt.collect,POW_deva2,"Чудо+ в начале хода, ходов %d")
            EFFECT(bt.study,POW_draw,"Озарение в добор в конце хода ×%d")
            EFFECT(bt.omega,POW_omega,"Омега   В конце хода %d урона всем")
            EFFECT(bt.foresee,POW_path_to_victory,"До добора предскажите карт ×%d")
            EFFECT(bt.establish,POW_establishment,"Стоимость оставленных карт ниже на %d")
            EFFECT(bt.master,POW_master_reality,"Новые карты сразу улучшаются")
            EFFECT(bt.fasting,POW_fasting,"Пост   -%d энергии за ход")
            EFFECT(bt.devaGain+bt.deva,POW_deva,"В следующем ходу +%d энергии")
            EFFECT(bt.fury,POW_anger,"В следующий ход Гнев и добор ×%d")
            EFFECT(bt.blasphemy,POW_time,"Святотатство   Смерть в начале хода")
            EFFECT(bt.swivel,POW_swivel,"Бесплатных атак ×%d")
            EFFECT(bt.waveHand,POW_wave_of_the_hand,"При получении защиты Слабость всем ×%d")
            EFFECT(f->dex,POW_dexterity,"Ловкость   %+d к блоку от карт")
            EFFECT(f->net,POW_entangle,"Сеть   Атаки недоступны, ходов %d")
            EFFECT(bt.flex,POW_flex,"Сила   -%d в конце этого хода")
            EFFECT(bt.noDraw,POW_noDraw,"Добор закрыт на этот ход ×%d")
            EFFECT(bt.rage,POW_anger,"Ярость   +%d блока за атаку в этот ход")
            EFFECT(bt.flame,POW_flameBarrier,"Барьер   %d в ответ за каждый удар")
            EFFECT(bt.focus,POW_focus,"Фокус   Сила сфер, кроме Плазмы   %+d")
            EFFECT(bt.bias,POW_bias,"В начале хода терять Фокус ×%d")
            EFFECT(bt.loop,POW_loop,"В начале хода первая сфера срабатывает ×%d")
            EFFECT(bt.electro,POW_mastery,"Молнии поражают всех противников")
            EFFECT(bt.staticShock,POW_static_discharge,"При потере ОЗ от атак создать Молнии ×%d")
            EFFECT(bt.echo,POW_echo,"Повторять первые карты хода ×%d")
            EFFECT(bt.amplify,POW_amplify,"Повторить следующие Таланты ×%d")
            EFFECT(bt.storm,POW_storm,"За Талант создать Молнии ×%d")
            EFFECT(bt.heatsinks,POW_heatsink,"За Талант взять карты ×%d")
            EFFECT(bt.learning,POW_draw,"Каждый ход брать ещё карт ×%d")
            EFFECT(bt.hello,POW_hello,"Каждый ход добавить обычные карты ×%d")
            EFFECT(bt.creative,POW_ai,"Каждый ход добавить Таланты ×%d")
            EFFECT(bt.repair,POW_repair,"В конце боя восстановить %d ОЗ")
            EFFECT(bt.equilibrium,POW_retain,"Оставить руку на ходы ×%d")
            EFFECT(bt.rebound,POW_rebound,"Следующая карта наверх добора ×%d")
            EFFECT(bt.accuracy,POW_accuracy,"Меткость   Заточки наносят ещё %d урона")
            EFFECT(bt.blades,POW_infiniteBlades,"В начале хода получить заточки ×%d")
            EFFECT(bt.envenom,POW_envenom,"За удар сквозь блок наложить %d яда")
            EFFECT(bt.fumes,POW_fumes,"В начале хода наложить %d яда всем")
            EFFECT(bt.blur,POW_blur,"Сохранить блок ещё %d хода")
            EFFECT(bt.afterImage,POW_afterImage,"За каждую карту +%d блока")
            EFFECT(bt.cuts,POW_thousandCuts,"За каждую карту %d урона всем")
            EFFECT(bt.retain,POW_retain,"Можно оставить в руке карт ×%d")
            EFFECT(bt.tools,POW_tools,"Взять и сбросить в начале хода ×%d")
            EFFECT(bt.burst,POW_burst,"Повтор следующих навыков ×%d")
            EFFECT(bt.nextDraw,POW_carddraw,"Добор в следующем ходу +%d")
            EFFECT(bt.nextEnergy+bt.hDrained,run.silent==2?POW_energized_blue:POW_energized_green,"Энергия в следующем ходу +%d")
            EFFECT(bt.nextBlock,POW_defenseNext,"Блок в следующем ходу +%d")
            EFFECT(bt.doubleNow,POW_doubleDamage,"Двойной урон в этот ход")
            EFFECT(bt.doubleNext,POW_phantasmal,"Двойной урон со следующего хода ×%d")
            EFFECT(bt.nightN*3,POW_nightmare,"В следующем ходу получить копии ×%d")
            EFFECT(bt.dexLoss,POW_wraithForm,"Потеря ловкости в конце хода ×%d")
            EFFECT(bt.twice,POW_doubleTap,"Удвоение атак в этот ход ×%d")
            EFFECT(bt.barricade,POW_barricade,"Баррикада   Сохранение блока ×%d")
            EFFECT(bt.berserk,POW_berserk,"Берсерк   +%d энергии каждый ход")
            EFFECT(bt.brutality,POW_brutality,"Зверство   Потеря ОЗ и добор ×%d")
            EFFECT(bt.combust,POW_combust,"Самовозгорание   %d всем в конце хода")
            EFFECT(bt.corruption,POW_corruption,"Скверна   Бесплатные навыки сгорают ×%d")
            EFFECT(bt.dark,POW_darkembrace,"Объятия тьмы   Добор за сжигание ×%d")
            EFFECT(bt.evolve,POW_evolve,"Эволюция   Добор за статус ×%d")
            EFFECT(bt.feel,POW_noPain,"Забыть о боли   +%d блока за сжигание")
            EFFECT(bt.fire,POW_firebreathing,"Огненное дыхание   %d всем при доборе статуса или проклятия")
            EFFECT(bt.jugger,POW_juggernaut,"Джаггернаут   %d урона за набор блока")
            EFFECT(bt.rupture,POW_rupture,"Разрыв   +%d силы за потерю ОЗ от карт")
            EFFECT(bt.plate,POW_platedarmor,"Пластинчатая броня   %d блока за ход")
            EFFECT(bt.regen,POW_regen,"Регенерация   +%d ОЗ в конце хода")
            EFFECT(bt.thorns,POW_thorns,"Шипы   %d урона в ответ на удар")
            EFFECT(bt.ritual,POW_ritual,"Ритуал   +%d силы каждый ход")
            EFFECT(bt.intangible,POW_intangible,"Неосязаемость   %d ход")
            EFFECT(bt.dup,POW_doubleTap,"Удвоение   %d карт")
            EFFECT(bt.buffer,POW_buffer,"Буфер   %d")
            EFFECT(bt.metal,POW_armor,"Металлизация   +%d блока в конце хода.")
            EFFECT(bt.demon,POW_demonForm,"Облик демона   +%d силы в начале хода.")
            EFFECT(bt.tempDex,POW_flex,"В конце хода потеряете %d ловкости")
            EFFECT(bt.hex,POW_hex,"Порча   За карту без атаки в добор идёт статус")
            EFFECT(bt.confused,POW_confusion,"Замешательство   Цена при доборе случайна")
            EFFECT(bt.firstAttack,POW_vigor,"Энергичность   +%d урона первой атакой")
            EFFECT(bt.noBlock,POW_noBlock,"Блок от карт недоступен ещё %d хода")
            EFFECT(bt.magnet,POW_magnet,"Притяжение   Бесцветных карт за ход %d")
            EFFECT(bt.mayhem,POW_mayhem,"Беспредел   Разыграть из добора %d")
            EFFECT(bt.sadist,POW_sadistic,"За ослабление врага нанести %d урона")
            EFFECT(bt.constrict,POW_constricted,"Сжатие   %d урона в конце хода")
            EFFECT(bt.lessDraw,POW_lessdraw,"Добор уменьшен на 1 ещё на %d хода")
            EFFECT(bt.panache,POW_panache,"Харизма   %d всем за каждые 5 карт")
            EFFECT(bt.bomb[0],POW_the_bomb,"Бомба   %d всем в конце этого хода")
            EFFECT(bt.bomb[1],POW_the_bomb,"Бомба   %d всем через 2 хода")
            EFFECT(bt.bomb[2],POW_the_bomb,"Бомба   %d всем через 3 хода")
            EFFECT(bt.clay,SHIELD,"Глина   В начале хода +%d блока")
            EFFECT(has_relic(&run,I_RunicPyramid),POW_retain,"Пирамида   Рука сохраняется")
            EFFECT(has_relic(&run,I_VelvetChoker)?6-bt.cardsThisTurn:0,POW_carddraw,"Можно сыграть ещё %d карт")
        }else{
            EFFECT(e->lockOn,POW_lockon,"Сферы наносят на 50%% больше урона   %d")
            EFFECT(e->s5Mark,HM_POW_bruise,S5_TXT_MARKS_STAT)
            EFFECT(e->holdMark,HM_POW_horror,S5_TXT_HORROR_STAT)
            EFFECT(e->hStunned,HM_POW_stun,S5_TXT_STUN_STAT)
            EFFECT(e->mark,POW_pressure_points,"Метка   Потеря %d ОЗ при активации")
            EFFECT(e->talk,POW_talk_to_hand,"Каждое попадание даёт %d защиты")
            EFFECT(e->poison,POW_poison,"Яд   Потеряет %d ОЗ в начале хода")
            EFFECT(e->corpse,POW_cExplosion,"Взрыв при гибели   Урон по макс. ОЗ ×%d")
            EFFECT(e->choke,POW_choke,"Удушение   %d урона за карту до конца хода")
            EFFECT(bt.restore[e-bt.e],POW_shackle,"Восстановит %d силы после хода")
            EFFECT(e->kind==9&&e->move==3?3-e->turns:0,SLEEPING,"Сон   До пробуждения %d хода")
            EFFECT(e->kind==13||e->kind==SPIKE_L||e->kind==SLIME_BOSS?e->f.maxhp/2:0,POW_split,"Деление при %d ОЗ или меньше")
            EFFECT(e->regen,POW_regen,"Восстановит %d ОЗ в конце хода")
            EFFECT(e->metal,POW_armor,"Каждый ход получит %d блока")
            EFFECT(e->kind==HEART_BOSS?bt.beat:0,POW_beat,"Пульс   %d урона за карту")
            EFFECT(e->kind==HEART_BOSS?e->cap:0,POW_heartDef,"Предел урона за ход   осталось %d")
            EFFECT(e->kind==TIME_EATER?12-e->guard:0,POW_time,"До конца хода осталось %d карт")
            EFFECT(e->kind==DARKLING&&e->alive,POW_regrow,"Канал жизни. Воскрешается через 2 хода с 50%% ОЗ, если другие враги живы.")
            EFFECT(e->kind==AWAKENED&&!e->phase,POW_unawakened,"Этот враг ещё не пробудился...")
            EFFECT(e->kind==AWAKENED&&!e->phase?(e->difficulty>=19?2:1):0,POW_curiosity,"Любопытство   +%d силы за талант")
            EFFECT(e->kind==NEMESIS&&e->turns%2,POW_intangible,"Неосязаемость   Урон снижен до 1")
            EFFECT(e->slow*10,POW_slow,"Медлительность   +%d%% урона от атак")
            EFFECT(e->kind==SPIKER||e->kind==HEART_BOSS?e->guard:0,POW_thorns,"Шипы   %d урона за удар")
            EFFECT(e->kind==TRANSIENT?5+(e->difficulty>=17)-e->turns:0,POW_fading,"До исчезновения осталось %d ходов")
            EFFECT(e->wings,POW_flight,"Полёт   Половина урона. До падения %d ударов")
            EFFECT(e->armor,POW_platedarmor,"Броня   +%d блока в конце хода")
            EFFECT(e->kind==SPHERE,POW_barricade,"Баррикада   Блок сохраняется")
            EFFECT(e->kind==SNAKE_PLANT?3+e->guard:0,POW_malleable,"За следующий удар получит %d блока")
            EFFECT(e->kind==STAB_BOOK,POW_painfulStabs,"Каждый удар по ОЗ даёт Рану")
            EFFECT(e->prison!=0,POW_stasis,"При гибели вернёт украденную карту")
            EFFECT(e->curl,POW_closeUp,"Сворачивание   +%d блока после удара")
            EFFECT(e->stolen,POW_thievery,"Украдено золота   %d")
            EFFECT(e->kind==10?2:0,POW_sporeCloud,"Споры   %d уязвимости при гибели")
            EFFECT(e->kind==14?1+(e->difficulty>=17):0,POW_anger,"Злость   +%d силы за попадание")
            EFFECT(e->kind==2&&e->move?3+(e->difficulty>=2)+(e->difficulty>=17):0,POW_ritual,"Ритуал   +%d силы после атаки.")
            EFFECT(e->kind==3?bt.enrage:0,POW_anger,"Ярость   +%d силы за каждый ваш навык.")
            EFFECT(e->kind==4&&e->move<4?bt.shift:0,POW_modeShift,"До смены формы   %d урона.")
            EFFECT(e->kind==4&&e->move>=5?3+(e->difficulty>=19):0,POW_sharpHide,"Шипы   %d урона за карту атаки.")
        }

#undef EFFECT
    return n;
}
static void condition_details(const Enemy*e){
    Condition list[64];
    int n=conditions(e,list),limit=e?(e->kind==DARKLING?3:4):5;
    // Leave room for a second line and the page control on the touch screen.
    bool hermit=!e&&slot5_run(&run);
    if(hermit&&n>5)limit=4;
    effectPages=n?(n+limit-1)/limit:1;
    if(effectPage>=effectPages)effectPage=0;
    if(!n)center(160,83,15,WHITE,"Нет активных эффектов");
    int y=55;
    for(int j=0;j<limit&&effectPage*limit+j<n;j++){
        Condition c=list[effectPage*limit+j];
        art(c.icon,16,y,19,19);
        char caption[180];ui_print(caption,sizeof caption,c.description,c.value);
        if(hermit&&lines(41,y+1,12,WHITE,259,caption,false)>1){
            float px=11.5f;
            while(px>9&&lines(41,y,px,WHITE,259,caption,false)>2)px-=.5f;
            lines(41,y,px,WHITE,259,caption,true);
            y+=27;
            continue;
        }
        int rows=c.icon==POW_regrow||c.icon==POW_firebreathing?2:1;
        float size=14;
        while(size>9&&lines(41,y+1,size,WHITE,259,caption,false)>rows)size-=.5f;
        int used=lines(41,y+1,size,WHITE,259,caption,true);
        y+=used>1?used*(size+2)+2:21;
    }
    if(e&&!has_relic(&run,I_RunicDome)){
        int icon=intent_icon(e);
        const char*label=icon==HM_POW_stun?hermit_power_name(icon):icon==SWORD?"Атака":icon==SHIELD?"Защита":icon==BUFF?"Усиление":icon==DEBUFF?"Ослабление":"Неизвестно";
        text(17,142,.47,AMBER,0,"Намерение   %s",label);
        intent(e,244,137,true);
        if(icon==SWORD&&attack_modifier(e))
            text(17,167,.43,ICE,0,attack_modifier(e)==SHIELD?"Также защищается":"Также ослабляет");
    }
    if(effectPages>1){
        art(PAD_A,224,166,15,15);center(267,166,13,WHITE,"%d / %d",effectPage+1,effectPages);
    }
}
static void life(int x,int y,int w,const Fighter*f,const Enemy*e){
    int left=x-w/2,b=f->block;
    if(b){left+=9;w-=8;}
    int cx=left+w/2;
    if(b){
        paint(HUD_blockLeft3,left-1,y-1,8,17,0,0x4fd8ff,.96f);
        paint(HUD_blockBody3,left+7,y-1,w-14,17,0,0x58dcff,.96f);
        paint(HUD_blockRight3,left+w-7,y-1,8,17,0,0x4fd8ff,.96f);
    }
    if(!b)art(BAR,left,y+1,w,13);
    int i=e?1+(int)(e-bt.e):0;
    float edge=trail_edge(i,f->hp);
    if(edge>f->hp&&f->maxhp>0){
        float unit=(w-4.f)/f->maxhp;
        box(left+2+unit*f->hp,y+3,unit*(edge-f->hp),9,0xffebcc,.97f);
    }
    if(f->hp>0){
        float filled=fmaxf(1,(w-4.f)*f->hp/f->maxhp);
        if(!b)art(LIFE,left+2,y+3,filled,9);
        else{
            float cap=fminf(4,filled*.5f);
            paint(HUD_left7,left+2,y+2,cap,11,0,0x469dd7,1);
            if(filled>2*cap)paint(HUD_body7,left+2+cap,y+2,filled-2*cap,11,0,0x469dd7,1);
            paint(HUD_right7,left+2+filled-cap,y+2,cap,11,0,0x469dd7,1);
        }
    }
    if(e&&e->poison&&e->alive&&f->hp>0){
        int loss=poison_forecast(e);
        float unit=(w-4.f)/f->maxhp;
        if(loss>0){
            float px=left+2+(f->hp-loss)*unit;
            float seg=fmaxf(1,unit*loss),cap=fminf(3,seg*.5f);
            box(px,y+3,seg,9,0x52bc12,1);
            paint(HUD_left7,px,y+3,cap,9,0,0x7ce733,1);
            if(seg>2*cap)paint(HUD_body7,px+cap,y+3,seg-2*cap,9,0,0x7ce733,1);
            paint(HUD_right7,px+seg-cap,y+3,cap,9,0,0x7ce733,1);
            box(px,y+3,seg,1.6f,0xc1ff62,.94f);
        }
    }
    if(b){
        float glow=i==0&&blocked&&impact?impact/32.f:.0f;
        paint(GLOW,left-21,y-12,38,38,0,0x52deff,.45f+glow*.49f);
        paint(HUD_block,left-16,y-5,26,26,0,0x6adaff,1);
        center(left-3,y-1,b>99?11:14,WHITE,"%d",b);
    }
    char hp[32];ui_print(hp,sizeof hp,"%d/%d",f->hp,f->maxhp);
    int size=15;while(size>10&&measure(hp,size,false)>w-12)size--;
    center(cx,y+(15-size)/2-1,size,WHITE,"%s",hp);
    Condition list[64];int n=conditions(e,list);
    int span=e?w+2:116,columns=span/24,rows=2,cap=columns*rows;
    int start=n<=cap?0:((tick/145)%((n+cap-1)/cap))*cap;
    for(int j=0;j<cap&&j+start<n;j++){
        int row=j/columns,col=j%columns,count=n-start-row*columns;
        if(count>columns)count=columns;
        int px=x-count*12+24*col,py=y+16+row*15;
        Condition c=list[start+j];
        float pop=notice_pulse(i,c.icon);
        if(pop>0)paint(GLOW,px-8,py-8,31,31,0,0xffe582,pop);
        paint(c.icon,px-2*pop,py-2*pop,15+4*pop,15+4*pop,0,0xffffff,1);
        center(px+19,py+3,abs(c.value)>9?10:11,c.value<0?0xff826b:WHITE,"%d",c.value);
    }
}
