// Use the same action queue as cards, but do not exhaust normal auto-plays.
static void play_top(Battle*b,int n){
    b->autoBudget=MAX_PILE;b->active=C_DEFEND;b->replay=true;b->forceBurn=0;
    while(n-->0&&b->queueN<16){
        if(!b->drawN&&b->discN){
            while(b->discN)DRAW_OF(b)[b->drawN++]=pop(DISC_OF(b),&b->discN,rand()%b->discN);
            on_shuffle(b);
        }
        if(!b->drawN)break;
        memmove(b->queue+1,b->queue,b->queueN*sizeof(AutoPlay));b->queueN++;
        b->queue[0]=(AutoPlay){DRAW_OF(b)[--b->drawN],random_enemy(b),b->energy,false,true};
    }
    resume_actions(b);
}
void start_powers(Battle*b){
    watcher_open(b);
    if(b->turn==1&&PROC(OldLocket)&&capacity(b)>0)add_hand(b,H_MementoCard);
    for(int j=0;j<b->hDesire&&capacity(b)>0;j++)add_hand(b,K_INJURY);
    generate_blue(b,false,b->hello,false);generate_blue(b,true,b->creative,false);
    make_shivs(b,b->blades+3*(b->turn==1&&HAS(NinjaScroll)),false);
    for(int i=0;i<b->nightN;i++)for(int j=0;j<3&&capacity(b)>0;j++)add_hand(b,b->night[i]);
    b->nightN=0;
    if(b->tools){
        b->active=C_DEFEND;b->replay=1;
        draw_cards(b,b->tools);discard_n(b,b->tools);
    }
    if(b->turn==1&&(HAS(Toolbox)||HAS(GamblingChip))){
        b->replay=1;b->active=C_DEFEND;b->toolbox=HAS(Toolbox);
        if(HAS(GamblingChip)){b->chosen=0;b->handLimit=b->handN;select_from(b,PICK_GAMBLE);}
        continue_opening(b);
    }
    for(int i=0;i<b->magnet&&capacity(b)>0;i++)add_hand(b,generate_card(b,3));
    if(b->mayhem)play_top(b,b->mayhem);
    if(b->hAdapt&&!b->pick&&b->handN){
        b->hAdaptPending=b->hAdapt;b->active=H_Adapt;b->replay=true;
        b->hPrevious=b->hReturn=0;select_from(b,PICK_HERM_ADAPT);
    }
}
bool drink(Battle*b,int i,int t){
    Run*r=b->run;
    if(b->orbPhase||b->channelLeft||pending_strikes(b)||(unsigned)i>=slots(r)||b->pick||battle_result(b))return false;
    int p=*slot(r,i);
    if((HAS(BartenderGlass)&&b->hGlass>=2)||(p==P_Eclipse&&(!b->burntN||b->handN>=MAX_HAND)))return false;
    if(!p||p==P_FairyPotion||(p==P_SmokeBomb&&b->room==ROOM_BOSS))return false;
    Fighter*f=(unsigned)t<b->eN&&targetable(b->e+t)?&b->e[t].f:NULL;
    if(!f&&(p==P_BlackBile||p==P_PoisonPotion||p==P_FirePotion||p==P_WeakenPotion||p==P_FearPotion))return false;
    if(p==P_LiquidMemories&&(!b->discN||b->handN==MAX_HAND))return false;
    if(!b->handN&&(p==P_GamblersBrew||p==P_Elixir))return false;
    *slot(r,i)=0;b->hitCount=0;b->replay=true;b->active=C_DEFEND;b->autoBudget=MAX_PILE;
    int k=1+PROC(SacredBark);
    if(PROC(ToyOrnithopter))heal_battle(b,5);
    if(PROC(BartenderGlass)){b->hGlass++;if(!HAS(Sozu))*slot(r,i)=roll_potion(r);}
    switch(p){
    case P_Tonic:b->ward+=k;break;
    case P_BlackBile:afflict(b,f,&b->e[t].s5Mark,6*k);break;
    case P_Eclipse:b->copies=k;select_from(b,PICK_HERM_VOID);break;
    case P_BottledMiracle:materialize(b,W_MIRACLE,2*k);break;
    case P_StancePotion:b->pick=PICK_STANCE;OPTIONS_OF(b)[0]=W_CRESCENDO;OPTIONS_OF(b)[1]=W_TRANQUILITY;b->optionN=2;break;
    case P_Ambrosia:stance(b,DIVINITY);break;
    case P_FocusPotion:b->focus+=2*k;break;
    case P_PotionOfCapacity:add_slots(b,2*k);break;
    case P_EssenceOfDarkness:channel_many(b,O_DARK,b->slots*k);break;
    case P_PoisonPotion:poison_target(b,t,6*k);break;
    case P_CunningPotion:make_shivs(b,3*k,true);break;
    case P_GhostInAJar:b->intangible+=k;break;
    case P_EnergyPotion:b->energy+=2*k;break;
    case P_BlockPotion:player_block(b,12*k);break;
    case P_BloodPotion:heal_battle(b,b->p.maxhp*k/5);break;
    case P_Elixir:case P_GamblersBrew:
        b->handLimit=b->handN;b->chosen=0;select_from(b,p==P_Elixir?PICK_PURGE:PICK_GAMBLE);break;
    case P_HeartOfIron:b->plate+=6*k;break;
    case P_DexterityPotion:b->p.dex+=2*k;break;
    case P_ExplosivePotion:damage_all_raw(b,10*k);break;
    case P_FirePotion:fire_enemy(b,S5_END+P_FirePotion,t,20*k);break;
    case P_StrengthPotion:b->p.str+=2*k;break;
    case P_SwiftPotion:draw_cards(b,3*k);break;
    case P_WeakenPotion:afflict(b,f,&f->weak,3*k);break;
    case P_FearPotion:afflict(b,f,&f->vuln,3*k);break;
    case P_AttackPotion:case P_SkillPotion:case P_PowerPotion:case P_ColorlessPotion:draft(b,p-P_AttackPotion,k);break;
    case P_SteroidPotion:b->p.str+=5*k;debuff(&b->p,&b->flex,5*k);break;
    case P_SpeedPotion:b->p.dex+=5*k;debuff(&b->p,&b->tempDex,5*k);break;
    case P_BlessingOfTheForge:for(int j=0;j<b->handN;j++)b->hand[j]=upgraded(b->hand[j]);break;
    case P_RegenPotion:b->regen+=5*k;break;
    case P_AncientPotion:b->p.artifact+=k;break;
    case P_LiquidBronze:b->thorns+=3*k;break;
    case P_EssenceOfSteel:b->plate+=4*k;break;
    case P_DuplicationPotion:b->dup+=k;break;
    case P_DistilledChaosPotion:play_top(b,3*k);break;
    case P_LiquidMemories:b->copies=k;select_from(b,PICK_MEMORY);break;
    case P_CultistPotion:b->ritual+=k;break;
    case P_FruitJuice:r->maxhp+=5*k;b->p.maxhp+=5*k;heal_battle(b,5*k);break;
    case P_SneckoOil:draw_cards(b,5*k);
        for(int j=0;j<b->handN;j++)if(card_cost(b,b->hand[j])>=0)b->hand[j]=set_cost(b->hand[j]&~RESET_TURN,rand()%4);
        break;
    case P_SmokeBomb:b->escaped=1;break;
    case P_EntropicBrew:for(int j=0;j<slots(r);j++)if(!*slot(r,j)&&!HAS(Sozu))*slot(r,j)=roll_potion(r);break;
    }
    return true;
}

