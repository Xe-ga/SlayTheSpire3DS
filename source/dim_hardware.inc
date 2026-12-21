// APT callbacks only pass edges to the main thread. No SD or gameplay in callbacks.
static volatile bool restArmed,restAsleep,restWake;
static bool accelActive;
static DimMotion motionInput;
static void dim_model(void){
    u8 model=0;
    if(R_SUCCEEDED(cfguInit())){
        if(R_SUCCEEDED(CFGU_GetSystemModel(&model)))
            dim2DS=model==CFG_MODEL_2DS||model==CFG_MODEL_N2DSXL;
        cfguExit();
    }
}
static void dim_stop_motion(void){
    if(accelActive)HIDUSER_DisableAccelerometer();
    accelActive=false;motionInput=(DimMotion){0};
}
static bool dim_turn(void){
    return st==ST_BATTLE&&!pausedBy&&!overlay&&!deckOpen&&!actTime&&!tutorial&&
        !mode&&!intro&&!outro&&!cardReady&&!endWarning&&!aiming&&!turn_locked()&&!battle_result(&bt);
}
static void dim_activate(int id){
    if((run.dimFlags&dim_charge(id))||!has_relic(&run,id))return;
    bool heal=id==I_DimensionalRest;
    if(heal&&(bt.p.hp>=bt.p.maxhp||has_relic(&run,I_MarkOfBloom)))return;
    run.dimFlags|=dim_charge(id);
    if(!dim_checkpoint()){
        run.dimFlags&=~dim_charge(id);sound(S_REJECT);return;
    }
    int hp[MAX_ENEMIES+1];remember(hp);
    if(heal){
        heal_battle(&bt,3);
        wounds[nextWound++%6]=(Wound){hp[0]-bt.p.hp,0,0};
    }
    else{
        player_block(&bt,5);
        power_notice(0,SHIELD,previous[0].block,bt.p.block,false);
    }
    effects(hp);flash_relic(&bt,id);sound(heal?S_HEAL:S_GUARD);
    fix_target(1);
    if(battle_result(&bt))after_battle();
}
static void dim_update(unsigned now){
    bool wake=restWake;restWake=false;
    bool active=dim_turn();
    restArmed=active&&!(run.dimFlags&dim_charge(I_DimensionalRest))&&has_relic(&run,I_DimensionalRest);
    if(wake&&restArmed){dim_activate(I_DimensionalRest);restArmed=false;}
    if(!active||(run.dimFlags&dim_charge(I_DimensionalDevice))||!has_relic(&run,I_DimensionalDevice)){
        dim_stop_motion();return;
    }
    bool trigger=false;
    if(dim2DS){
        if(!accelActive){
            accelActive=R_SUCCEEDED(HIDUSER_EnableAccelerometer());return;
        }
        accelVector v={0};hidAccelRead(&v);
        trigger=dim_tilt(&motionInput,v.x,v.y,v.z,now);
    }else trigger=dim_slider(&motionInput,osGet3DSliderState());
    if(trigger){dim_stop_motion();dim_activate(I_DimensionalDevice);}
}
