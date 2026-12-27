// An event is committed only after choosing an option. Closing the deck
// browser returns to this event until a card is selected.
#include "event_ids.h"
static const char *eventName[]={"Большая рыба","Священник","Сияющий свет","Лужа слизи","Живая стена","Куча хлама","Очищение","Преображение","Алтарь улучшения","Дар Неоу","Назад к основам","Попрошайка","Рыцарский турнир","Забытый алтарь","Бандиты в масках","Золотое крыло","Дубликатор","Лаборатория","Женщина в синем","Библиотека","Падение","Голова моаи","Лабиринт","Тайная сфера","Портал","Золотой идол","Золотой алтарь","Мавзолей","Красная маска","Божественный фонтан","Духи костра","Гнездо","Умоляющий бродяга","Совмещай и забирай!", "Колесо перемен", "З-з-з-з-змей", "Грибы", "Зловещая кузница", "Мёртвый странник", "Всеведущий череп", "Камень ощущений", "Мы снова встретились!", "Дизайнер Шпиль-ка", "Колизей", "Н'лот", "Торговец лицами", "Совет призраков", "Вампиры(?)", "Усилитель", "Проклятый фолиант", "Расцвет сознания", "Заметка для себя"};
static int eventId,eventSel,tries,goopGold;
static int previewId=-1;
static bool previewUpgrade;
static char options[4][512];
static int optionCount,fallPick[3];
static unsigned neowStart,roomTick;
static bool returnVisit;
enum NeowPhase { NEOW_HELLO,NEOW_GIFTS,NEOW_PICKING,NEOW_GRANTED };
static enum NeowPhase neowPhase;
static void neow_speak(enum NeowPhase phase){
    neowPhase=phase;neowStart=tick;
    sound(phase==NEOW_HELLO?S_NEOW1:phase==NEOW_GIFTS?S_NEOW2:S_NEOW3);
}
static int roomStep;
static bool idolTrap;
static int extraField,extraAnswer,answerOverride,joustPick;
static bool skullReturn,deadReturn;
static int labelsLang;
static const char *part(int index);
static void wheel_caption(int prize);
static void event_options(void);
#include "event_story.inc"
static bool cursed(void){
    for(int j=0;j<run.deckN;j++)if(is_curse(DECK_OF(&run)[j])&&!bottled(&run,j))return true;
    return false;
}
static void lose_idol(void){
    for(int j=0;j<run.relicN;j++)if(run.relics[j]==I_GoldenIdol){
        run.relicN--;memmove(run.relics+j,run.relics+j+1,(run.relicN-j)*sizeof(int));return;
    }
}
static bool event_relic(void){
    int id=gen_relic_reward(&run);
    if(id<0)return false;
    take_relic(&run,id);ui_print(msg,sizeof msg,"Реликвия   %s",relic_name(id));
    relic_followup(id);return returnPage!=0;
}

