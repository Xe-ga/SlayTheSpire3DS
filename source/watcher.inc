case W_ALPHA:insert_draw(b,created(b,W_BETA));break;
    case W_BETA:insert_draw(b,created(b,W_OMEGA));break;
    case W_OMEGA:b->omega+=magic;break;
    case W_BATTLE_HYMN:b->hymn+=magic;break;
    case W_BLASPHEMY:b->blasphemy=1;stance(b,DIVINITY);break;
    case W_BOWLING_BASH:{
        int count=0;for(int j=0;j<b->eN;j++)count+=targetable(b->e+j);
        series(b,id,t,dmg,count);break;
    }
    case W_BRILLIANCE:case W_STRIKE:case W_FLURRY_OF_BLOWS:case W_WEAVE:case W_SMITE:
    case W_THROUGH_VIOLENCE:case W_WINDMILL_STRIKE:case W_SANDS_OF_TIME:case W_SIGNATURE_MOVE:HIT();break;
    case W_CARVE_REALITY:HIT();materialize(b,W_SMITE,1);break;
    case W_COLLECT:b->collect+=energy+!!LEVEL(id);break;
    case W_CONCLUDE:b->ending=2; /* fall through */
    case W_CONSECRATE:series(b,id,WAVE_ALL,0,1);break;
    case W_CONJURE_BLADE:{
        int n=energy+!!LEVEL(id);if(n>255)n=255;
        insert_draw(b,created(b,W_EXPUNGER+n*RAMP_STEP));break;
    }
    case W_EXPUNGER:series(b,id,t,dmg,(id>>18)&255);break;
    case W_CRESCENDO:stance(b,WRATH);break;
    case W_CRUSH_JOINTS:HIT();if(b->lastType==1+T_SKILL)afflict(b,&b->e[t].f,&b->e[t].f.vuln,magic);break;
    case W_CUT_THROUGH_FATE:HIT();scry(b,magic,1);break;
    case W_DECEIVE_REALITY:player_block(b,block);materialize(b,W_SAFETY,1);break;
    case W_DEFEND:case W_PROTECT:case W_SAFETY:case W_PERSEVERANCE:case W_SPIRIT_SHIELD:player_block(b,block);break;
    case W_DEUS_EX_MACHINA:materialize(b,W_MIRACLE,magic);break;
    case W_DEVA_FORM:b->deva+=magic;break;
    case W_DEVOTION:b->devotion+=magic;break;
    case W_EMPTY_BODY:player_block(b,block);stance(b,STANCE_NONE);break;
    case W_EMPTY_FIST:HIT();stance(b,STANCE_NONE);break;
    case W_EMPTY_MIND:draw_cards(b,magic);stance(b,STANCE_NONE);break;
    case W_ERUPTION:HIT();stance(b,WRATH);break;
    case W_ESTABLISHMENT:b->establish+=magic;break;
    case W_EVALUATE:player_block(b,block);insert_draw(b,created(b,W_INSIGHT));break;
    case W_FASTING:b->p.str+=magic;b->p.dex+=magic;debuff(&b->p,&b->fasting,1);break;
    case W_FEAR_NO_EVIL:{Move intent=enemy_intent(&b->e[t]);bool attack=intent.type==M_ATTACK||(intent.val>0&&intent.hits>0);HIT();if(attack)stance(b,CALM);break;}
    case W_FLYING_SLEEVES:series(b,id,t,dmg,2);break;
    case W_FOLLOW_UP:HIT();if(b->lastType==1+T_ATTACK)b->energy++;break;
    case W_FOREIGN_INFLUENCE:foreign_choice(b,LEVEL(id)>0);break;
    case W_FORESIGHT:b->foresee+=magic;break;
    case W_HALT:player_block(b,block+(b->stance==WRATH?adjust_block(b,magic):0));break;
    case W_INDIGNATION:
        if(b->stance!=WRATH)stance(b,WRATH);
        else for(int j=0;j<b->eN;j++)if(targetable(b->e+j))afflict(b,&b->e[j].f,&b->e[j].f.vuln,magic);
        break;
    case W_INNER_PEACE:if(b->stance==CALM)draw_cards(b,magic);else stance(b,CALM);break;
    case W_JUDGMENT:if(b->e[t].f.hp<=magic)marked_damage(b,t,b->e[t].f.hp);break;
    case W_JUST_LUCKY:
        // Suspend the attack (including on-play hooks) while the draw pile is open.
        b->scryHit=dmg+1;b->scryBlock=block;scry(b,magic,0);break;
    case W_LESSONS_LEARNED:{
        HIT();Enemy*e=b->e+t;
        if(!e->alive&&e->kind!=DAGGER&&e->kind!=TORCH&&e->kind!=BRONZE_ORB&&(e->kind!=DARKLING||battle_result(b)==1)){
            int *list=index_pool(b->run->deckN),n=0;
            for(int j=0;j<b->run->deckN;j++)if(upgradable(DECK_OF(b->run)[j]))list[n++]=j;
            if(n){int j=list[rand()%n];DECK_OF(b->run)[j]=upgraded(DECK_OF(b->run)[j]);}
        }break;
    }
    case W_LIKE_WATER:b->likeWater+=magic;break;
    case W_MASTER_REALITY:b->master=1;break;
    case W_MEDITATE:b->remaining=magic;select_from(b,PICK_MEDITATE);if(!b->pick)meditate_done(b);break;
    case W_MENTAL_FORTRESS:b->fortress+=magic;break;
    case W_NIRVANA:b->nirvana+=magic;break;
    case W_OMNISCIENCE:select_from(b,PICK_OMNI);break;
    case W_PRAY:mantra(b,magic);insert_draw(b,created(b,W_INSIGHT));break;
    case W_PRESSURE_POINTS:
        afflict(b,&b->e[t].f,&b->e[t].mark,magic);
        for(int j=0;j<b->eN;j++)if(targetable(b->e+j)&&b->e[j].mark)marked_damage(b,j,b->e[j].mark);
        break;
    case W_PROSTRATE:mantra(b,magic);player_block(b,block);break;
    case W_RAGNAROK:series(b,id,WAVE_RANDOM,0,magic);break;
    case W_REACH_HEAVEN:HIT();insert_draw(b,created(b,W_THROUGH_VIOLENCE));break;
    case W_RUSHDOWN:b->rushdown+=magic;break;
    case W_SANCTITY:player_block(b,block);if(b->lastType==1+T_SKILL)draw_cards(b,magic);break;
    case W_SASH_WHIP:HIT();if(b->lastType==1+T_ATTACK)afflict(b,&b->e[t].f,&b->e[t].f.weak,magic);break;
    case W_SCRAWL:draw_cards(b,MAX_HAND-b->handN);break;
    case W_SIMMERING_FURY:b->fury+=magic;break;
    case W_STUDY:b->study+=magic;break;
    case W_SWIVEL:player_block(b,block);b->swivel++;break;
    case W_TALK_TO_THE_HAND:HIT();afflict(b,&b->e[t].f,&b->e[t].talk,magic);break;
    case W_TANTRUM:series(b,id,t,dmg,magic);break;
    case W_THIRD_EYE:player_block(b,block);scry(b,magic,0);break;
    case W_TRANQUILITY:stance(b,CALM);break;
    case W_VAULT:b->vault=1;b->ending=2;break;
    case W_VIGILANCE:player_block(b,block);stance(b,CALM);break;
    case W_WALLOP:{int hp=b->e[t].f.hp;HIT();player_block(b,hp-b->e[t].f.hp);break;}
    case W_WAVE_OF_THE_HAND:b->waveHand+=magic;break;
    case W_WHEEL_KICK:HIT();draw_cards(b,magic);break;
    case W_WISH:
        b->pick=PICK_WISH;b->optionN=3;
        for(int j=0;j<3;j++)OPTIONS_OF(b)[j]=W_BECOME_ALMIGHTY+j+(LEVEL(id)?UPGRADE:0);
        break;
    case W_WORSHIP:mantra(b,magic);break;
    case W_WREATHE_OF_FLAME:b->firstAttack+=magic;break;
    case W_MIRACLE:b->energy+=1+!!LEVEL(id);break;
    case W_INSIGHT:draw_cards(b,magic);break;
