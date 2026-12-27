#include "foe_motion.inc"
// Visual changes persist across turn boundaries and never consume combat RNG.
typedef struct {
    int actor,icon,delta,age;
    bool removed,bad,proc;
    const char *label;
} Notice;
typedef struct {int value,age,lane;} Wound;
static Notice notices[24];
static Wound wounds[6];
static int nextNotice,nextWound;
static void reset_notices(void){
    wingAge=0;wingWidth=162;
    memset(motion,0,sizeof motion);
    memset(trail,0,sizeof trail);
    memset(notices,0,sizeof notices);
    memset(wounds,0,sizeof wounds);
    memset(fires,0,sizeof fires);
    nextNotice=nextWound=harm.n=0;
}
static const char *short_power(int icon){
    if(icon>=HM_POW_adapt&&icon<=HM_POW_stun)return hermit_power_name(icon);
    switch(icon){
    case POW_firebreathing:return CARDS[C_FIRE_BREATHING].name;
    case POW_flameBarrier:return CARDS[C_FLAME_BARRIER].name;
    case POW_strength:return "Сила";
    case POW_dexterity:return "Ловкость";
    case POW_weak:return "Слабость";
    case POW_vulnerable:return "Уязвимость";
    case POW_frail:return "Хрупкость";
    case POW_artifact:return "Артефакт";
    case POW_focus:return "Фокус";
    case POW_loop:return "Цикл";
    case POW_echo:return "Эхо";
    case POW_lockon:return "Захват";
    case POW_poison:return "Яд";
    case POW_entangle:return "Сеть";
    case POW_ritual:return "Ритуал";
    case POW_envenom:return "Отрава";
    case POW_thorns:return "Шипы";
    case POW_confusion:return "Замешательство";
    case POW_afterImage:return "След";
    case POW_intangible:return "Неосязаемость";
    case POW_burst:return "Повтор";
    case POW_retain:return "Удержание";
    case POW_accuracy:return "Меткость";
    case POW_armor:return "Броня";
    case POW_regen:return "Регенерация";
    case POW_fumes:return "Испарения";
    case POW_blur:return "Размытие";
    case POW_noDraw:return "Нет добора";
    case POW_platedarmor:return "Панцирь";
    case POW_demonForm:return "Облик демона";
    case POW_choke:return "Удушение";
    case POW_cExplosion:return "Взрыв";
    default:return NULL;
    }
}
static bool negative_power(int icon){
    return icon==HM_POW_bruise||icon==HM_POW_horror||icon==HM_POW_hold_barred||icon==HM_POW_overwhelming_power||icon==HM_POW_stun||
           icon==POW_hex||icon==POW_constricted||icon==POW_lessdraw||icon==POW_bias||icon==POW_lockon||icon==POW_weak||icon==POW_vulnerable||icon==POW_frail||
           icon==POW_poison||icon==POW_entangle||icon==POW_noDraw||
           icon==POW_confusion||icon==POW_choke||icon==POW_cExplosion||
           icon==POW_noBlock||icon==POW_wraithForm||icon==POW_shackle;
}
static void power_change(int actor,int icon,int from,int to,bool proc,const char *key){
    if(from==to&&!proc)return;
    if(icon==POW_modeShift||icon==POW_split||icon==POW_the_bomb)return;
    bool bad=negative_power(icon)?to>from:to<from;
    if(icon==POW_poison&&from>to)proc=true;
    if(icon==POW_poison&&to>from){
        static unsigned lastPoison;
        if(tick!=lastPoison){sound(S_POISON);lastPoison=tick;}
    }
    const char*label=short_power(icon);
    (void)key;
    if(icon==POW_artifact&&to<from){label="Отражено";bad=false;}
    int delay=0;
    for(int j=0;j<24;j++){
        Notice*n=notices+j;
        if(!n->icon||n->actor!=actor)continue;
        if(n->icon==icon){*n=(Notice){0};continue;}
        if(n->age<10&&10-n->age>delay)delay=10-n->age;
    }
    if(delay>40)delay=40;
    notices[nextNotice++%24]=(Notice){actor,icon,to-from,-delay,!to,bad,proc,label};
}
static void power_notice(int actor,int icon,int from,int to,bool proc){
    power_change(actor,icon,from,to,proc,NULL);
}
static void advance_notices(void){
    for(int i=0;i<MAX_ENEMIES;i++)if(fires[i].count&&++fires[i].age>=duration(31))fires[i].count=0;
    for(int i=0;i<=MAX_ENEMIES;i++)if(trail[i].left)trail[i].left--;
    if(energyPulse)energyPulse--;
    for(int i=0;i<run.relicN;i++){
        uint8_t *left=&bt.relicGlow[run.relics[i]];
        if(*left)--*left;
    }
    for(int i=0;i<24;i++)if(notices[i].icon&&++notices[i].age>=duration(54))notices[i].icon=0;
    for(int i=0;i<6;i++)if(wounds[i].value&&++wounds[i].age>=duration(56))wounds[i].value=0;
}
static int find_condition(const Condition*list,int count,const char*key){
    for(int j=0;j<count;j++)if(list[j].key==key)return list[j].value;
    return 0;
}
static void battle_update(u32 k,touchPosition tp){
    if(flight)flight--;
    if(harm.n&&++harm.age>=duration(54))harm.n=0;
    tick_cards();advance_notices();advance_energy();tick_foes();
    for(int i=0;i<6;i++)if(flashes[i].life&&++flashes[i].age>=flashes[i].life)flashes[i].life=0;
    // During animation-only frames neither side can change its powers.
    if(intro||outro||(!orb_busy()&&enemyPhase&&phaseTime>1&&!bt.pick&&!(enemyPhase==ROUND_END&&phaseTime==poisonTime))){
        battle_step(k,tp);return;
    }
    // A fast tick can cross the hand-off by two frames. Observe the new
    // queued play on that tick as well, including HP trails and orb procs.
    if(!orb_busy()&&!enemyPhase&&!pending_strikes(&bt)&&(!intentN||fxTime>FX_TAIL+2)&&!k&&!aiming&&!bt.timeStop&&!bt.ending&&!battle_result(&bt)){
        battle_step(k,tp);return;
    }
    static Condition old[MAX_ENEMIES+1][64];
    int count[MAX_ENEMIES+1]={0},kinds[MAX_ENEMIES]={0};
    int oldLife[MAX_ENEMIES+1]={bt.p.hp};
    int serial=bt.orbSerial,channels=bt.channelSerial,slots=bt.slots,oldOrbCount=bt.orbN;
    int hp=bt.p.hp,energy=bt.energy,playedBefore=bt.cardsThisTurn,turn=bt.turn,phase=enemyPhase;
    int after=bt.afterImage,thorn=bt.thorns,block=bt.p.block,cuts=bt.cuts;
    int metal=bt.metal,plate=bt.plate;
    bool striking=pending_strikes(&bt)&&waveTimer<=1;
    for(int i=0;i<=bt.eN;i++){
        if(i){kinds[i-1]=bt.e[i-1].kind;oldLife[i]=bt.e[i-1].f.hp;}
        count[i]=conditions(i?bt.e+i-1:NULL,old[i]);
    }
    FoePose before[MAX_ENEMIES]={0};
    int oldCount=bt.eN;
    for(int i=0;i<oldCount;i++)before[i]=foe_pose(i);
    battle_step(k,tp);
    if(st!=ST_BATTLE)return;
    observe_foes(before,oldCount,oldLife);
    for(int i=0;i<bt.eN;i++)if(awakening(bt.e+i)&&oldLife[i+1]>0){
        intentN=0;aiming=cardReady=false;fix_target(1);
    }
    if(slots<bt.slots)sound(S_SLOT);
    if(channels!=bt.channelSerial){
        flashes[flashIndex++%6]=(OrbFlash){.life=duration(32),.slot=bt.orbN-1,.kind=bt.channelKind,.channel=true};
        sound(S_CH_LIGHTNING+bt.channelKind-1);
    }
    if(serial!=bt.orbSerial){
        OrbFlash*f=flashes+flashIndex++%6;
        *f=(OrbFlash){.life=duration(36),.slot=bt.orbSlot,.kind=bt.orbKind,.value=bt.orbValue,.targets=bt.orbTargets,.evoke=bt.orbEvoke,.removed=bt.orbEvoke&&(oldOrbCount>bt.orbN||channels!=bt.channelSerial)};
        memcpy(f->loss,bt.orbLoss,sizeof f->loss);
        if(bt.orbEvoke)sound(S_EV_LIGHTNING+bt.orbKind-1);
        else if(bt.orbKind==O_LIGHTNING)sound(S_LIGHTNING);
        else if(bt.orbKind==O_FROST)sound(S_ICE1+serial%3);
        else sound(S_CH_LIGHTNING+bt.orbKind-1);
        for(int j=0;j<bt.eN;j++)if(bt.orbTargets&(1u<<j))damage[j+1]=0;
    }
    if(energy!=bt.energy||turn!=bt.turn)energyPulse=28;
    int fireIcon=0;
    for(int j=0;j<bt.eN;j++)if(fires[j].count&&!fires[j].age){
        FireBurst *f=fires+j;
        if(damage[j+1]>0)damage[j+1]=damage[j+1]>f->loss?damage[j+1]-f->loss:0;
        if(f->source==C_FIRE_BREATHING)fireIcon=POW_firebreathing;
        if(f->source==C_FLAME_BARRIER)fireIcon=POW_flameBarrier;
    }
    if(fireIcon)sound(S_IGNITE);
    if(fireIcon)power_notice(0,fireIcon,0,fireIcon==POW_firebreathing?bt.fire:bt.flame,true);
    int otherLoss=hp-bt.p.hp;
    if(harm.n&&!harm.age){
        harm.end=enemyPhase==ROUND_END;
        otherLoss-=harm.lost;
        if(harm.end)sound(harm.lost?(BASE(harm.source[0].id)==C_BURN?S_BURN:S_IMPACT):S_GUARD);
    }
    if(otherLoss<0)sound(S_HEAL);
    if(otherLoss&&!(outro&&healShown)){
        int lane=0;
        for(int j=0;j<6;j++)if(wounds[j].value&&wounds[j].age<duration(30))lane=wounds[j].lane<=0?1:-1;
        wounds[nextWound++%6]=(Wound){otherLoss,0,lane};
    }
    for(int i=0;i<=bt.eN;i++){
        Enemy*e=i?bt.e+i-1:NULL;
        int current=e?e->f.hp:bt.p.hp;
        if((e&&e->kind!=kinds[i-1])||current>oldLife[i])trail[i].left=0;
        else if(current<oldLife[i])trail[i]=(HealthTrail){trail_edge(i,oldLife[i]),duration(37)};
        if(e&&(!e->alive||e->kind!=kinds[i-1]))continue;
        Condition now[64];int n=conditions(e,now);
        for(int j=0;j<n;j++){
            int was=find_condition(old[i],count[i],now[j].key);
            power_change(i,now[j].icon,was,now[j].value,false,now[j].key);
        }
        for(int j=0;j<count[i];j++){
            Condition c=old[i][j];
            if(!find_condition(now,n,c.key))power_change(i,c.icon,c.value,0,false,c.key);
        }
    }
    if(after&&bt.cardsThisTurn>playedBefore)power_notice(0,POW_afterImage,0,after,true);
    if(thorn&&(phase==WINDUP||phase==REPEAT_HIT)&&(block>bt.p.block||hp>bt.p.hp))
        power_notice(0,POW_thorns,0,thorn,true);
    if(cuts&&bt.cardsThisTurn>playedBefore)power_notice(0,POW_thousandCuts,0,cuts,true);
    if(bt.envenom&&(striking||bt.cardsThisTurn>playedBefore))
        for(int i=0;i<bt.hitCount;i++){
            int t=bt.hitTarget[i];
            if(t>=0&&t<bt.eN&&bt.e[t].alive&&bt.e[t].f.hp<oldLife[t+1]&&bt.hitDamage[i]>0){
                power_notice(0,POW_envenom,0,bt.envenom,true);break;
            }
        }
    if(phase==PLAYER&&enemyPhase==ROUND_END){
        if(metal)power_notice(0,POW_armor,0,metal,true);
        if(plate)power_notice(0,POW_platedarmor,0,plate,true);
    }
    if(turn!=bt.turn){
        if(bt.fumes)power_notice(0,POW_fumes,0,bt.fumes,true);
        if(bt.demon)power_notice(0,POW_demonForm,0,bt.demon,true);
        if(bt.blades)power_notice(0,POW_infiniteBlades,0,bt.blades,true);
        if(bt.tools)power_notice(0,POW_tools,0,bt.tools,true);
    }
}
static float notice_pulse(int actor,int icon){
    for(int i=0;i<24;i++){
        Notice*n=notices+i;
        if(n->icon==icon&&n->actor==actor&&n->age>=0&&n->age<duration(23))
            return sinf(3.14159f*n->age/duration(23));
    }
    return 0;
}
static void draw_notices(int heroX){
    for(int i=0;i<24;i++){
        Notice*n=notices+i;
        if(!n->icon||n->age<0||n->actor>bt.eN)continue;
        if(n->actor&&!bt.e[n->actor-1].alive)continue;
        float q=n->age/(float)duration(54);
        float a=clamp(fminf((q+.02f)*9,(1-q)*4),0,1);
        float x=n->actor?foe_x(n->actor-1):heroX;
        u32 color=n->removed?0xa1e0ff:n->bad?0xff8178:0xb7ff79;
        float y=(n->actor?effect_height(n->actor-1)+10:151)-34*q;
        if(q<.58f&&!(n->proc&&n->icon==POW_poison&&enemyPhase==ROUND_END)){
            float alpha=a*(1-q/.58f)*(softFx?.44f:.88f);
            // The floating caption already has its own icon. Keep the silhouette clear.
            paint(FX_combat_verticalAura,x-20,y-36,40,70,0,color,alpha*.36f);
            if(!softFx)for(int j=0;j<6;j++){
                float t=fmodf(q*1.7f+j*.16f,1);
                float px=x+(j-2.5f)*(n->removed?8+10*t:9);
                float py=y+(n->bad?-1:1)*(27-51*t);
                paint(FX_glowSpark,px-3,py-6,6,13,0,color,alpha*sinf(3.14f*t));
            }
        }
        if(q>.83f)continue;
        int row=0;
        for(int j=0;j<24;j++){
            Notice*other=notices+j;
            if(other->icon&&other->actor==n->actor&&other->age>=0&&other->age<duration(45)&&
               (other->age>n->age||(other->age==n->age&&j<i)))row++;
        }
        if(row>=2)continue;
        float py=58+row*18-9*q;
        if(!n->actor&&harm.n)py+=harm.n>1?61:45;
        int size=n->actor&&bt.eN>=3?11:14;
        const char*word=n->removed?"Снято":n->label;
        char title[96];
        if(n->removed)ui_print(title,sizeof title,"%s",word);
        else if(word&&n->proc)ui_print(title,sizeof title,"%s",word);
        else ui_print(title,sizeof title,"%s%+d",word?word:"",n->delta);
        float maxWidth=n->actor&&bt.eN>=3?bt.eN==3?70:40:119;
        if(measure(title,size,false)>maxWidth)ui_print(title,sizeof title,"%+d",n->delta);
        float w=measure(title,size,false);
        float cx=clamp(x+8,w/2+20,397-w/2);
        paint(n->icon,cx-w/2-18,py-1,16,16,0,0xffffff,a);
        center(cx,py,size,color,"%s",title);
    }
    for(int i=0;i<6;i++){
        Wound d=wounds[i];if(!d.value)continue;
        float q=d.age/(float)duration(56);
        float size=16+38*powf(1-q,4);
        float y=82-57*q+135*q*q;
        float x=heroX+d.lane*32;
        u32 c=d.value<0?0x9bff7d:damage_color(q);
        center(x,y,size,c,d.value<0?"+%d":"%d",abs(d.value));
    }
}
