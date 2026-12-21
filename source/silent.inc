    case G_A_THOUSAND_CUTS:b->cuts+=magic;break;
    case G_ACCURACY:b->accuracy+=magic;break;
    case G_ACROBATICS:case G_PREPARED:
        draw_cards(b,magic);discard_n(b,key==G_PREPARED?magic:1);break;
    case G_ADRENALINE:b->energy+=1+!!LEVEL(id);draw_cards(b,2);break;
    case G_AFTER_IMAGE:b->afterImage++;break;
    case G_ALCHEMIZE:{
        int slotId=empty_slot(b->run);
        if(slotId>=0)*slot(b->run,slotId)=roll_potion(b->run);
        break;}
    case G_DAGGER_SPRAY:series(b,id,WAVE_ALL,0,2);break;
    case G_ALL_OUT_ATTACK:case G_DIE_DIE_DIE:case G_GRAND_FINALE:
            for(int i=0;i<b->eN;i++)if(targetable(b->e+i))card_hit_enemy(b,i,card_damage(b,id,i));
        if(key==G_ALL_OUT_ATTACK&&b->handN){int pos=rand()%b->handN;toss(b,pop(b->hand,&b->handN,pos),pos);}
        break;
    case G_BACKFLIP:player_block(b,block);draw_cards(b,2);break;
    case G_STRIKE:case G_SLICE:case G_BACKSTAB:case G_MASTERFUL_STAB:case G_ENDLESS_AGONY:case G_SHIV:HIT();break;
    case G_BANE:series(b,id,t,dmg,b->e[t].poison?2:1);break;
    case G_BLADE_DANCE:make_shivs(b,magic,false);break;
    case G_BLUR:player_block(b,block);b->blur++;break;
    case G_BOUNCING_FLASK:
        b->flaskFrom=-1;b->flaskTo=random_enemy(b);
        series(b,id,WAVE_RANDOM,3,magic);
        break;
    case G_BULLET_TIME:
        for(int i=0;i<b->handN;i++)if(card_def(b->hand[i])->cost>=0)b->hand[i]|=FREE_TURN;
        debuff(&b->p,&b->noDraw,1);break;
    case G_BURST:b->burst+=magic;break;
    case G_CALCULATED_GAMBLE:{int n=b->handN;discard_n(b,n);draw_cards(b,n);break;}
    case G_CALTROPS:b->thorns+=magic;break;
    case G_CATALYST:poison_target(b,t,b->e[t].poison*(1+!!LEVEL(id)));break;
    case G_CHOKE:HIT();if(targetable(b->e+t))afflict(b,enemy,&b->e[t].choke,magic);break;
    case G_CLOAK_AND_DAGGER:player_block(b,block);make_shivs(b,magic,false);break;
    case G_CONCENTRATE:discard_n(b,magic);b->energy+=2;break;
    case G_CORPSE_EXPLOSION:
        poison_target(b,t,magic);if(targetable(b->e+t))afflict(b,enemy,&b->e[t].corpse,1);break;
    case G_CRIPPLING_POISON:case G_PIERCING_WAIL:
        for(int i=0;i<b->eN;i++)if(targetable(b->e+i)){
            Fighter*f=&b->e[i].f;
            if(key==G_PIERCING_WAIL){
                if(!f->artifact)b->restore[i]+=magic;
                afflict(b,f,&f->str,-magic);
            }else{poison_target(b,i,magic);afflict(b,f,&f->weak,2);}
        }break;
    case G_DAGGER_THROW:HIT();draw_cards(b,1);discard_n(b,1);break;
    case G_DASH:player_block(b,block);HIT();break;
    case G_DEADLY_POISON:case G_POISONED_STAB:
        if(key==G_POISONED_STAB)HIT();
        poison_target(b,t,magic);break;
    case G_DEFEND:case G_DEFLECT:player_block(b,block);break;
    case G_DISTRACTION:if(capacity(b)>0)add_hand(b,generate_card(b,T_SKILL)|FREE_TURN);break;
    case G_DODGE_AND_ROLL:player_block(b,block);b->nextBlock+=block;break;
    case G_DOPPELGANGER:b->nextEnergy+=energy+!!LEVEL(id);b->nextDraw+=energy+!!LEVEL(id);break;
    case G_ENVENOM:b->envenom++;break;
    case G_ESCAPE_PLAN:{
        int n=b->handN;draw_cards(b,1);
        if(b->handN>n&&card_def(b->hand[n])->type==T_SKILL)player_block(b,block);
        break;}
    case G_EVISCERATE:case G_FINISHER:case G_FLECHETTES:case G_RIDDLE_WITH_HOLES:case G_SKEWER:{
        int n=key==G_EVISCERATE?3:key==G_FINISHER?b->attacks:key==G_RIDDLE_WITH_HOLES?5:energy;
        if(key==G_FLECHETTES){
            n=0;for(int i=0;i<b->handN;i++)n+=card_def(b->hand[i])->type==T_SKILL;
        }
        series(b,id,t,dmg,n);
        break;}
    case G_EXPERTISE:draw_cards(b,magic-b->handN);break;
    case G_FLYING_KNEE:HIT();b->nextEnergy++;break;
    case G_FOOTWORK:b->p.dex+=magic;break;
    case G_GLASS_KNIFE:
        series(b,id,t,dmg,2);
        if(((id>>18)&255)<255){
            if(!replay){
                b->active+=RAMP_STEP;
                for(int i=0;i<b->queueN;i++)if(b->queue[i].replay&&b->queue[i].card==id)b->queue[i].card=b->active;
            }else if(b->discN&&DISC_OF(b)[b->discN-1]==(id&~RESET_TURN))DISC_OF(b)[b->discN-1]+=RAMP_STEP;
        }break;
    case G_HEEL_HOOK:HIT();if(enemy->weak){b->energy++;draw_cards(b,1);}break;
    case G_INFINITE_BLADES:b->blades++;break;
    case G_LEG_SWEEP:player_block(b,block);afflict(b,enemy,&enemy->weak,magic);break;
    case G_MALAISE:
        energy+=!!LEVEL(id);
        if(energy){afflict(b,enemy,&enemy->str,-energy);afflict(b,enemy,&enemy->weak,energy);}
        break;
    case G_NEUTRALIZE:case G_SUCKER_PUNCH:HIT();if(targetable(b->e+t))afflict(b,enemy,&enemy->weak,magic);break;
    case G_NIGHTMARE:select_from(b,PICK_NIGHT);break;
    case G_NOXIOUS_FUMES:b->fumes+=magic;break;
    case G_OUTMANEUVER:b->nextEnergy+=2+!!LEVEL(id);break;
    case G_PHANTASMAL_KILLER:b->doubleNext++;break;
    case G_PREDATOR:HIT();b->nextDraw+=2;break;
    case G_QUICK_SLASH:HIT();draw_cards(b,1);break;
    case G_REFLEX:case G_TACTICIAN:break; // Discard triggers only.
    case G_SETUP:select_from(b,PICK_SETUP);break;
    case G_SNEAKY_STRIKE:HIT();if(b->discards)b->energy+=2;break;
    case G_STORM_OF_STEEL:{int n=b->handN;discard_n(b,n);make_shivs(b,n,LEVEL(id)!=0);break;}
    case G_SURVIVOR:player_block(b,block);discard_n(b,1);break;
    case G_TERROR:afflict(b,enemy,&enemy->vuln,99);break;
    case G_TOOLS_OF_THE_TRADE:b->tools++;break;
    case G_UNLOAD:
        HIT();
        for(int i=b->handN-1;i>=0;i--)if(card_def(b->hand[i])->type!=T_ATTACK)toss(b,pop(b->hand,&b->handN,i),i);
        break;
    case G_WELL_LAID_PLANS:b->retain+=magic;break;
    case G_WRAITH_FORM:b->intangible+=magic;debuff(&b->p,&b->dexLoss,1);break;
