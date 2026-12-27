    // Resolution is kept on the normal battle queue. hHits is 0, 1 or 2.
    case H_Strike_Hermit:HIT();break;
    case H_Defend_Hermit:player_block(b,block);break;
    case H_Snapshot:{
        int before=enemy->hp;HIT();
        int lost=before-(enemy->hp>0?enemy->hp:0);
        if(lost>0&&hHits)player_block(b,lost*hHits);
        break;
    }
    case H_Desperado:HIT();if(((id>>18)&255)<10)b->active+=RAMP_STEP;break;
    case H_Headshot:card_hit_enemy(b,t,dmg*(1+hHits));break;
    case H_Quickdraw:HIT();draw_cards(b,magic);b->nextDraw--;break;
    case H_WideOpen:HIT();if(targetable(b->e+t))afflict(b,enemy,&enemy->vuln,magic);break;
    case H_Covet:
        if(b->handN)select_from(b,PICK_HERM_DISCARD);
        else draw_cards(b,magic);
        break;
    case H_HighCaliber:
        HIT();if(capacity(b)>0)add_hand(b,hermit_product(id,energy));break;
    case H_BodyArmor:
        if(b->handN)select_from(b,PICK_HERM_DISCARD);else player_block(b,block);
        break;
    case H_Snipe:b->hDouble++;if(LEVEL(id))b->aim=1;break;
    case H_CalledShot:HIT();if(lastDeadOn)draw_cards(b,1);break;
    case H_Dissolve:player_block(b,block);b->blur+=2;break;
    case H_BlackWind:HIT();break;
    case H_Purgatory:case H_Grudge:
        for(int j=0;j<b->eN&&b->p.hp>0;j++)if(targetable(b->e+j))card_hit_enemy(b,j,card_damage(b,id,j));
        break;
    case H_ShadowCloak:b->aimBlock+=magic;break;
    case H_FatalDesire:b->hDesire++;break;
    case H_Gambit:
        for(int j=0;j<magic&&b->handN<MAX_HAND;j++){
            int pick=-1,n=0;
            for(int i=0;i<b->discN;i++)if(card_def(DISC_OF(b)[i])->type==T_ATTACK&&!(rand()%++n))pick=i;
            if(pick<0)break;
            add_hand(b,h_discount(b,pop(DISC_OF(b),&b->discN,pick),1));
        }
        break;
    case H_Roughhouse:HIT();if(hHits)player_block(b,block*hHits);break;
    case H_Malice:
        if(!b->handN){HIT();break;}
        b->hAmount=dmg;select_from(b,PICK_HERM_DISCARD);break;
    case H_Deadeye:HIT();b->p.str+=magic*hHits;break;
    case H_GhostlyPresence:
        player_block(b,block);
        for(int k=0;k<hHits;k++)for(int j=0;j<b->eN;j++)if(targetable(b->e+j))
            afflict(b,&b->e[j].f,&b->e[j].f.weak,magic);
        break;
    case H_Adapt:b->hAdapt++;break;
    case H_Dive:player_block(b,block);b->plate+=hHits*magic;break;
    case H_FlashPowder:
        player_block(b,block);
        for(int j=0;j<b->eN;j++)if(targetable(b->e+j))afflict(b,&b->e[j].f,&b->e[j].f.str,-magic);
        break;
    case H_Roulette:{HIT();int n=b->handN;discard_n(b,n);draw_cards(b,n);break;}
    case H_Midnight:case H_Manifest:
        player_block(b,block);
        if(capacity(b)>0)add_hand(b,hermit_product(id,energy));
        break;
    case H_Glare:afflict(b,enemy,&enemy->weak,magic);afflict(b,enemy,&enemy->vuln,magic);break;
    case H_TakeCover:{
        if(capacity(b)>0)add_hand(b,hermit_product(id,energy));
        break;
    }
    case H_Misfire:HIT();if(capacity(b)>0)insert_draw(b,hermit_product(id,energy));break;
    case H_SprayPray:
        series(b,id,WAVE_RANDOM,0,3);if(capacity(b)>0)insert_draw(b,hermit_product(id,energy));break;
    case H_Scavenge:b->plate+=magic;if(hHits)gain_gold(b->run,hHits*(LEVEL(id)?10:5));break;
    case H_ImpendingDoom:break;
    case H_MementoCard:
        for(int j=0;j<b->eN;j++)if(targetable(b->e+j))afflict(b,&b->e[j].f,&b->e[j].f.vuln,magic);
        debuff(&b->p,&b->p.vuln,magic);break;
    case H_Shortfuse:HIT();break;
    case H_Spite:
        for(int j=b->handN-1;j>=0;j--)if(card_def(b->hand[j])->cost==-2)exhaust_card(b,pop(b->hand,&b->handN,j));
        player_block(b,block);draw_cards(b,magic);break;
    case H_Feint:case H_Horror:case H_NoHoldsBarred:
        if(key==H_Feint)player_block(b,block);
        if(key==H_NoHoldsBarred){b->nextEnergy--;b->hDrained++;}
        for(int j=0;j<b->eN&&b->p.hp>0;j++)if(targetable(b->e+j)){
            Enemy *foe=b->e+j;
            if(key==H_NoHoldsBarred)card_hit_enemy(b,j,card_damage(b,id,j));
            if(!targetable(foe))continue;
            afflict(b,&foe->f,&foe->s5Mark,magic);
            if(key==H_Horror)foe->holdMark=1;
        }
        break;
    case H_LowProfile:player_block(b,block);break;
    case H_Cheat:
        b->hForced=hHits;
        if(!b->drawN&&b->discN){
            while(b->discN)DRAW_OF(b)[b->drawN++]=pop(DISC_OF(b),&b->discN,rand()%b->discN);
            on_shuffle(b);
        }
        b->optionN=magic<b->drawN?magic:b->drawN;
        for(int j=0;j<b->optionN;j++)OPTIONS_OF(b)[j]=b->drawN-1-j;
        if(b->optionN)b->pick=PICK_HERM_CHEAT;else b->hForced=0;
        break;
    case H_Vantage:{
        player_block(b,block);int n=b->handN;
        if(hHits)draw_cards(b,magic*hHits);
        for(int j=n;j<b->handN;j++)b->hand[j]=upgraded(b->hand[j]);
        break;
    }
    case H_Brawl:b->hBrawl+=magic;break;
    case H_Combo:b->hCombo+=magic;break;
    case H_BigShot:b->hBig+=magic;break;
    case H_OverwhelmingPower:
        b->energy+=3;draw_cards(b,LEVEL(id)?4:3);b->hPower+=magic;break;
    case H_Maintenance:
        b->hStrike+=magic;b->p.dex+=LEVEL(id)?2:1;
        if(((id>>18)&255)<99)b->active+=RAMP_STEP;
        break;
    case H_EternalForm:b->hEternal+=4;break;
    case H_FullyLoaded:
        for(int j=b->drawN-1;j>=0&&b->handN<MAX_HAND;j--)if(h_basic(DRAW_OF(b)[j]))add_hand(b,pop(DRAW_OF(b),&b->drawN,j));
        break;
    case H_Gestalt:b->ward+=2;debuff(&b->p,&b->p.vuln,magic);break;
    case H_RoundhouseKick:
        for(int j=0;j<b->eN&&b->p.hp>0;j++)if(targetable(b->e+j)){
            bool passive=enemy_intent(b->e+j).type!=M_ATTACK;
            card_hit_enemy(b,j,card_damage(b,id,j));
            if(passive&&targetable(b->e+j))afflict(b,&b->e[j].f,&b->e[j].hStunned,1);
        }
        break;
    case H_CursedWeapon:
        lose_to_card(b,id,magic);if(b->p.hp>0)HIT();if(b->run->hWeapon<999)b->run->hWeapon++;break;
    case H_Enervate:HIT();b->energy+=hHits;if(hHits)draw_cards(b,hHits);break;
    case H_Ricochet:HIT();series(b,id,WAVE_RANDOM,0,b->hTriggered);break;
    case H_TrackingShot:b->aim=1;series(b,id,t,dmg,2);break;
    case H_LoneWolf:select_from(b,PICK_HERM_DISCARD);break;
    case H_HighNoon:b->hNoon++;break;
    case H_Reprieve:heal_battle(b,magic);break;
    case H_TakeAim:b->aimTurn=1;if(LEVEL(id))b->aim=1;break;
    case H_Magnum:{
        int hits=b->handN<6?b->handN:6;
        discard_n(b,hits);
        if(b->pick){b->hAmount=dmg;b->hCounter=hits;}
        else series(b,id,t,dmg,hits);
        break;
    }
    case H_Determination:b->p.hDetermined++;break;
    case H_Showdown:
        HIT();
        for(int j=b->handN-1;j>=0&&b->queueN<16;j--)if(card_def(b->hand[j])->strike)
            b->queue[b->queueN++]=(AutoPlay){pop(b->hand,&b->handN,j),t,b->energy,false,true};
        break;
    case H_LuckOfTheDraw:
        for(int sum=0;sum<magic&&b->handN<MAX_HAND;){
            int n=b->handN;draw_cards(b,1);if(n==b->handN)break;
            int cost=card_cost(b,b->hand[n]);if(cost>0)sum+=cost;
        }
        break;
    case H_Coalescence:player_block(b,block);b->hCoalesce+=magic;break;
    case H_PistolWhip:HIT();if(targetable(b->e+t))afflict(b,enemy,&b->e[t].s5Mark,magic);break;
    case H_DeadMansHand:
        discard_n(b,b->handN);
        for(int j=0;j<magic&&b->drawN&&b->handN<MAX_HAND;j++){
            int best=0,score=-1;
            for(int i=0;i<b->drawN;i++){
                int rarity=card_def(DRAW_OF(b)[i])->rarity;
                int rank=rarity<=R_RARE?rarity+1:0;
                if(rank>score){best=i;score=rank;}
            }
            add_hand(b,pop(DRAW_OF(b),&b->drawN,best));
        }
        break;
    case H_DeadOrAlive:b->hFatal=energy>0;series(b,id,t,dmg,energy);break;
    case H_GoldenBullet:
        HIT();
        if(!targetable(b->e+t)&&c->cost>GENETIC_BONUS(id)){
            for(int j=0;j<b->run->deckN;j++)if(DECK_OF(b->run)[j]==(id&0x1ffff)){
                DECK_OF(b->run)[j]+=1024;break;
            }
            b->active+=1024;
        }
        break;
    case H_HoleUp:player_block(b,block);debuff(&b->p,&b->p.weak,magic);break;
    case H_ItchyTrigger:HIT();for(int j=0;j<hHits;j++)if(b->handN){
        int i=rand()%b->handN;b->hand[i]=h_discount(b,b->hand[i],magic);
    }break;
    case H_EyeOfTheStorm:b->aim=1;if(b->energy<b->maxEnergy)b->energy=b->maxEnergy;break;
    case H_FinalCanter:series(b,id,t,dmg,h_curses(b->hand,b->handN));break;
    case H_HeroicBravado:b->ward++;if(((id>>18)&255)<99)b->active+=RAMP_STEP*magic;break;
    case H_FromBeyond:
        for(int j=0;j<b->burntN&&!battle_result(b);j++){
            int i=random_enemy(b);if(i<0)break;
            Enemy *e=b->e+i;int saved=e->f.block;e->f.block=0;
            raw_enemy(b,i,magic);e->f.block+=saved;
        }
        break;
    case H_Virtue:{
        int *bad[]={&b->p.weak,&b->p.vuln,&b->p.frail,&b->p.net,&b->noBlock,&b->noDraw,&b->constrict,&b->hex,&b->bias,&b->hPower};
        for(unsigned j=0;j<sizeof bad/sizeof *bad;j++)*bad[j]=*bad[j]>magic?*bad[j]-magic:0;
        if(b->p.str<0){b->p.str+=magic;if(b->p.str>0)b->p.str=0;}
        if(b->p.dex<0){b->p.dex+=magic;if(b->p.dex>0)b->p.dex=0;}
        break;
    }
