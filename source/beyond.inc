// Act III has two easy encounters. Darklings occur in both pools.
static int beyond_group(unsigned *seed,int n,int last,int older){
    int pool[8],count=0;
    for(int i=n<2?1:4;i<=(n<2?3:11);i++){
        if(i==last||i==older||(i==10&&(last==1||older==1)))continue;
        if(n==2&&((i==6&&last==3)||(i==8&&last==2)))continue;
        pool[count++]=i;
    }
    return pool[roll(seed,count)];
}
static void beyond_spawn(Battle*b,int g){
    switch(g){
    case 1:case 10:for(int i=0;i<3;i++)spawn(b,DARKLING);break;
    case 2:spawn(b,WALKER);break;
    case 3:case 6:case 8:{
        int set[]={SPIKER,SPIKER,REPULSOR,REPULSOR,EXPLODER,EXPLODER};
        if(g==8)spawn(b,WALKER);
        sample(b,set,6,g==8?2:g==3?3:4);
        break;}
    case 4:spawn(b,GROWTH);break;
    case 5:spawn(b,TRANSIENT);break;
    case 7:spawn(b,MAW);break;
    case 9:for(int i=0;i<3;i++){spawn(b,5);int d=b->e[i].difficulty;b->e[i].f.str=d>=17?5:d>=2?4:3;b->e[i].f.block=d>=17?9:6;b->e[i].move=ai(b,3);}break;
    case 11:spawn(b,MASS);break;
    case 12:spawn(b,GIANT);break;
    case 13:spawn(b,NEMESIS);break;
    case 14:spawn(b,DAGGER);spawn(b,REPTOMANCER);spawn(b,DAGGER);break;
    }
}
static int beyond_move(Battle*b,Enemy*e,int r){
    int t=e->turns,a=e->move;
    bool twice=a==e->previous;
    switch(e->kind){
    case WALKER:return twice&&a>=0?1-a:r>=60;
    case SPIKER:return e->guard<19&&a!=1&&r<50;
    case EXPLODER:return t>=2;
    case REPULSOR:return a!=1&&r<20;
    case DARKLING:
        if(!t)return r<50?2:0;
        // Only the outer pair can use the double attack. Reroll illegal moves.
        for(int i=0;i<12;i++){
            if(r<40){
                if(a!=1&&e!=b->e+1)return 1;
                r=40+ai(b,60);
            }
            if(r<70)return a==2?0:2;
            if(a!=0||!twice)return 0;
            r=ai(b,100);
        }
        return a==2?0:2;
    case GROWTH:return !b->constrict&&a!=2&&(e->difficulty>=17||r>=50)?2:a==0?1:0;
    case MAW:return !t?0:a==1||a==3?2:r<50?1:3;
    case MASS:{
        int next=r<10?0:r<30?1:r<60?2:r<90||e->netUsed?3:4;
        return next==a?(next+1)%4:next;}
    case GIANT:return t>=(e->difficulty>=18?3:4)?2:a>=0&&twice?1-a:r<50;
    case NEMESIS:return !t?(r<50?2:0):a!=1&&e->previous!=1&&r<30?1:a!=2&&(r>=65||twice)?2:0;
    case REPTOMANCER:return !t?0:a!=0&&companions(b,e)<4&&r<33?0:a!=2&&r>66?2:1;
    case DAGGER:return t!=0;
    case TIME_EATER:
        if(!e->phase&&e->f.hp*2<e->f.maxhp)return 3;
        return a!=2&&r<20?2:(a==0&&twice)||(a!=1&&r>=60)?1:0;
    case AWAKENED:
        if(!e->phase)return t&&a!=1&&(r<25||twice);
        if(a==2)return 3;
        if(twice&&(a==4||a==5))return 9-a;
        return r<50?4:5;
    case DONU:case DECA:return t%2;
    case SPIRE_SHIELD:return t%3==2?2:t%3==1?1-a:r<50;
    case SPIRE_SPEAR:return !t?0:t%3==1?1:t%3==2?2:0;
    case HEART_BOSS:return !t?0:t%3==0?3:t%3==1?(r<50?1:2):3-a;
    default:return 0;
    }
}
static void add_to_draw(Battle*b,int card){
    if(!reserve_piles(b,pile_total(b)+2))return;
    int j=ai(b,b->drawN+1);
    if(j!=b->drawN)DRAW_OF(b)[b->drawN]=DRAW_OF(b)[j];
    DRAW_OF(b)[j]=card;b->drawN++;
}
static void beyond_special(Battle*b,Enemy*e,int a){
    Fighter*p=&b->p;
    switch(e->kind){
    case WALKER:if(!a){add_to_draw(b,C_BURN);status(b,C_BURN,1);}e->f.str+=e->difficulty>=17?5:3;break;
    case SPIKER:if(a)e->guard+=2;break;
    case EXPLODER:if(a)e->alive=false;break;
    case DARKLING:if(a==2&&e->difficulty>=17)e->f.str+=2;break;
    case GROWTH:if(a==2)debuff(p,&b->constrict,e->difficulty>=17?12:10);break;
    case TRANSIENT:e->f.str=0;if(e->turns>=(e->difficulty>=17?5:4))e->alive=false;break;
    case MAW:if(!a&&!HAS(Turnip))debuff(p,&p->frail,e->difficulty>=17?5:3);break;
    case MASS:
        if(a==2)gain_block(&e->f,16);
        if(a==3){debuff(p,&p->vuln,2);if(!HAS(Ginger))debuff(p,&p->weak,2);}
        if(a==4){e->netUsed=1;acquire_card(b->run,K_PARASITE);}
        break;
    case NEMESIS:if(a==2)status(b,C_BURN,e->difficulty>=18?5:3);break;
    case REPTOMANCER:
        for(int n=e->difficulty>=18?2:1;!a&&n>0&&companions(b,e)<4;n--){
            int j=0;while(j<b->eN&&b->e[j].alive)j++;
            if(j<MAX_ENEMIES){
                if(j==b->eN)b->eN++;
                init_enemy(b,b->e+j,DAGGER,0);b->e[j].newborn=true;b->restore[j]=0;
            }
        }
        if(a==1&&!HAS(Ginger))debuff(p,&p->weak,1);
        break;
    case DAGGER:if(a)e->alive=false;else status(b,C_WOUND,1);break;
    case TIME_EATER:
        if(a==1){debuff(p,&b->lessDraw,2);if(e->difficulty>=19)status(b,C_SLIMED,2);}
        if(a==2){gain_block(&e->f,20);if(!HAS(Ginger))debuff(p,&p->weak,1);if(e->difficulty>=19&&!HAS(Turnip))debuff(p,&p->frail,1);}
        if(a==3){if(e->difficulty>=19)gain_block(&e->f,32);e->phase=1;e->f.hp=e->f.maxhp/2;e->poison=e->corpse=e->choke=e->f.weak=e->f.vuln=0;if(e->f.str<0)e->f.str=0;}
        break;
    case AWAKENED:
        if(a==2){e->phase=2;e->f.hp=e->f.maxhp;e->poison=e->corpse=e->choke=e->f.weak=e->f.vuln=0;}
        if(a==4)add_to_draw(b,C_VOID);
        break;
    case DONU:case DECA:case SPIRE_SHIELD:case SPIRE_SPEAR:
        if(e->kind==DECA&&!a)status(b,C_DAZED,2);
        if(e->kind==SPIRE_SHIELD){
            if(!a)debuff(p,&p->str,-1);
            if(a==2)gain_block(&e->f,e->difficulty>=18?99:intent_damage(b,e,enemy_intent(e).val));
        }
        if(e->kind==SPIRE_SPEAR&&!a){
            if(e->difficulty>=18){
                for(int i=0;i<2&&reserve_piles(b,pile_total(b)+2);i++){
                    DRAW_OF(b)[b->drawN++]=C_BURN;
                    if(b->cardMoved)b->cardMoved(C_BURN,TO_DRAW);
                }
            }else status(b,C_BURN,2);
        }
        for(int i=0;i<b->eN;i++)if(b->e[i].alive){
            Fighter*f=&b->e[i].f;
            if(e->kind==DONU&&!a)f->str+=3;
            if(e->kind==DECA&&a){gain_block(f,16);if(e->difficulty>=19)b->e[i].armor+=3;}
            if(e->kind==SPIRE_SPEAR&&a==2)f->str+=2;
            if(e->kind==SPIRE_SHIELD&&a==1)gain_block(f,30);
        }
        break;
    case HEART_BOSS:
        if(!a){
            if(!HAS(Ginger))debuff(p,&p->weak,2);
            if(!HAS(Turnip))debuff(p,&p->frail,2);
            for(int id=C_WOUND;id<=C_VOID;id++)add_to_draw(b,id);
        }
        if(a==3){
            if(e->f.str<0)e->f.str=0;
            e->f.str+=2;
            switch(++e->phase){
            case 1:e->f.artifact+=2;break;
            case 2:b->beat++;break;
            case 3:e->guard+=3;break;
            case 4:e->f.str+=10;break;
            default:e->f.str+=50;break;
            }
        }
        break;
    }
}