#include "neow.inc"
#include "side_rooms.inc"
#include "event_labels.inc"
static void begin_event(bool intro){
    previewId=-1;mode=0;
    previewMap=false;
    roomStep=0;roomTick=tick;answerOverride=-1;skullReturn=deadReturn=false;
    obtainedId=-1;eventPending=resultPage=false;storyPage=storyField=0;storyPages=1;pickedCard=-1;
    idolTrap=false;st=ST_EVENT;eventSel=tries=impact=0;shop=false;
    if(intro){neow_plan(true);eventId=NEOW;neowPhase=NEOW_HELLO;neowStart=tick;}
    else{
        unsigned r=roll_at(run.floor,555);
        // Preserve old event IDs for the visited-event mask in existing saves.
        static const int shrines[]={PORTAL,JOUST,PURIFIER,TRANSMUTE,FORGE,DUP_POOL,ALCHEMY,BLUE_LADY,GOLD_SHRINE,FOUNTAIN,BONFIRE,MATCH_GAME,WHEEL_GAME,DARK_FORGE,AGAIN,DESIGNER,FACE_SHOP,SKULL,NLOTH,NOTE};
        static const int bottom[]={FISH,CLERIC,LIGHT,GOOP,WALL,SCRAP,GOLD_WING,IDOL,DEAD_HERO,SHROOMS,SERPENT};
        static const int beyond[]={FALLING,MOAI,WINDING,SPHERE_EVENT,RED_TOMB,STONE,BLOOM};
        static const int city[]={BASICS,BEGGAR,ALTAR,BANDITS,BOOK_HALL,CRYPT,NEST,VAGRANT,ARENA,GHOSTS,VAMPIRES,AUGMENTER,TOME};
        int choices[EVENT_COUNT],n=0;
        for(int pass=0;pass<2&&!n;pass++){
            bool shrine=(r%100<25)^(pass!=0);
            const int*pool=shrine?shrines:run.act==3?beyond:run.act==2?city:bottom;
            int len=(shrine?sizeof shrines:run.act==3?sizeof beyond:run.act==2?sizeof city:sizeof bottom)/sizeof(int);
            for(int j=0;j<len;j++){
                int id=pool[j];
                if(id<28?((run.seenEvents>>id)&1):((run.moreEvents>>(id-28))&1))continue;
                if(id==MOAI&&!has_relic(&run,I_GoldenIdol)&&run.hp*2>run.maxhp)continue;
                if(id==FOUNTAIN&&!cursed())continue;
                if(id==IDOL&&has_relic(&run,I_GoldenIdol))continue;
                if(id==LIGHT){int upgrades=0;for(int k=0;k<run.deckN;k++)upgrades+=upgradable(DECK_OF(&run)[k]);if(!upgrades)continue;}
                if((id==ALCHEMY||id==BLUE_LADY)&&has_relic(&run,I_Sozu))continue;
                if((id==BEGGAR&&run.gold<75)||(id==JOUST&&run.gold<50)||
                   (id==CLERIC&&run.gold<35)||(id==BLUE_LADY&&run.gold<50))continue;
                if(id==DUP_POOL&&(run.act<2))continue;
                if(id==JOUST&&run.act!=2)continue;
                if(id==PORTAL&&(run.act!=3||run.playMs<800000u))continue;
                if(id>=MATCH_GAME&&!extra_allowed(id))continue;
                choices[n++]=id;
            }
        }
        eventId=n?choices[(r>>8)%n]:FORGE;
        if(eventId<28)run.seenEvents|=1u<<eventId;else run.moreEvents|=1u<<(eventId-28);
        goopGold=run.difficulty>=15?35+r%41:20+r%31;if(goopGold>run.gold)goopGold=run.gold;
    }
    prepare_extra();event_options();
}
#include "room_dialog.inc"
static int option_top(void){return 44+(4-optionCount)*17;}
// Only reveal deterministic, visible choices. No rerolls and no prediction of traps.
static int event_preview(void){
    int i=eventSel;
    if(resultPage||i<0||i>=optionCount||optionLocked[i])return -1;
    switch(eventId){
    case FALLING:return roomStep&&i<3&&(unsigned)fallPick[i]<run.deckN?DECK_OF(&run)[fallPick[i]]:-1;
    case NOTE:return roomStep&&!i?noteCard:-1;
    case GHOSTS:return !i?egg(&run,S_APPARITION):-1;
    case VAMPIRES:return i<optionCount-1?egg(&run,S_BITE):-1;
    case AUGMENTER:return !i?egg(&run,S_JAX):-1;
    case NEST:return roomStep&&i?egg(&run,S_RITUAL_DAGGER):-1;
    case WINDING:return !roomStep?-1:!i?egg(&run,C_MADNESS):i<optionCount-1?K_WRITHE:-1;
    case GOLD_SHRINE:return i==1?K_REGRET:-1;
    case VAGRANT:return i==1?K_SHAME:-1;
    case SERPENT:return !i?K_DOUBT:-1;
    case SHROOMS:return i==1?K_PARASITE:-1;
    case DARK_FORGE:return i==1?K_PAIN:-1;
    case IDOL:return idolTrap&&i==2?K_INJURY:-1;
    case ALTAR:return i==1?K_DECAY:-1;
    case BLOOM:return i==2?(run.floor<=6?K_NORMALITY:K_DOUBT):-1;
    default:return -1;
    }
}
static void event_draw(bool top){
    if(mode==2&&!top){details();return;}
    if(previewId>=0){
        if(top){if(previewUpgrade)compare_draw(previewId);else glossary_draw(previewId);}
        else{
            card_face(NULL,previewId,101,15,118,166,0);
            button(9,192,140,43,"B   Назад",false);
            if(upgradable(previewId))keyed_button(156,192,155,43,'Y',previewUpgrade?"Подробнее":"Улучшение",true);
        }
        return;
    }
    if(previewMap){map_layer(top);return;}
    if((eventId==MATCH_GAME||eventId==WHEEL_GAME)&&mini_draw(top))return;
    if(!resultPage&&labelsLang!=uiLang)event_options();
    if(room_dialog()){draw_room_dialog(top);return;}
    static const char*story[]={
        "С потолка на леске свисают банан, пончик и коробка. Кто-то наверху терпеливо ждёт, когда вы сделаете выбор.",
        "Старик в рясе преграждает вам путь. За скромное пожертвование он готов залечить раны или очистить вашу колоду.",
        "Впереди вспыхивает золотой свет. Стоит подойти ближе, и вы уже чувствуете, как он обжигает кожу.",
        "Нога вязнет в густой слизи. На дне лужи блестят золотые монеты. Удастся ли вытащить их?",
        "Из стены проступают лица. Каждое шепчет своё предложение. Какое из них вы выберете?",
        "В груде острых обломков что-то блеснуло. Можно рискнуть и поискать сокровище голыми руками.",
        "Вы нашли алтарь очищения. Оставьте на камне карту, с которой готовы расстаться.",
        "Поверхность алтаря переливается. Положите на него карту, чтобы получить взамен другую.",
        "От каменных плит исходит жар. Силы этого алтаря хватит на улучшение одной карты."
        ,"",
        "На старом учебнике лежит потрёпанный щит. Перечитать основы боя или забыть ненужный приём?",
        "У ворот лавки сидит нищий. В обмен на милостыню он обещает избавить вас от одной карты.",
        "На арене сходятся рыцарь и убийца. Ставка стоит 50 золота. Кому улыбнётся удача?",
        "Каменная чаша всё ещё тёплая. Можно принести в жертву часть своего здоровья.",
        "Трое в масках преградили дорогу. Они требуют весь кошель. За победу вы получите реликвию.",
        "В крыле статуи блестят монеты. Мощной атакой можно разбить камень. Или принесите жертву и забудьте одну карту.",
        "Вода в чаше отражает вашу колоду. Опустите в неё карту, и на поверхности появится точная копия.",
        "Среди разбитых колб вы находите три целых флакона. Осмотрите их и выберите, что взять с собой.",
        "Женщина в синем вынимает из сумки несколько флаконов. Чем больше зелий вы берёте, тем дешевле каждое из них.",
        "Стеллажи уходят под самый потолок. На чтение одной книги ещё есть время. В углу стоит мягкое кресло.",
        "Пол исчезает из-под ног. Чтобы ухватиться за край, придётся отпустить одну из карт.",
        "Каменная голова приоткрывает рот. Изнутри веет прохладой. Сможет ли она исцелить ваши раны?",
        "Коридоры вновь приводят вас к тому же перекрёстку. Вы слышите собственный голос за стеной.",
        "Внутри сферы блестит реликвия. Когда вы приближаетесь, две фигуры по сторонам приходят в движение.",
        "За дрожащей пеленой видна вершина Шпиля. Путь в один конец.",
        "Среди развалин стоит золотая фигурка. На плите под ней видна тонкая трещина. Идол даст на четверть больше золота за бои.",
        "На алтаре лежат монеты. Рядом виднеется ещё один тайник. Взять оттуда золото значит осквернить святыню.",
        "Из саркофага доносится скрежет. Вы замечаете блеск реликвии под тяжёлой крышкой.",
        "На гробнице вырезана красная маска. Надпись предлагает положить в чашу всё золото.",
        "Вода здесь прозрачная и холодная. При одном прикосновении к ней проклятия начинают исчезать.",
        "Духи ждут дара. Обычная карта лечит 5 ОЗ, необычная исцеляет полностью. Редкая ещё и даёт 10 макс. ОЗ.",
        "Культисты собрались у алтаря. Рядом с мешком золота лежит ритуальный кинжал.",
        "Бродяга прижимает к груди реликвию. Он согласен расстаться с ней за горсть монет."
    };
    if(top){
        if(eventId==NEOW){
            room_rear(false);
            torch_light(132,0);actor(6,54,185,83,72,0);
#ifndef UI_TEST
            float speak=(tick-neowStart)/(float)extraTicks[RIG_NEOW-45][2];
            if(!bonesOn||!rig_draw(RIG_NEOW,speak<1?2:0,rig_idle(RIG_NEOW),speak,317,220,265,184,1))
#endif
            sprite(EVENT_NEOW,330,212,274,178);
            room_front();
            int line=neowPhase==NEOW_HELLO?(returnVisit?1:0):neowPhase==NEOW_GRANTED?3:2;
            float rise=clamp((tick-neowStart+6)/17.f,0,1);
            speech(177,85+5*(1-rise)+1.5f*sinf(.044f*tick),scene_line(line),rise);
            header();return;
        }
        backdrop(scene_bg());scene_depth(0);
        box(0,0,400,240,0x101523,.75);header();
        box(7,66,386,168,0x02050b,.96f);
        _Static_assert(EVENT_RIBBON32-EVENT_RIBBON0+1==MATCH_GAME,"Rebuild event title ribbons");
        const struct StoryPage *titleImage=art_page(-1);
        if(titleImage)art(titleImage->first,16,43,352,26);
        else if(!uiLang&&eventId<MATCH_GAME)art(EVENT_RIBBON0+eventId,6,41,225,45);
        else{
            const char *title=event_line(-1);
            float width=clamp(measure(*title?title:eventName[eventId],16,false)+108,225,375);
            art(BANNER,6,41,width,45);
            tl_box ribbon={(int)(width*.55f),18,9,16,1,1,TL_CENTER};
            fit_text(*title?title:eventName[eventId],NULL,0,6+(width-ribbon.width)/2,50,ribbon,0x263744,true);
        }
        art(eventId==BEGGAR&&roomStep?EVENT_0+CLERIC:eventId>=MATCH_GAME?ALT_ROOM0+eventId-MATCH_GAME:eventId>=IDOL?NEW_EVENT0+eventId-IDOL:eventId>=FALLING?BEYOND_EVENT0+eventId-FALLING:eventId>=GOLD_WING?QUESTION0+eventId-GOLD_WING:eventId>=BASICS?CITY_backToBasics+eventId-BASICS:EVENT_0+eventId,16,85,130,130);
        paint(ROOM_FRAME,16,85,130,130,0,0x02050b,1);
        int field=resultPage?storyField:eventId==IDOL&&idolTrap?1:eventId==SCRAP&&tries?1:extraField;
        const struct StoryPage *pageImage=art_page(field);
        if(pageImage){
            storyPages=pageImage->count;
            if(storyPage>=storyPages)storyPage=storyPages-1;
            art(pageImage->first+storyPage,156,83,228,128);
            if(storyPages>1){page_keys(270,213,47);center(270,214,12,ICE,"%d / %d",storyPage+1,storyPages);}
        }else{
            const char *body=event_line(field);
            draw_story(*body?body:resultPage?outcome:eventId>=MATCH_GAME?"":story[eventId],156,83);
        }
        if(resultPage)draw_obtained();
        return;
    }
    if(eventId!=NEOW&&storyPages>1){
        page_keys(160,11,128);
    }
    if(resultPage){
        center(160,11,18,AMBER,"Итог");
        tl_box bounds={272,106,10,17,2,6,TL_CENTER};
        tl_result r=fit_text(outcome,NULL,0,0,0,bounds,WHITE,false);
        int h=clamp(r.height+34,62,140);
        panel(9,107-h/2,302,h);
        fit_text(outcome,NULL,0,24,107-r.height/2,bounds,WHITE,true);
        button(57,181,206,48,"A   К карте",true);
        return;
    }
    int left=storyPages>1&&eventId!=NEOW?55:2;
    if(left==55)button(55,3,70,34,"Колода",false);
    else keyed_button(left,3,96,34,'L',"Колода",false);
    button(126,3,80,34,"X  Вещи",false);
    if(event_preview()>=0)keyed_button(210,3,left>2?55:107,34,'Y',left>2?"":"Подробнее",true);
    if(eventId==NEOW&&neowPhase!=NEOW_GRANTED)keyed_button(222,2,96,36,'Y',"Карта",false);
    for(int i=0;i<optionCount;i++){
        bool active=eventSel==i;
        int y=option_top()+45*i;
        paint(active?ROOM_ON:ROOM_OFF,6,y+1,308,40,0,active?0xffffff:0xd6e6ee,1);
        const char *s=options[i];
        tl_box bounds={268,32,9,15,1,3,TL_CENTER};
        u32 ink=optionLocked[i]?0x9ca9ae:WHITE;
        tl_result layout=fit_text(s,optionStyle[i],optionStyles[i],0,0,bounds,ink,false);
        fit_text(s,optionStyle[i],optionStyles[i],27,y+(42-layout.height)/2,bounds,ink,true);
        if(active&&!optionLocked[i])art(PAD_A,17,y+13,15,15);
    }
}
static void event_update(u32 k,touchPosition p){
    if(mode==2){map_items(k,p);return;}
    if(previewId>=0){
        if((k&KEY_B)||((k&KEY_TOUCH)&&in(p,9,192,140,43)))previewId=-1;
        else if(upgradable(previewId)&&((k&KEY_Y)||((k&KEY_TOUCH)&&in(p,156,192,155,43))))previewUpgrade=!previewUpgrade;
        return;
    }
    // Read-only route preview. Never call enter_map, take_node or save_run here.
    if(previewMap){
        if(close_map_view(k,p))previewMap=false;
        return;
    }
    if(eventId==NEOW&&!resultPage&&neowPhase!=NEOW_GRANTED&&
       ((k&(KEY_Y|KEY_SELECT))||((k&KEY_TOUCH)&&in(p,222,0,98,41)))){
        map_view_init();previewMap=true;return;
    }
    if((eventId==MATCH_GAME||eventId==WHEEL_GAME)&&mini_input(k,p))return;
    if(!resultPage&&labelsLang!=uiLang)event_options();
    if(!resultPage&&room_dialog()&&(k&(KEY_SELECT|KEY_X))){
        if(k&KEY_X)open_items();else open_browser(MASTER);
        return;
    }
    if(!resultPage&&!room_dialog()){
        bool paged=storyPages>1&&eventId!=NEOW;
        bool tap=(k&KEY_TOUCH)&&p.py>=3&&p.py<37;
        if((k&KEY_X)||(tap&&p.px>=126&&p.px<206)){open_items();return;}
        if((k&KEY_SELECT)||(!paged&&(k&KEY_L))||(tap&&p.px>=(paged?55:2)&&p.px<(paged?125:98))){
            open_browser(MASTER);return;
        }
        if(((k&KEY_Y)||(tap&&p.px>=210&&p.px<(paged?265:317)))&&event_preview()>=0){
            previewId=event_preview();previewUpgrade=false;return;
        }
    }
    if(eventId!=NEOW&&storyPages>1){
        bool left=(k&KEY_L)||((k&KEY_TOUCH)&&in(p,4,4,room_dialog()?38:50,room_dialog()?136:34));
        bool right=(k&KEY_R)||((k&KEY_TOUCH)&&in(p,room_dialog()?278:266,4,room_dialog()?38:50,room_dialog()?136:34));
        if(left||right){
            storyPage=(storyPage+storyPages+(right?1:-1))%storyPages;
            sound(S_HOVER);return;
        }
    }
    if(room_dialog()){room_input(k,p);return;}
    if(resultPage){
        if((k&(KEY_A|KEY_B))||((k&KEY_TOUCH)&&in(p,57,181,206,48))){
            resultPage=false;msg[0]=0;enter_map();
        }
        return;
    }
    int delta=(k&KEY_DUP)?-1:(k&KEY_DDOWN)?1:0;
    eventSel=(eventSel+delta+optionCount)%optionCount;
    if(k&KEY_TOUCH){
        if(p.py<option_top()||p.py>=option_top()+45*optionCount)return;
        int i=(p.py-option_top())/45;
        if(i!=eventSel){eventSel=i;return;}
    }else if(!(k&KEY_A))return;
    int i=eventSel;
    if(optionLocked[i]){sound(S_REJECT);return;}
    if(eventId==NEOW){
        if(neowPhase==NEOW_HELLO){neow_speak(NEOW_GIFTS);eventSel=0;event_options();return;}
        if(neowPhase==NEOW_GRANTED){enter_map();return;}
        if(neowPhase!=NEOW_GIFTS)return;
        neowPhase=NEOW_PICKING;
    }
    if(eventId>=MATCH_GAME){extra_choose(i);return;}
    if(leavingField!=-1&&i==optionCount-1){
        if(leavingField<0){eventPending=false;enter_map();return;}
        if(!eventPending)deck_snapshot(&beforeEvent,&run);
        eventPending=true;answerOverride=leavingField;chosenOption=i;
        if(eventId==BLUE_LADY)event_damage((run.maxhp+19)/20);
        extra_finish();return;
    }
    if(!roomStep&&(eventId==FALLING||eventId==WINDING||eventId==NEST||eventId==BONFIRE||
                    eventId==BEGGAR||eventId==JOUST||eventId==PORTAL)){
        extra_page(1,1);return;
    }
    if(eventId==JOUST&&roomStep==1){
        deck_snapshot(&beforeEvent,&run);eventPending=true;chosenOption=joustPick=i;
        run.gold-=50;extra_page(2,2+i);return;
    }
    eventPending=eventId!=NEOW&&eventId!=PORTAL;
    if(eventPending&&eventId!=JOUST){
        chosenOption=i;if(eventId!=SCRAP||!tries)deck_snapshot(&beforeEvent,&run);pickedCard=-1;
        storyPage=0;storyPages=1;
    }
    purgePrice=0;
    switch(eventId){
    case FALLING:if(run.deckN>1&&fallPick[i]>=0){pickedCard=DECK_OF(&run)[fallPick[i]];remove_card(&run,fallPick[i]);}break;
    case IDOL:
        if(!idolTrap){eventPending=false;idolTrap=true;eventSel=0;event_options();sound(S_OPEN);return;}
        take_relic(&run,I_GoldenIdol);
        if(!i)event_damage(idol_damage());
        else if(i==1)run.maxhp-=idol_max();
        else acquire_card(&run,K_INJURY);
        break;
    case GOLD_SHRINE:gain_gold(&run,i?275:run.difficulty>=15?50:100);if(i)acquire_card(&run,K_REGRET);break;
    case CRYPT:
        answerOverride=(run.difficulty>=15||roll_at(run.floor,891)%2)?1:2;
        if(answerOverride==1)acquire_card(&run,K_WRITHE);
        if(event_relic())return;
        break;
    case RED_TOMB:if(has_relic(&run,I_RedMask))gain_gold(&run,222);else{run.gold=0;take_relic(&run,I_RedMask);}break;
    case FOUNTAIN:for(int j=run.deckN-1;j>=0&&run.deckN>1;j--)if(is_curse(DECK_OF(&run)[j])&&!bottled(&run,j))remove_card(&run,j);break;
    case BONFIRE:if(!can_forget()){answerOverride=4;break;}open_browser(OFFER_FIRE);return;
    case NEST:if(!i)gain_gold(&run,run.difficulty>=15?50:99);else{event_damage(6);acquire_card(&run,S_RITUAL_DAGGER);}break;
    case VAGRANT:if(!i)run.gold-=85;else acquire_card(&run,K_SHAME);if(event_relic())return;break;
    case MOAI:
        if(i&&has_relic(&run,I_GoldenIdol)){lose_idol();gain_gold(&run,333);}
        else{run.maxhp-=hall_loss();heal_run(&run,run.maxhp);}break;
    case WINDING:
        if(!i){
            event_damage(hall_loss());acquire_card(&run,C_MADNESS);acquire_card(&run,C_MADNESS);
        }else if(i<optionCount-1){heal_run(&run,hall_heal());acquire_card(&run,K_WRITHE);}
        else run.maxhp-=(run.maxhp+10)/20;
        break;

    case PORTAL:run.floor=16;start_battle(ROOM_BOSS);return;
    case GOLD_WING:
        if(!i&&run.deckN>1){open_browser(WING_POOL);return;}
        gain_gold(&run,50+roll_at(run.floor,556)%31);break;
    case DUP_POOL:open_browser(MIRROR_POOL);return;
    case BOOK_HALL:
        if(!i){stock_books();open_browser(BOOKS);return;}
        heal_run(&run,library_heal());break;
    case BLUE_LADY:case ALCHEMY:{
        int qty=eventId==ALCHEMY?(run.difficulty>=15?2:3):i+1;
        int cost=eventId==ALCHEMY?0:10+qty*10;
        if(run.gold<cost||has_relic(&run,I_Sozu)){sound(S_REJECT);return;}
        run.gold-=cost;reset_page(LIST,event_line(-1));
        for(int j=0;j<qty;j++)give(GOODS_POTION,roll_potion(&run));
        sound(S_OPEN);return;}
    case BASICS:
        if(!i){open_browser(PURGE);return;}
        for(int j=0;j<run.deckN;j++)if(basic_card(DECK_OF(&run)[j]))DECK_OF(&run)[j]=upgraded(DECK_OF(&run)[j]);
        break;
    case BEGGAR:purgePrice=75;open_browser(PURGE);return;
    case JOUST:{
        bool owner=roll_at(run.floor,761)%10<3;
        bool win=owner==(bool)joustPick;
        if(win)gain_gold(&run,joustPick?250:100);
        answerOverride=(owner?5:7)+(win?0:1);
        break;}
    case ALTAR:
        if(!i){int damage=altar_damage();run.maxhp+=5;heal_run(&run,5);event_damage(damage);}
        else if(i==optionCount-1&&has_relic(&run,I_GoldenIdol)){lose_idol();take_relic(&run,I_BloodyIdol);}
        else acquire_card(&run,K_DECAY);
        break;

    case NEOW:if(neow_take(i))return;break;
    case FISH:if(i==2){acquire_card(&run,K_REGRET);if(event_relic())return;}else if(i){run.maxhp+=5;heal_run(&run,5);}else heal_run(&run,run.maxhp/3);break;
    case CLERIC:
        if(i){purgePrice=run.difficulty>=15?75:50;open_browser(PURGE);return;}
        run.gold-=35;heal_run(&run,run.maxhp/4);break;
    case GOOP:if(i)run.gold-=goopGold;else{event_damage(11);if(run.hp>0)gain_gold(&run,75);}break;
    case LIGHT:{
        int *pool=index_pool(run.deckN),n=0;
        for(int a=0;a<run.deckN;a++)if(upgradable(DECK_OF(&run)[a]))pool[n++]=a;
        if(!n){sound(S_REJECT);return;}
        event_damage(light_damage());
        for(int a=0;a<2&&n;a++){
            int j=roll_at(run.floor,a+299)%n,d=pool[j];pool[j]=pool[--n];DECK_OF(&run)[d]=upgraded(DECK_OF(&run)[d]);
        }
        break;}
    case SCRAP:
        event_damage(scrap_damage());
        if(run.hp>0){
            if((int)(roll_at(run.floor,700+tries)%100)<99-scrap_odds()){tries++;event_options();sound(S_REJECT);return;}
            int id=gen_relic_reward(&run);if(id>=0){take_relic(&run,id);ui_print(msg,sizeof msg,"Реликвия   %s",relic_name(id));relic_followup(id);if(returnPage)return;}
        }
        break;
    case WALL:open_browser((int[]){PURGE,CHANGE,SMITH}[i]);return;
    case PURIFIER:open_browser(PURGE);return;
    case TRANSMUTE:open_browser(CHANGE);return;
    case FORGE:open_browser(SMITH);return;
    }
    extra_finish();
}
