static u32 damage_color(float t){
    unsigned pale=(unsigned)(255*clamp(t*4,0,1));
    return 0xff0000|pale*0x101;
}
// Animation recipes selected by the source card, then timed per actual hit.
// Damage resolution stays independent of the rendering clock.
enum Style { CUT,CROSS,CRUSH,FLARE,WAVE,BOLT,FANG,DRAIN,SHIELD_UP,AURA,BLOOD,DEBUFF_FX,CARDS_FX,VENOM,SPARK,LIGHT_IMPACT,HORIZONTAL,HEAVY,BEAM,SNOW,KNIVES,CLAW,PRISM,SHOUT,ADRENALINE,GHOST_FIRE };
static int style(int card){
    if(slot5_card(card)){
        const CardDef *def=card_def(card);
        switch(BASE(card)){
        case H_FromBeyond:case H_BlackWind:case H_CursedWeapon:case H_Enervate:
        case H_Grudge:case H_FinalCanter:return GHOST_FIRE;
        case H_Glare:case H_FlashPowder:return BOLT;
        case H_MementoCard:case H_Feint:return DEBUFF_FX;
        case H_Deadeye:case H_Roughhouse:case H_RoundhouseKick:case H_NoHoldsBarred:case H_Horror:return CRUSH;
        case H_Purgatory:case H_Malice:case H_ImpendingDoom:case H_Shortfuse:return FLARE;
        }
        if(def->type==T_ATTACK)return LIGHT_IMPACT;
        if(def->block)return SHIELD_UP;
        return def->type==T_POWER?AURA:CARDS_FX;
    }
    switch(card){
    case W_BOWLING_BASH:case W_CRUSH_JOINTS:case W_FLURRY_OF_BLOWS:case W_FOLLOW_UP:
    case W_SASH_WHIP:case W_WHEEL_KICK:case W_WALLOP:case W_SMITE:case W_TALK_TO_THE_HAND:return CRUSH;
    case W_STRIKE:case W_WEAVE:case W_EMPTY_FIST:case W_TANTRUM:return LIGHT_IMPACT;
    case W_ERUPTION:case W_BRILLIANCE:case W_WREATHE_OF_FLAME:return FLARE;
    case W_RAGNAROK:return BOLT;
    case W_SIGNATURE_MOVE:case W_FLYING_SLEEVES:return CROSS;
    case W_CARVE_REALITY:case W_CUT_THROUGH_FATE:return CUT;
    case W_FEAR_NO_EVIL:case W_THROUGH_VIOLENCE:case W_WINDMILL_STRIKE:return HEAVY;
    case W_CONSECRATE:case W_CONCLUDE:return WAVE;
    case W_SPIRIT_SHIELD:return SHIELD_UP;
    case W_PRESSURE_POINTS:case W_JUDGMENT:case W_INDIGNATION:return DEBUFF_FX;
    case W_ALPHA:case W_BETA:case W_OMEGA:case W_BLASPHEMY:case W_WORSHIP:case W_WISH:return AURA;
    case W_MEDITATE:case W_SCRAWL:case W_FOREIGN_INFLUENCE:case W_INSIGHT:return CARDS_FX;
    case W_JUST_LUCKY:case W_EXPUNGER:return SPARK;
    case G_DEADLY_POISON:case G_CRIPPLING_POISON:case G_BOUNCING_FLASK:
    case G_CATALYST:case G_CORPSE_EXPLOSION:case G_POISONED_STAB:return VENOM;
    case G_TERROR:case G_MALAISE:return DEBUFF_FX;
    case D_RAINBOW:return PRISM;
    case G_ADRENALINE:return ADRENALINE;
    case C_CORRUPTION:case C_INFLAME:case C_DEMON_FORM:case D_ECHO_FORM:case G_WRAITH_FORM:return AURA;
    case C_FLAME_BARRIER:return SHIELD_UP;
    case C_RAGE:case G_PIERCING_WAIL:case C_INTIMIDATE:case C_SHOCKWAVE:return SHOUT;
    case G_DAGGER_SPRAY:case G_DAGGER_THROW:case G_FLECHETTES:return KNIVES;
    case C_MIND_BLAST:case D_HYPER_BEAM:case D_SWEEPING_BEAM:return BEAM;
    case D_BLIZZARD:return SNOW;
    case D_CLAW:case D_RIP_AND_TEAR:return CLAW;
    case D_ALL_FOR_ONE:case D_BEAM_CELL:case D_CORE_SURGE:case D_REBOUND:
    case C_HAND_OF_GREED:case G_FLYING_KNEE:case G_HEEL_HOOK:
    case G_NEUTRALIZE:case G_SUCKER_PUNCH:case G_ENDLESS_AGONY:return CRUSH;
    case G_SKEWER:case D_COMPILE_DRIVER:case D_BARRAGE:case D_LOCK_ON:case C_SWIFT_STRIKE:return LIGHT_IMPACT;
    case D_FTL:case C_FLASH_OF_STEEL:case S_RITUAL_DAGGER:case G_SHIV:case G_DASH:case G_BANE:
    case G_QUICK_SLASH:case G_RIDDLE_WITH_HOLES:case G_DIE_DIE_DIE:return HORIZONTAL;
    case G_ALL_OUT_ATTACK:case G_BACKSTAB:case G_CHOKE:case G_GRAND_FINALE:case G_EVISCERATE:
    case D_COLD_SNAP:case D_SCRAPE:case G_MASTERFUL_STAB:case G_PREDATOR:
    case C_RECKLESS_CHARGE:case C_WILD_STRIKE:return HEAVY;
    case D_GO_FOR_THE_EYES:case D_STREAMLINE:case G_SLICE:case G_SNEAKY_STRIKE:case G_UNLOAD:
    case G_FINISHER:case C_PERFECTED_STRIKE:case C_RAMPAGE:case C_POMMEL_STRIKE:
    case C_DRAMATIC_ENTRANCE:case C_IRON_WAVE:case G_STRIKE:case C_STRIKE:return CUT;
    case D_STRIKE:return LIGHT_IMPACT;
    case D_MELTER:return FLARE;
    case G_ACROBATICS:case G_PREPARED:case G_CALCULATED_GAMBLE:return CARDS_FX;
    case G_GLASS_KNIFE:
    case C_TWIN_STRIKE:case C_CLASH:case C_CARNAGE:return CROSS;
    case C_ANGER:case C_BODY_SLAM:case C_BLUDGEON:case C_BASH:case C_CLOTHESLINE:
    case C_HEADBUTT:case C_HEAVY_BLADE:case C_PUMMEL:case C_DROP_KICK:case C_UPPERCUT:return CRUSH;
    case C_SEARING_BLOW:return CRUSH;
    case C_IMMOLATE:case C_FIEND_FIRE:case C_SEVER_SOUL:
    case C_COMBUST:case C_FIRE_BREATHING:case C_INFERNAL_BLADE:return FLARE;
    case C_WHIRLWIND:case C_CLEAVE:case C_SWORD_BOOMERANG:return WAVE;
    case D_ZAP:case D_DUALCAST:case D_MULTICAST:case D_THUNDER_STRIKE:case D_BALL_LIGHTNING:
    case D_TEMPEST:case D_ELECTRODYNAMICS:case C_THUNDER_CLAP:return BOLT;
    case D_DOOM_AND_GLOOM:return WAVE;
    case D_SUNDER:case D_METEOR_STRIKE:return CRUSH;
    case C_FEED:return FANG;
    case C_REAPER:return DRAIN;
    case C_HEMOKINESIS:case C_OFFERING:case C_BLOODLETTING:case C_BLOOD_FOR_BLOOD:return BLOOD;
    case C_DISARM:case C_SPOT_WEAKNESS:return DEBUFF_FX;
    case C_WARCRY:case C_DUAL_WIELD:case C_BURNING_PACT:case C_EXHUME:case C_BATTLE_TRANCE:case C_HAVOC:return CARDS_FX;
    default:return card_def(card)->type==T_ATTACK?CUT:card_def(card)->block||card==C_ENTRENCH?SHIELD_UP:card_def(card)->type==T_POWER?AURA:SPARK;
    }
}
// Drive the accents from resolved actions, including potion and turn-start changes.
static void stance_light(int x){
    if(bt.mantraTotal!=observedMantra){
        observedMantra=bt.mantraTotal;if(observedMantra)sound(S_MANTRA);
    }
    if(bt.stanceSerial!=observedStance){
        observedStance=bt.stanceSerial;stanceAt=tick;
        if(bt.stance)sound(bt.stance==CALM?S_CALM:bt.stance==WRATH?S_WRATH:S_DIVINE);
    }
    if(!observedStance)return;
    float age=clamp((tick-stanceAt)/(float)duration(34),0,1),pulse=sinf(3.14159f*age);
    if(!bt.stance&&age>=1)return;
    unsigned tint=bt.stance==WRATH?0xff365b:bt.stance==CALM?0x58cdff:bt.stance==DIVINITY?0xff9efb:0xffedbf;
    float intensity=bt.stance?.39f+.08f*sinf(tick*.095f):0;
    paint(GLOW,x-68,83,136,125,0,tint,intensity+.39f*pulse);
    if(softFx)return;
    if(bt.stance==DIVINITY)paint(FX_combat_verticalAura,x-46,42,92,148,0,0xffe492,.56f+.15f*sinf(tick*.13f));
    for(int j=0;j<8;j++){
        float u=((tick*(bt.stance==WRATH?2:1)+j*11)%89)/89.f;
        float phase=j*2.4f+u*3.5f,dx=sinf(phase)*(31+12*pulse),dy=181-77*u;
        float fade=sinf(u*3.14159f)*(intensity*1.7f+.27f*pulse);
        if(bt.stance==WRATH)paint(FX_combat_flame4+(j+tick/5)%3,x+dx-6,dy-13,12,26,.18f*sinf(phase),tint,fade);
        else paint(FX_glowSpark2,x+dx-6,dy-6,12,12,phase,tint,fade);
    }
    if(age<1)for(int j=-1;j<=1;j+=2)
        paint(FX_combat_streak,x-36+j*(26+31*age),161-67*age,72,7,-1.57f+j*.27f,tint,pulse);
}
// FlashAtkImgEffect and the Hermit sound patch use separate event IDs.
static int hermit_cue(int card,int wave){
    switch(card){
    case H_Strike_Hermit:case H_SprayPray:return S_HM_GUN3;
    case H_TrackingShot:return wave>1?S_HM_GUN:S_HM_GUN3;
    case H_Ricochet:return wave?S_HM_GUN3:S_HM_GUN2;
    case H_Desperado:case H_Headshot:case H_WideOpen:case H_CalledShot:
    case H_Misfire:case H_Roulette:case H_Showdown:return S_HM_GUN2;
    case H_Snapshot:case H_HighCaliber:case H_GoldenBullet:case H_Magnum:return S_HM_GUN;
    case H_FullyLoaded:return S_HM_RELOAD;
    case H_Maintenance:return S_UPGRADE;
    }
    switch(style(card)){
    case GHOST_FIRE:case FLARE:return S_IGNITE;
    case BOLT:return S_LIGHTNING;
    case LIGHT_IMPACT:case CRUSH:return S_IMPACT;
    case SHIELD_UP:return S_GUARD;
    case AURA:return S_BUFF;
    case DEBUFF_FX:return S_DEBUFF;
    default:return S_CARD;
    }
}
static bool cardBurns;
static void start_fx(void){
    waveAge=0;waveTimer=duration(14);
    if(bt.waves&&BASE(bt.waveCard)==G_BOUNCING_FLASK)waveTimer=flaskSpan=duration(32);
    int first=style(BASE(played));
    int key=BASE(played);
    if(key==H_Roulette||key==H_FullyLoaded)sound(S_HM_SPIN);
    // A queued wave supplies its own impact cue when it lands.
    if(!(slot5_card(key)&&bt.waves&&!bt.hitCount))sound(slot5_card(key)?hermit_cue(key,0):
        key==C_FLAME_BARRIER?S_BARRIER:key==C_RAGE?S_RAGE:first==KNIVES?S_DAGGER:
        first==FLARE&&key!=D_MELTER?S_IGNITE:first==SNOW?S_ICE1:first==BOLT?S_LIGHTNING:first==SHIELD_UP?S_GUARD:first==CRUSH||first==LIGHT_IMPACT||first==BEAM?S_IMPACT:
        first==AURA||first==SPARK||first==ADRENALINE||first==PRISM?S_BUFF:first==DEBUFF_FX||first==SHOUT?S_DEBUFF:first==CARDS_FX?S_CARD:S_CUT);
    int n=bt.hitCount;
    if(!n&&!pending_strikes(&bt)&&!(run.silent==2&&style(BASE(played))==BOLT)){
        int card=BASE(played);
        n=card_def(card)->all?bt.eN:1;
        for(int i=0;i<n;i++){
            bt.hitCard[i]=card;bt.hitDamage[i]=0;
            bt.hitTarget[i]=card_def(card)->all?i:card_def(card)->targeted?target:-1;
        }
        bt.hitCount=n;
    }
    fxStep=n<2||card_def(played)->all?0:n>8?6:16;
    fxSpan=54+(n-1)*fxStep;fxTime=fxSpan;
    for(int i=0;i<n;i++)if(bt.hitTarget[i]>=0&&bt.hitDamage[i]>0)damage[bt.hitTarget[i]+1]=0;
}
static void fade_card_fx(void){
    cardTail.left=fxTime;cardTail.span=fxSpan;cardTail.step=fxStep;cardTail.wave=waveAge;
    cardTail.card=played;cardTail.cost=playedCost;cardTail.burns=cardBurns;
    cardTail.count=bt.hitCount;
    for(int i=0;i<bt.hitCount;i++){
        cardTail.targets[i]=bt.hitTarget[i];
        cardTail.cards[i]=bt.hitCard[i];
        cardTail.loss[i]=bt.hitDamage[i];
    }
    fxTime=0;
}
static void card_fx_layer(int heroX,bool fading){
    int elapsed=fading?cardTail.span-cardTail.left:fxSpan-fxTime;
    int step=fading?cardTail.step:fxStep,wave=fading?cardTail.wave:waveAge;
    int card=fading?cardTail.card:played;
    bool burns=fading?cardTail.burns:cardBurns;
    // Bridge the flight between the touch screen and the combat scene.
    if(cardMotion&&!wave&&(bt.eN==1||stereo_strength()>0)&&!burns){
        float age=elapsed;
        if(age>=10&&age<44){
            float q=(age-10)/34.f,opacity=fminf(1,fminf(q*5,(1-q)*5));
            float y=104+130*powf(1-q,6)-q*8;
            scene_depth(-1.45f*sinf(q*3.141593f));
            focus_light(189.5f,y+41.5f,57,83,0,ICE,opacity*.75f);
            draw_face(card,fading?cardTail.cost:playedCost,161,y,57,83,0,opacity);
            scene_depth(0);
        }
    }
    if(cardMotion&&wave<=1&&card_def(card)->type!=T_POWER&&!burns){
        float age=elapsed;
        for(int j=0;j<11;j++){
            float q=(age-30-j*.64f)/17.f;
            if(q<0||q>1)continue;
            float size=27-j*1.7f,x=190+161*q,y=115+128*q-42*sinf(q*3.14159f);
            paint(FX_exhaust_smallBlur,x-size/2,y-size/2,size,size,0,j<3?0xfff5a4:0xff721a,(1-j*.055f)*(softFx?.48f:1));
        }
    }
    int count=fading?cardTail.count:bt.hitCount;
    for(int i=0;i<count;i++){
        int age=elapsed-i*step-9;
        if(age<0||age>=44)continue;
        int t=fading?cardTail.targets[i]:bt.hitTarget[i];
        if(t>=bt.eN)continue;
        int id=fading?cardTail.cards[i]:bt.hitCard[i],kind=style(id);
        int loss=fading?cardTail.loss[i]:bt.hitDamage[i];
        float q=age/44.f,f=sinf(3.14159f*q),x=t<0?heroX:foe_x(t),y=t>=0?effect_height(t):152;
        unsigned color=kind==SHIELD_UP?0x71dbff:kind==DRAIN?0x95ffbd:kind==BLOOD?0xf93742:kind==DEBUFF_FX?0xc998ff:kind==FLARE?0xff7522:0xffd67b;
        if(kind==VENOM){
            color=0x91f746;
            paint(FX_attack_poison,x-34,y-32-q*25,68,64,.18f*sinf(q*6),color,f);
        }
        if(kind==CUT||kind==CROSS||kind==WAVE)color=0xa2faff;
        if(t>=0&&(bt.e[t].kind==6||bt.e[t].kind==7))y=157;
        if(id==C_CARNAGE||id==C_WILD_STRIKE||id==C_ANGER)color=0xff5841;
        float k=softFx?.48f:1.f;
        float u=clamp((age-2)/21.f,0,1),peak=fmaxf(0,sinf(3.14159f*sqrtf(u)))*k;
        float scale=.62f+.43f*(1-(1-u)*(1-u));
        if(id>=W_ALPHA&&!slot5_card(id)&&kind!=SHIELD_UP&&kind!=FLARE)color=0xe7aeff;
        if(kind==GHOST_FIRE){
            float w=72*scale,h=w*192.f/199.f;
            color=0x84ffce;
            paint(HM_GHOSTFIRE,x-w*.5f,y-h*.5f-q*10,w,h,.15f*sinf(i*1.3f),WHITE,f*k);
        }
        if(id==H_Purgatory){
            color=0x66ffb4;
            if(!i)for(int j=0;j<(softFx?3:7);j++){
                float v=clamp((age-j%3*3)/33.f,0,1);
                float px=111+((j*111)%294),s=53+23*sinf(v*3.14159f);
                paint(FX_attack_fire,px-s*.5f,179-v*85,s,s,0,color,k*sinf(v*3.14159f));
            }
        }
        if(id==H_Maintenance)paint(FX_shineLines,x-49,y-49,98,98,q*.42f,0xffe779,peak);
        if(id==D_METEOR_STRIKE){
            float a=clamp(age/12.f,0,1);
            for(int j=0;j<(softFx?2:5);j++){
                float t0=a-j*.062f,r=17-j*2;
                float px=x-86*(1-t0),py=y-115*(1-t0);
                if(py>29)paint(FX_attack_fire,px-r,py-r,r*2,r*2,q*4,j?0xff953c:0xffef96,clamp((.51f-q)*6,0,1)*k);
            }
            if(age>=12)draw_flames(x,y+8,(age-12)/32.f,.85f);
        }
        if(id==G_GLASS_KNIFE||id==D_COLD_SNAP){
            unsigned tint=id==D_COLD_SNAP?0x87e9ff:0xbcffec;
            for(int j=0;j<(softFx?3:8);j++){
                float d=clamp((age-6-j*.75f)/28,0,1),dx=(j%2?-1:1)*(12+5*j)*d;
                float dy=(15+(j*17)%26)*d*(d*2.3f-2);
                paint(FX_glowSpark2,x+dx-3,y+dy-7,6,14,dx*.12f,tint,sinf(d*3.14159f)*k);
            }
        }
        if(id==W_RAGNAROK){
            float tilt=(wave+i)%2?.28f:-.28f;
            paint(FX_combat_verticalImpact,x-12+tilt*51,y-107,24,126,tilt,0xffdf9a,peak);
        }
        if(id==C_SEARING_BLOW)draw_flames(x,y+10,q,.72f);
        if(id==W_FLYING_SLEEVES||id==W_THROUGH_VIOLENCE){
            int side=wave%2?1:-1;
            for(int j=0;j<2;j++)
                paint(FX_attack_slash_light,x-55+side*(37*u-17),y-34+9*j,110,66,side*.51f,j?0xff6caa:0xbb7aff,peak);
        }
        if(id==W_JUST_LUCKY){
            float a=clamp(age/15.f,0,1);
            paint(FX_copperCoin,heroX+(x-heroX)*a-9,136+(y-145)*a-49*sinf(3.14159f*a),18,18,a*13,WHITE,clamp(1.4f-2*q,0,1));
        }
        if(id==W_WALLOP||id==W_SIGNATURE_MOVE){
            paint(FX_combat_weightyImpact,x-56*scale,y-55*scale,112*scale,110*scale,0,0xffdfa0,peak);
            if(id==W_WALLOP)paint(FX_attack_shield,heroX-23,135,46,49,0,ICE,f);
        }
        if(id==W_PRESSURE_POINTS||id==W_JUDGMENT){
            float r=41*(1-u)+7;
            for(int j=0;j<4;j++){
                float a=j*1.571f+q;
                paint(FX_combat_streak,x+r*cosf(a)-17,y+r*sinf(a)-2,34,4,a,0xff53af,peak);
            }
            paint(id==W_JUDGMENT?FX_combat_verticalImpact:POW_pressure_points,x-22,y-22,44,44,0,0xff769d,f);
        }
        if(id==W_EXPUNGER){
            float a=wave*2.4f;
            paint(FX_attack_slash_horizontal,x-62,y-10,124,20,a,0xffb1fc,peak);
        }
        if(id==W_THIRD_EYE||id==W_CUT_THROUGH_FATE||id==W_FORESIGHT||id==W_OMNISCIENCE||id==W_JUST_LUCKY){
            int frame=(int)(clamp(f*1.37f,0,1)*6);
            paint(FX_combat_stance_eye0+frame,heroX-25,75-6*f,50,35,0,0xfaccff,f);
        }
        if(id==W_ALPHA||id==W_BETA||id==W_OMEGA||id==W_WISH){
            for(int j=0;j<6;j++){
                float a=j*1.0472f+4*q,r=46*(1-q);
                paint(FX_combat_tinyStar2,x+r*cosf(a)-8,y+r*sinf(a)-8,16,16,a,0xffd373,f);
            }
        }
        if(id==C_UPPERCUT)y+=19-47*q;
        if(id==G_GRAND_FINALE||id==G_DIE_DIE_DIE||id==C_CARNAGE){
            for(int j=0;j<(softFx?3:9);j++){
                float d=(j-4)*11*q;
                paint(FX_combat_tinyStar+j%2,x+d-5,y-47*f+62*q*q-3*j,10,10,q*7,j%2?0xffd754:0xff5782,f*k);
            }
        }
        if(id==C_BODY_SLAM||id==C_HEADBUTT)x+=18*q-9;
        if(id==G_WRAITH_FORM||id==G_ADRENALINE)color=0x72ffc1;
        if(id==D_ECHO_FORM)color=0x67dfff;
        if(id==C_INFLAME||id==C_DEMON_FORM)color=0xff7136;
        if(id==C_CORRUPTION){
            color=0xd87aff;
            paint(FX_combat_corruption,heroX-52,78-14*q,104,115,0,color,peak*.87f);
        }
        if(kind==PRISM){
            static const u32 hues[]={0xff4c7a,0xff9d3f,0xffed54,0x61ff92,0x6cdaff,0xa284ff};
            for(int j=0;j<6;j++){
                float px=heroX-13+5*j+(j-2.5f)*14*q;
                paint(FX_combat_streak,px-47,148-65*q+5*sinf(q*4+j),94,8,-1.57f+.175f*(j-2.5f),hues[j],f*k);
            }
        }
        if(kind==ADRENALINE||id==C_OFFERING){
            for(int j=0;j<8;j++){
                float px=heroX-35+j*10,py=178-82*q+9*sinf(q*4+j);
                paint(FX_combat_streak,px-21,py,42,5,-1.57f+.035f*j,color,f*k);
            }
        }
        if((kind==SHOUT||id==C_WARCRY)&&!i){
            float r=17+106*q;
            paint(FX_combat_blurWave,heroX-r,132-r,2*r,2*r,0,
                  id==G_PIERCING_WAIL?0x78ffe5:0xff8747,peak*.82f);
        }
        if(id==C_FLAME_BARRIER||id==C_INFLAME||id==C_DEMON_FORM){
            for(int j=-2;j<=2;j++){
                float h=36+11*cosf(j*9+q*5);
                paint(FX_combat_flame4+(age/4+j+3)%3,heroX+16*j-13,190-h-q*42,26,h,.15f*j,0xff872f,k*f);
            }
        }
        if(kind==AURA||kind==FLARE||kind==BLOOD||id==C_ANGER)
            paint(FX_combat_verticalAura,x-37,y-47-31*q,74,113,0,color,.7f*f*k);
        if(kind==SHIELD_UP||id==C_IRON_WAVE){
            float size=41+26*f;
            paint(FX_attack_shield,heroX-size/2,151-size/2-27*q,size,size,0,0x93ecff,f);
            paint(GLOW,heroX-size,143-size-22*q,size*2,size*2,0,ICE,peak*.32f);
        }
        if(id==D_SWEEPING_BEAM&&t>=0&&q<.72f)draw_flames(x,y+8,q/.72f,.66f);
        if(kind==BEAM&&(!i||step)){
            float dx=id==C_MIND_BLAST?x-heroX:399-heroX;
            float dy=id==D_SWEEPING_BEAM?30-92*q:id==C_MIND_BLAST?y-140:-9;
            float len=hypotf(dx,dy),angle=atan2f(dy,dx),cy=140+dy*.5f;
            float w=id==D_HYPER_BEAM?39:19;
            u32 tint=id==C_MIND_BLAST?0xc095ff:id==D_SWEEPING_BEAM?0xff914c:0x6cfaff;
            paint(FX_combat_laserThick,heroX+(dx-len)/2,cy-w/2,len,w,angle,tint,peak);
            paint(FX_combat_laserThin,heroX+(dx-len)/2,cy-w/6,len,w/3,angle,WHITE,peak);
            paint(GLOW,heroX-31,109,62,62,0,tint,peak);
        }
        if(kind==SNOW){
            if(!i)for(int j=0;j<(softFx?9:26);j++){
                float t=fmodf(q*1.8f+j*.157f,1);
                paint(FX_combat_tinyStar2,145+(j*47)%266-59*t,29+163*t,9,13,q*5,0xc1f8ff,f);
            }
            paint(FX_attack_blunt_heavy,x-37,y-31,74,62,0,0xb4eeff,peak);
        }
        if(kind==KNIVES){
            for(int j=-1;j<=1;j++){
                if(j&&id!=G_DAGGER_SPRAY)continue;
                float v=clamp((age-abs(j)*2)/13.f,0,1),dx=x-heroX,dy=y-145+j*15;
                float arc=id==G_DAGGER_THROW?17.f:5.f,px=heroX+v*dx,py=145+v*dy-4*arc*v*(1-v);
                float angle=atan2f(dy-4*arc*(1-2*v),dx),fade=clamp((.49f-q)*6,0,1)*k;
                paint(FX_combat_streak,px-39,py-4,50,8,angle,0x91f1da,fade);
                paint(FX_attack_slash_horizontal,px-16,py-3,32,6,angle,WHITE,fade);
                if(v>=1)paint(FX_glowSpark2,px-10,py-10,20,20,angle,0xcbfffa,fade);
            }
        }
        if(kind==CLAW){
            for(int j=-1;j<=1;j++)
                paint(FX_attack_slash_light,x-38+10*j,y-25+7*j,76,50,i%2?.63f:-.63f,0x8ffaff,peak);
        }
        if(kind==LIGHT_IMPACT)paint(FX_attack_blunt_light,x-29*scale,y-29*scale,58*scale,58*scale,.12f*i,color,peak);
        if(kind==HORIZONTAL||id==G_POISONED_STAB){
            bool vertical=id==G_POISONED_STAB;
            float w=vertical?15:96,h=vertical?96:15;
            paint(vertical?FX_attack_slash_vertical:FX_attack_slash_horizontal,x-w/2,y-h/2,w,h,0,vertical?0xaaff67:WHITE,peak);
        }
        if(kind==HEAVY||id==D_BALL_LIGHTNING||id==C_BLOOD_FOR_BLOOD||(id==G_GLASS_KNIFE&&i%2))
            paint(FX_attack_slash_heavy,x-53,y-32,106,64,0,id==D_COLD_SNAP?0x82eeff:color,peak);
        if(kind==BOLT)paint(FX_combat_lightning,x-26,y-111,52,143,0,0xaffaff,peak);
        if(kind==FANG){
            float bite=32*(1-clamp(age/10.f,0,1))+23*q*q;
            paint(FX_combat_biteTop,x-53,y-49-bite,106,58,0,0xffdada,clamp(f*1.7f,0,1));
            paint(FX_combat_biteBot,x-46,y-5+bite,92,49,0,0xffb7af,clamp(f*1.7f,0,1));
        }
        if(kind==WAVE||kind==DRAIN){
            if(id==C_SWORD_BOOMERANG){
                float travel=clamp(age/9.f,0,1);
                float cx=heroX+(x-heroX)*travel;
                paint(FX_attack_slash_heavy,cx-43,y-27-26*sinf(travel*3.14f),86,48,q*10,color,peak);
            }else if(!i||step){
                int arcs=id==C_WHIRLWIND?3:1;
                for(int j=0;j<arcs;j++)
                    paint(FX_combat_cleave,88+48*u,131+j*14-28*q,245,27,.14f*(j-1),color,peak);
            }
        }
        if(kind==CRUSH||id==C_SEARING_BLOW||id==C_CARNAGE||id==C_HEMOKINESIS){
            int img=id==C_BLUDGEON||id==D_METEOR_STRIKE||id==D_SUNDER?FX_combat_weightyImpact:FX_attack_blunt_heavy;
            float w=scale*(id==C_BLUDGEON?134:91),h=scale*86;
            if(id==C_HEAVY_BLADE)paint(FX_combat_verticalImpact,x-12,y-144+19*u,24,152,0,0xffdd9e,peak);
            paint(img,x-w/2,y-h/2,w,h,id==C_BLUDGEON?0:.12f,color,peak);
        }
        if((kind==CUT||kind==CROSS)&&!(id==G_GLASS_KNIFE&&i%2)){
            if(id==C_TWIN_STRIKE||id==C_IRON_WAVE){
                bool vertical=id==C_IRON_WAVE||i%2;
                float w=vertical?14:117,h=vertical?117:14;
                paint(vertical?FX_attack_slash_vertical:FX_attack_slash_horizontal,x-w/2,y-h/2,w,h,0,0xd8ffff,peak);
            }else{
                int img=FX_attack_slash1+i%2;
                float w=76,h=48;
                paint(img,x-w/2,y-h/2,w,h,0,color,peak);
                if(kind==CROSS&&id!=G_GLASS_KNIFE)paint(FX_attack_slash2,x-56,y-42,112,84,1.57f,0xff897b,peak);
            }
        }
        if(kind==FLARE)paint(FX_attack_fire,x-51,y-54,102,103,0,id==H_Purgatory?color:0xffcc85,peak);
        if(kind==DEBUFF_FX)paint(VFX_WEB,x-35,y-35,70,70,q*.3f,color,f);
        if(kind==CARDS_FX)for(int j=-1;j<=1;j++)paint(DRAW,x-12+j*q*38,y-50*q,24,30,j*.5f,0xfff0af,f);
        if(kind==AURA||kind==SPARK){
            paint(GLOW,x-29,y-48-20*q,58,90,0,color,.38f*f*k);
        }
        for(int j=0;j<7;j++){
            float a=j*2.39996f+id*.33f,dx=cosf(a),dy=sinf(a);
            float travel=1-(1-q)*(1-q);
            float xx=x+dx*travel*57,yy=y+dy*travel*52+35*q*q-18*q;
            if(kind==DRAIN){xx+=(heroX-x)*q;yy-=34*f;}
            if(kind==FLARE||kind==AURA||kind==BLOOD){xx=x+dx*34;yy=y+dy*16-57*q;}
            if(kind==FLARE)paint(FX_combat_flame4+(age/6+j)%3,xx-8,yy-16,16,32,0,id==H_Purgatory?color:0xffbc7a,f*k);
            else if((kind==CUT||kind==CROSS)&&age>=5){
                float r=clamp((age-5)/17.f,0,1);
                paint(FX_combat_strikeLine2,x+dx*51*r-10,y+dy*39*r-2,21,4,a,j%2?0xff2520:0xffc22e,1-r*r);
            }
            else if(kind==CRUSH)paint(FX_combat_strikeLine2,xx-14,yy-2,28,4,a,color,peak);
            else paint(FX_glowSpark2,xx-6,yy-6,12,12,a,color,f*k);
        }
        if(loss>0&&age>=5){
            float t=clamp((age-5)/46.f,0,1);
            center(x+(step?((i%3)-1)*14:0),y-51-54*t+115*t*t,17+32*powf(1-t,4),damage_color(t),"%d",loss);
        }
    }
}
static void card_fx(int heroX){
    if(cardTail.left)card_fx_layer(heroX,true);
    if(fxTime)card_fx_layer(heroX,false);
}
#include "enemy_fx.inc"
static void flask_fx(int heroX){
    if(bt.waves&&BASE(bt.waveCard)==G_BOUNCING_FLASK&&bt.flaskTo>=0&&flaskSpan){
        int a=bt.flaskFrom,b=bt.flaskTo;
        float u=clamp(1-waveTimer/(float)flaskSpan,0,1);
        float x0=a<0?heroX:foe_x(a),y0=a<0?137:effect_height(a);
        float x1=foe_x(b),y1=effect_height(b);
        for(int j=softFx?0:5;j>=0;j--){
            float t=u-.034f*j;if(t<0)continue;
            float x=x0+(x1-x0)*t+(a==b?19*sinf(t*6.283f):0);
            float y=y0+(y1-y0)*t-(a<0?64:49)*4*t*(1-t);
            if(j)paint(GLOW,x-7,y-7,14,14,0,0xa4ff43,.7f-.1f*j);
            else paint(ELIXIR0+P_PoisonPotion-1,x-12,y-12,24,24,6.283f*t,0xffffff,1);
        }
    }
    if(splashTime&&splashTarget>=0&&splashTarget<bt.eN){
        float t=clamp(1-splashTime/(float)duration(22),0,1);
        float x=foe_x(splashTarget),y=effect_height(splashTarget);
        paint(FX_attack_poison,x-22,y-24-t*18,44,48,0,0xabff51,1-t);
        for(int j=-3;j<=3;j++){
            float r=(1-t)*4;
            paint(DOT1,x+j*10*t-r,y-(34-abs(j)*6)*4*t*(1-t)-r,2*r,2*r,0,0xb4ff51,1-t);
        }
    }
}
static void combat_overlay(int heroX){
    flask_fx(heroX);
    incoming_fx(heroX);
    if(!orb_busy()&&(enemyPhase==ROUND_START||enemyPhase==ROUND_END)){
        float q=clamp(1-phaseTime/(float)phaseLength,0,1);
        float fade=clamp(fminf(q*7,(1-q)*7),0,1);
        if(enemyPhase==ROUND_END&&!bt.poisonPending)
            for(int i=0;i<bt.eN;i++)if(bt.e[i].tickLoss>0){fade*=clamp((.55f-q)*10,0,1);break;}
        box(0,94,400,42,0x0b0b14,.79f*fade);
        box(0,94,400,1,0xffce76,.32f*fade);
        box(0,136,400,1,0xffce76,.32f*fade);
        if(fade>.18f)center(200,103,21,AMBER,enemyPhase==ROUND_END?"Ход противников":"Ваш ход");
        if(enemyPhase==ROUND_END&&!bt.poisonPending){
            float p=clamp(1-phaseTime/(float)poisonTime,0,1);
            for(int i=0;i<bt.eN;i++)if(bt.e[i].tickLoss>0){
                int x=foe_x(i);
                paint(FX_attack_poison,x-34,effect_height(i)-28-20*p,68,67,.3f*p,0xa6ff45,sinf(3.14f*p));
                center(x,effect_height(i)-5-38*p,19+14*(1-p)*(1-p),0xcaff6d,"%d",bt.e[i].tickLoss);
            }
        }
        return;
    }
    if(!impact)return;
    float q=1-impact/32.f;
    if((enemyPhase==RECOVER||enemyPhase==REPEAT_HIT)&&enemyIndex>=0){
        float f=sinf(q*3.14159f);
        if(blocked>0){
            float size=42+26*f;
            paint(GLOW,heroX-66,79,132,132,0,0x4cdbff,softFx?.2f:.7f*f);
            paint(FX_attack_shield,heroX-size/2+13,143-size/2,size,size,0,0xacfcff,.84f*f);
            for(int j=0;j<8;j++){
                float a=j*.7854f;
                paint(FX_attack_slash_vertical,heroX+12+cosf(a)*q*63,134+sinf(a)*q*56,5,20*f,a-1.57f,0xacfbff,f);
            }
            if(!damage[0])center(heroX,90-20*q,18,0xc6faff,"Блок!");
            else center(heroX+30,136-17*q,15,ICE,"-%d",blocked);
        }
        if(damage[0]>0){
            paint(GLOW,heroX-58,80,116,116,0,0xff4230,softFx?.12f:.67f*f);
        }
    }
    for(int i=1;i<=bt.eN;i++){
        if(damage[i])center(foe_x(i-1),fmaxf(30,effect_height(i-1)-28)-40*q+74*q*q,16+23*powf(1-q,4),damage[i]>0?damage_color(q):0x9af78f,damage[i]>0?"%d":"+%d",abs(damage[i]));
    }
}
