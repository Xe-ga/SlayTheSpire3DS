// Isolated, opt-in Azahar regression for the queue, ground contacts and repeated strikes.
static int fieldFrame,fieldFailures;
enum { FIRST_POSE=302, FIELD_STEP=8, FIELD_CASES=MONSTER_COUNT+6,
       TRIO=FIRST_POSE+FIELD_STEP*FIELD_CASES, SERIES=TRIO+32, SERIES_STEP=160,
       FAN=SERIES+3*SERIES_STEP, HURT=FAN+86, HEAT=HURT+160, GALLERY=HEAT+136, SHOW_FRAMES=102 };
static void rcPrepare(u32 *keys){
    int t=fieldFrame;
    *keys=0;
    if(t==0){
        selectedSilent=0;seenHints=ALL_HINTS;uiLang=0;tempo=1;
        useSeed=true;seedValue=37;variant=2;
        new_run();actTime=tutorial=0;run.floor=1;
        start_battle(ROOM_NORMAL);intro=0;
        bt.eN=1;init_enemy(&bt,bt.e,6,160);
        sel=target=0;bonesOn=true;rigFallback=false;
        bt.energy=5;bt.handN=10;
        for(int i=0;i<10;i++)bt.hand[i]=i%2?C_DEFEND:C_STRIKE;
        bt.hand[3]=C_ANGER;bt.hand[5]=C_CLEAVE;bt.hand[7]=C_BASH;
    }
    if(t==56||t==62||t==65||t==68){
        sel=t==56?0:t==62?4:t==65?2:5;
        confirm_card();
    }
    if(t==88||t==221)*keys=KEY_X;
    if(t==89&&(intentN!=3||endWarning||enemyPhase))fieldFailures++;
    if((t==98||t==140||t==182)&&
       (bt.cardsThisTurn!=2+(t-98)/42||cardTail.left!=12||!trail[1].left))fieldFailures++;
    if(t==222&&(!fxTime||intentN||endWarning||enemyPhase))fieldFailures++;
    if(t==224&&(turn_locked()||cardTail.left!=12))fieldFailures++;
    if(t==300&&(bt.handN!=6||turn_locked()||endWarning||bt.cardsThisTurn!=4))fieldFailures++;
    if(t>=FIRST_POSE&&t<TRIO&&(t-FIRST_POSE)%FIELD_STEP==0){
        int k=(t-FIRST_POSE)/FIELD_STEP;
        bool alt=k>=MONSTER_COUNT;
        if(alt)k=((int[]){1,4,9,GREEN_LOUSE,GIANT,AWAKENED})[k-MONSTER_COUNT];
        if(k==BYRD_DOWN){init_enemy(&bt,bt.e,BYRD,60);bt.e[0].wings=0;}
        else init_enemy(&bt,bt.e,k,60);
        if(k==AWAKENED){bt.e[0].phase=alt?2:1;wingWidth=alt?218:162;}
        if(k==4)bt.e[0].move=alt?4:0;
        if(k==9)bt.e[0].move=alt?3:0;
        if(k==GIANT)bt.e[0].turns=alt?5:1;
        if(alt&&(k==1||k==GREEN_LOUSE)){bt.e[0].curl=0;bt.e[0].f.block=6;}
        target=0;
    }
    if(t==TRIO){
        bt.beat=0; // Heart pose above is not part of the following battles.
        bt.eN=3;
        for(int i=0;i<3;i++)init_enemy(&bt,bt.e+i,((int[]){6,TASKMASTER,7})[i],50);
        target=2;
    }
    if(t==TRIO+16)bonesOn=false;
    if(t>=GALLERY){
        static const int cards[4][5]={
            {C_ANGER,C_HEAVY_BLADE,C_STRIKE,C_FLAME_BARRIER,C_SEARING_BLOW+UPGRADE},
            {G_DAGGER_SPRAY,G_POISONED_STAB,G_DAGGER_THROW,G_BOUNCING_FLASK,G_CATALYST},
            {D_ZAP,D_COLD_SNAP,D_METEOR_STRIKE,D_CLAW,D_RAINBOW},
            {W_WALLOP,W_ERUPTION,W_RAGNAROK,W_MEDITATE,W_WISH}};
        int i=(t-GALLERY)/SHOW_FRAMES,f=(t-GALLERY)%SHOW_FRAMES;
        if(!f){
            enemyPhase=PLAYER;bt.eN=1;target=0;sel=2;cardReady=false;
            init_enemy(&bt,bt.e,6,120);
            bt.p.block=0;bt.flame=0;bt.energy=5;bt.handN=5;
            run.silent=i;bt.slots=i==2?3:0;bt.orbN=0;
            memcpy(bt.hand,cards[i],sizeof cards[i]);
        }
        if(f==21){cardReady=true;*keys=KEY_A;}
        if(f==22&&bt.cardsThisTurn!=8+i)fieldFailures++;
        if(i==1&&f>=45&&bt.pick)*keys=KEY_A;
        if(i==2&&f==39&&(!cardTail.left||cardTail.card!=D_METEOR_STRIKE||bt.orbN!=1))fieldFailures++;
        if(i==2&&f==SHOW_FRAMES-1&&bt.orbN!=3)fieldFailures++;
        if(f==SHOW_FRAMES-1&&bt.pick)fieldFailures++;
    }else if(t>=HEAT){
        int f=t-HEAT;
        if(!f){
            enemyPhase=PLAYER;bt.eN=2;target=sel=0;
            for(int i=0;i<2;i++)init_enemy(&bt,bt.e+i,i?7:6,50);
            bt.p.block=0;bt.energy=2;bt.handN=bt.drawN=1;
            bt.fire=6;bt.hand[0]=C_SHRUG_IT_OFF;bt.draw[0]=C_BURN;
            cardReady=true;*keys=KEY_A;
        }
        if(f==1)for(int i=0;i<2;i++)
            if(bt.e[i].f.hp!=44||fires[i].loss!=6||fires[i].source!=C_FIRE_BREATHING||damage[i+1])fieldFailures++;
        if(f==65){
            bt.eN=1;bt.p.block=25;bt.flame=4;bt.fire=0;
            init_enemy(&bt,bt.e,GREMLIN_LEADER,100);
            enemyIndex=hitIndex=actionMove=bt.e[0].move=0;
            set_phase(WINDUP,38);phaseTime=2;
        }
        if(f==67||f==91||f==115){
            int hits=(f-67)/24+1;
            if(bt.e[0].f.hp!=100-hits*4||fires[0].loss!=4||fires[0].age||
               fires[0].source!=C_FLAME_BARRIER||damage[1]||bt.p.block!=25-hits*6||bt.p.hp!=72)fieldFailures++;
        }
    }else if(t>=HURT){
        int f=t-HURT;
        if(!f){
            bt.p.hp=80;bt.p.block=3;bt.handN=4;bt.energy=2;sel=0;
            bt.hand[0]=C_BLOODLETTING;bt.hand[1]=C_BURN+UPGRADE;
            bt.hand[2]=bt.hand[3]=C_BURN;
            cardReady=true;*keys=KEY_A;
        }
        if(f==1&&(bt.p.hp!=77||harm.n!=1||harm.lost!=3||bt.p.block!=3))fieldFailures++;
        if(f==43){
            if(turn_locked()||cardTail.left!=12)fieldFailures++;
            *keys=KEY_X;
        }
        if(f==44&&(bt.p.hp!=72||bt.p.block||!show_end_harm()||harm.lost!=5||
                   harm.blocked!=3||harm.n!=2||harm.source[0].copies!=2))fieldFailures++;
        if(f==100){
            enemyPhase=PLAYER;bt.p.block=5;bt.handN=1;bt.hand[0]=C_BURN;sel=0;
            *keys=KEY_X;
        }
        if(f==101&&(bt.p.hp!=72||bt.p.block!=3||!show_end_harm()||harm.lost||harm.blocked!=2))fieldFailures++;
    }else if(t>=FAN){
        if(t==FAN){
            init_enemy(&bt,bt.e,6,160);bt.p.hp=80;bt.energy=4;
            bt.handN=6;sel=0;
            bt.hand[0]=C_STRIKE;bt.hand[1]=C_DEFEND;bt.hand[2]=C_ANGER;
            bt.hand[3]=C_STRIKE;bt.hand[4]=C_CLEAVE;bt.hand[5]=C_BASH;
        }
        if(t==FAN+20||t==FAN+25||t==FAN+29){
            sel=t==FAN+20?0:t==FAN+25?3:1;
            confirm_card();
        }
        if(t==FAN+59&&(bt.handN!=5||queued_at(1)!=2||queued_at(3)!=1||sel!=2))fieldFailures++;
        if(t==FAN+61||t==FAN+62)*keys=KEY_B;
        if(t==FAN+84&&(intentN||turn_locked()||bt.handN!=5))fieldFailures++;
    }else if(t>=SERIES){
        int j=(t-SERIES)/SERIES_STEP,age=(t-SERIES)%SERIES_STEP;
        int count=((int[]){3,4,2})[j];
        if(!age){
            bonesOn=true;bt.eN=1;target=enemyIndex=hitIndex=impact=0;
            init_enemy(&bt,bt.e,((int[]){GREMLIN_LEADER,STAB_BOOK,CHAMP})[j],160);
            actionMove=bt.e[0].move=j==2?6:0;
            if(j==1)bt.e[0].guard=count;
            bt.p.hp=80;bt.p.block=0;
            set_phase(WINDUP,38);phaseTime=2;
        }
        // Run the actual combat clock, including every intermediate hit.
        int last=2+24*(count-1);
        if(age>=2&&age<last+38){
            int expected=age>=last?count:1+(age-2)/24;
            if(hitIndex!=expected||enemyPhase!=(expected<count?REPEAT_HIT:RECOVER))fieldFailures++;
            if(bt.p.hp!=80-expected*(j==2?10:6))fieldFailures++;
        }
        if(age==last+37)enemyPhase=PLAYER;
    }
}
static void rcCapture(void){
    char path[64];
    int t=fieldFrame;
    if(t==94||t==98||t==100||t==102||t==106||t==110||t==112||t==145||t==199||t==240||t==299)
        snprintf(path,sizeof path,"sdmc:/hand%d.bgr",t);
    else if(t>=FIRST_POSE&&t<TRIO&&(t-FIRST_POSE)%FIELD_STEP==7)
        snprintf(path,sizeof path,"sdmc:/enemy%d.bgr",(t-FIRST_POSE)/FIELD_STEP);
    else if(t==TRIO+12||t==TRIO+28)
        snprintf(path,sizeof path,"sdmc:/slavers%s.bgr",bonesOn?"":"-fallback");
    else if(t==FAN+59||t==FAN+85)snprintf(path,sizeof path,"sdmc:/fan%d.bgr",t-FAN);
    else if(t==HEAT+12||t==HEAT+21||t==HEAT+78||t==HEAT+102||t==HEAT+126)
        snprintf(path,sizeof path,"sdmc:/heat%d.bgr",t-HEAT);
    else if(t==HURT+23||t==HURT+63||t==HURT+125)
        snprintf(path,sizeof path,"sdmc:/hurt%d.bgr",t-HURT);
    else if(t>=GALLERY&&((t-GALLERY)%SHOW_FRAMES==18||(t-GALLERY)%SHOW_FRAMES==39))
        snprintf(path,sizeof path,"sdmc:/art%d-%d.bgr",(t-GALLERY)/SHOW_FRAMES,(t-GALLERY)%SHOW_FRAMES);
    else if(t>=SERIES&&t<FAN){
        int age=(t-SERIES)%SERIES_STEP;
        int j=(t-SERIES)/SERIES_STEP;
        if(age<3||(age-3)%12||age>((int[]){51,75,27})[j])return;
        snprintf(path,sizeof path,"sdmc:/strike%d-%d.bgr",j,(age-3)/12);
    }else return;
    if(st!=ST_BATTLE||rigFallback)fieldFailures++;
    FILE *f=fopen(path,"wb");
    if(!f){fieldFailures++;return;}
    for(int j=0;j<2;j++){
        const u8 *fb=gfxGetFramebuffer(j?GFX_BOTTOM:GFX_TOP,GFX_LEFT,NULL,NULL);
        size_t size=(j?320:400)*240*3;
        GSPGPU_InvalidateDataCache(fb,size);
        static u8 sample[400*240*3];
        for(size_t i=0;i<size;i++)sample[i]=((const volatile u8 *)fb)[i];
        if(fwrite(sample,1,size,f)!=size)fieldFailures++;
    }
    fclose(f);
}
static bool rcFrame(unsigned elapsed,bool isNew){
    (void)elapsed;
    if(++fieldFrame<GALLERY+4*SHOW_FRAMES)return false;
    FILE *f=fopen("sdmc:/field.done","w");
    if(f){fprintf(f,"new=%d poses=%d cards=%d errors=%d\n",isNew,FIELD_CASES,bt.cardsThisTurn,fieldFailures);fclose(f);}
    return true;
}
