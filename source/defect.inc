    case D_STRIKE:HIT();break;
    case D_BOOT_SEQUENCE:case D_LEAP:case D_DEFEND:case D_FORCEFIELD:case D_STACK:
        player_block(b,block);break;
    case D_ZAP:case D_BALL_LIGHTNING:
        if(key==D_BALL_LIGHTNING)HIT();
        channel(b,O_LIGHTNING);break;
    case D_DUALCAST:if(b->orbN)series(b,id,WAVE_EVOKE,0,2);break;
    case D_MULTICAST:if(b->orbN)series(b,id,WAVE_EVOKE,0,energy+!!LEVEL(id));break;
    case D_TEMPEST:series(b,id,WAVE_CHANNEL,O_LIGHTNING,energy+!!LEVEL(id));break;
    case D_AMPLIFY:b->amplify+=magic;break;
    case D_AUTO_SHIELDS:if(!b->p.block)player_block(b,block);break;
    case D_AGGREGATE:b->energy+=b->drawN/magic;break;
    case D_ALL_FOR_ONE:
        HIT();
        for(int i=b->discN-1;i>=0&&b->handN<MAX_HAND;i--)
            if(!card_cost(b,DISC_OF(b)[i]))add_hand(b,pop(DISC_OF(b),&b->discN,i));
        break;
    case D_BARRAGE:series(b,id,t,dmg,b->orbN);break;
    case D_BEAM_CELL:HIT();if(targetable(b->e+t))afflict(b,enemy,&enemy->vuln,magic);break;
    case D_BIASED_COGNITION:b->focus+=magic;debuff(&b->p,&b->bias,1);break;
    case D_BLIZZARD:case D_DOOM_AND_GLOOM:case D_HYPER_BEAM:case D_SWEEPING_BEAM:
        for(int i=0;i<b->eN&&b->p.hp>0;i++)if(targetable(b->e+i))card_hit_enemy(b,i,card_damage(b,id,i));
        if(key==D_DOOM_AND_GLOOM)channel(b,O_DARK);
        if(key==D_HYPER_BEAM)debuff(&b->p,&b->focus,-magic);
        if(key==D_SWEEPING_BEAM)draw_cards(b,magic);
        break;
    case D_BUFFER:b->buffer+=magic;break;
    case D_CAPACITOR:add_slots(b,magic);break;
    case D_CHAOS:series(b,id,WAVE_CHANNEL,0,magic);break;
    case D_CHARGE_BATTERY:player_block(b,block);b->nextEnergy++;break;
    case D_CHILL:{
        int n=0;for(int i=0;i<b->eN;i++)n+=!!targetable(b->e+i);
        series(b,id,WAVE_CHANNEL,O_FROST,n);break;}
    case D_CLAW:HIT();b->claw+=magic;break;
    case D_COLD_SNAP:HIT();channel(b,O_FROST);break;
    case D_COMPILE_DRIVER:{
        HIT();int kinds=0;
        for(int j=0;j<b->orbN;j++)kinds|=1<<b->orbs[j].kind;
        draw_cards(b,__builtin_popcount(kinds)*magic);break;}
    case D_CONSUME:b->focus+=magic;add_slots(b,-1);break;
    case D_COOLHEADED:channel(b,O_FROST);draw_cards(b,magic);break;
    case D_CORE_SURGE:HIT();b->p.artifact+=magic;break;
    case D_CREATIVE_AI:b->creative+=magic;break;
    case D_DARKNESS:
        channel(b,O_DARK);
        if(LEVEL(id))for(int j=0;j<b->orbN;j++)if(b->orbs[j].kind==O_DARK){
            plan_pulse(b,j,1+(!j&&PROC(GoldPlatedCables)),ORB_DARKEN);
        }
        break;
    case D_DEFRAGMENT:b->focus+=magic;break;
    case D_DOUBLE_ENERGY:b->energy*=2;break;
    case D_ECHO_FORM:b->echo++;break;
    case D_ELECTRODYNAMICS:
        b->electro=1;series(b,id,WAVE_CHANNEL,O_LIGHTNING,magic);break;
    case D_EQUILIBRIUM:player_block(b,block);b->equilibrium++;break;
    case D_FISSION:{
        int n=b->orbN;
        if(LEVEL(id)){series(b,id,WAVE_FISSION,n,n);break;}
        b->orbN=0;
        b->energy+=n;draw_cards(b,n);break;}
    case D_FTL:HIT();if(b->cardsThisTurn<=magic)draw_cards(b,1);break;
    case D_FUSION:channel(b,O_PLASMA);break;
    case S_RITUAL_DAGGER:case D_GENETIC_ALGORITHM:{
        if(key==S_RITUAL_DAGGER){
            HIT();
            if(b->e[t].alive||b->e[t].kind==DAGGER||b->e[t].kind==TORCH||b->e[t].kind==BRONZE_ORB)break;
        }else player_block(b,block);
        int j=((id>>18)&127)-1;
        // Seven tag bits identify a lane. Match the card and its current
        // permanent value as well when a deck spans several such lanes.
        for(;j>=0&&j<b->run->deckN;j+=127)if((DECK_OF(b->run)[j]&0x1ffff)==(id&0x1ffff)){
            if(GENETIC_BONUS(id)+magic<=127)DECK_OF(b->run)[j]+=magic<<10;
            break;
        }
        if(GENETIC_BONUS(id)+magic<=127)b->active+=magic<<10;
        break;}
    case D_GLACIER:player_block(b,block);series(b,id,WAVE_CHANNEL,O_FROST,magic);break;
    case D_GO_FOR_THE_EYES:{
        bool attacking=enemy_intent(b->e+t).type==M_ATTACK;
        HIT();if(attacking&&b->e[t].alive)afflict(b,enemy,&enemy->weak,magic);break;}
    case D_HEATSINKS:b->heatsinks+=magic;break;
    case D_HELLO_WORLD:b->hello++;break;
    case D_HOLOGRAM:player_block(b,block);select_from(b,PICK_HOLO);break;
    case D_LOCK_ON:HIT();if(targetable(b->e+t))afflict(b,enemy,&b->e[t].lockOn,magic);break;
    case D_LOOP:b->loop+=magic;break;
    case D_MACHINE_LEARNING:b->learning+=magic;break;
    case D_MELTER:enemy->block=0;HIT();break;
    case D_METEOR_STRIKE:HIT();series(b,id,WAVE_CHANNEL,O_PLASMA,magic);break;
    case D_OVERCLOCK:draw_cards(b,magic);create_discard(b,C_BURN);break;
    case D_RAINBOW:series(b,id,WAVE_CHANNEL,0,3);break;
    case D_REBOOT:
        while(b->handN){
            int id=b->hand[--b->handN];discard(b,id);
            if(b->cardMoved)b->cardMoved(id,TO_TOSS+b->handN);
        }
        while(b->discN)DRAW_OF(b)[b->drawN++]=DISC_OF(b)[--b->discN];
        for(int j=b->drawN-1;j>0;j--){int k=rand()%(j+1),v=DRAW_OF(b)[j];DRAW_OF(b)[j]=DRAW_OF(b)[k];DRAW_OF(b)[k]=v;}
        on_shuffle(b);draw_cards(b,magic);break;
    case D_REBOUND:HIT();b->rebound++;break;
    case D_RECURSION:if(b->orbN){
        Orb o=b->orbs[0];evoke_first(b,1);channel(b,o.kind);b->orbs[b->orbN-1]=o;
    }break;
    case D_RECYCLE:select_from(b,PICK_RECYCLE);break;
    case D_REINFORCED_BODY:for(int j=0;j<energy;j++)player_block(b,block);break;
    case D_REPROGRAM:debuff(&b->p,&b->focus,-magic);b->p.str+=magic;b->p.dex+=magic;break;
    case D_RIP_AND_TEAR:series(b,id,WAVE_RANDOM,0,2);break;
    case D_SCRAPE:{
        HIT();int start=b->handN;draw_cards(b,magic);
        for(int j=b->handN-1;j>=start;j--)if(card_cost(b,b->hand[j])!=0)toss(b,pop(b->hand,&b->handN,j),j);
        break;}
    case D_SEEK:b->remaining=magic;select_from(b,PICK_SEEK);break;
    case D_SELF_REPAIR:b->repair+=magic;break;
    case D_SKIM:draw_cards(b,magic);break;
    case D_STATIC_DISCHARGE:b->staticShock+=magic;break;
    case D_STEAM_BARRIER:player_block(b,block);if(((id>>18)&255)<255)b->active+=RAMP_STEP;break;
    case D_STORM:b->storm++;break;
    case D_STREAMLINE:HIT();if(((id>>18)&255)<2)b->active+=RAMP_STEP;break;
    case D_SUNDER:HIT();if(!b->e[t].alive)b->energy+=3;break;
    case D_THUNDER_STRIKE:series(b,id,WAVE_RANDOM,0,b->lightning);break;
    case D_TURBO:b->energy+=magic;create_discard(b,C_VOID);break;
    case D_WHITE_NOISE:generate_blue(b,true,1,true);break;
