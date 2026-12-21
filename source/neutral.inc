    case C_APOTHEOSIS:{
        int *pile[]={DRAW_OF(b),DISC_OF(b),b->hand,BURNT_OF(b)},n[]={b->drawN,b->discN,b->handN,b->burntN};
        for(int i=0;i<4;i++)for(int j=0;j<n[i];j++)pile[i][j]=upgraded(pile[i][j]);
        break;}
    case C_BANDAGE_UP:heal_battle(b,magic);break;
    case C_BLIND:case C_TRIP:
        for(int j=0;j<b->eN;j++)if(b->e[j].alive&&(j==t||LEVEL(id))){
            Fighter*f=&b->e[j].f;afflict(b,f,key==C_BLIND?&f->weak:&f->vuln,magic);
        }break;
    case C_METAMORPHOSIS:case C_CHRYSALIS:
        for(int i=0;i<magic;i++)insert_draw(b,set_cost(generate_card(b,key==C_CHRYSALIS?T_SKILL:T_ATTACK),0));
        break;
    case C_DARK_SHACKLES:if(!enemy->artifact)b->restore[t]+=magic;afflict(b,enemy,&enemy->str,-magic);break;
    case C_DEEP_BREATH:
        while(b->discN)insert_draw(b,DISC_OF(b)[--b->discN]);
        on_shuffle(b);draw_cards(b,magic);break;
    case C_DISCOVERY:draft(b,-1,1);break;
    case C_DRAMATIC_ENTRANCE:
        for(int i=0;i<b->eN;i++)card_hit_enemy(b,i,card_damage(b,id,i));
        break;
    case C_ENLIGHTENMENT:
        for(int i=0;i<b->handN;i++)if(card_cost(b,b->hand[i])>1)b->hand[i]=LEVEL(id)?set_cost(b->hand[i],1):b->hand[i]|ONE_TURN;
        break;
    case C_FINESSE:player_block(b,block);draw_cards(b,1);break;
    case C_FLASH_OF_STEEL:HIT();draw_cards(b,1);break;
    case C_FORETHOUGHT:b->handLimit=LEVEL(id)?b->handN:1;select_from(b,PICK_BOTTOM);break;
    case C_GOOD_INSTINCTS:player_block(b,block);break;
    case C_HAND_OF_GREED:HIT();if(!b->e[t].alive)gain_gold(b->run,magic);break;
    case C_IMPATIENCE:{
        int n=0;for(int i=0;i<b->handN;i++)n+=card_def(b->hand[i])->type==T_ATTACK;
        if(!n)draw_cards(b,magic);
        break;}
    case C_JACK_OF_ALL_TRADES:case C_TRANSMUTATION:
        for(int i=0;i<(key==C_JACK_OF_ALL_TRADES?magic:energy)&&capacity(b)>0;i++){
            int card=generate_card(b,3);
            if(key==C_TRANSMUTATION)card=(LEVEL(id)?upgraded(card):card)|FREE_TURN;
            add_hand(b,card);
        }break;
    case C_MADNESS:cheaper(b,true);break;
    case C_MAGNETISM:b->magnet++;break;
    case C_MASTER_OF_STRATEGY:draw_cards(b,magic);break;
    case C_MAYHEM:b->mayhem++;break;
    case C_MIND_BLAST:case C_SWIFT_STRIKE:HIT();break;
    case C_PANACEA:b->p.artifact+=magic;break;
    case C_PANACHE:b->panache+=magic;break;
    case C_PANIC_BUTTON:player_block(b,block);debuff(&b->p,&b->noBlock,magic);break;
    case C_PURITY:b->handLimit=magic;select_from(b,PICK_PURGE);break;
    case C_SADISTIC_NATURE:b->sadist+=magic;break;
    case C_SECRET_TECHNIQUE:case C_SECRET_WEAPON:b->chosen=key==C_SECRET_WEAPON?T_ATTACK:T_SKILL;select_from(b,PICK_FETCH);break;
    case C_THE_BOMB:b->bomb[2]+=magic;break;
    case C_THINKING_AHEAD:draw_cards(b,2);select_from(b,PICK_WAR);break;
    case C_VIOLENCE:
        for(int i=0;i<magic;i++){
            int *pool=index_pool(b->drawN),n=0;
            for(int j=0;j<b->drawN;j++)if(card_def(DRAW_OF(b)[j])->type==T_ATTACK)pool[n++]=j;
            if(!n)break;
            add_hand(b,pop(DRAW_OF(b),&b->drawN,pool[rand()%n]));
        }break;

