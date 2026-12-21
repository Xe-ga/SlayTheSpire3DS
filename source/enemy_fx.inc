// Relative time in simulation frames. Contact is zero even for repeated attacks.
enum EnemyEffect { SLASH_HIT, CRUSH_HIT, JAWS_HIT, RAY_HIT, FIRE_HIT, STAB_HIT,
                   TAP_HIT,HEAVY_HIT,VERTICAL_HIT,CLEAVE_HIT,BLOOD_HIT,VICE_HIT,GOLD_HIT };
static enum EnemyEffect attack_style(int k,int m){
    switch(k){
    case HEXA:case COLLECTOR:case WIZARD:case EXPLODER:case TIME_EATER:case DECA:case DONU:return FIRE_HIT;
    case 4:return m==3?CLEAVE_HIT:m==6?HEAVY_HIT:CRUSH_HIT;
    case 8:case BRONZE_ORB:return RAY_HIT;
    case AUTOMATON:return m==3?RAY_HIT:SLASH_HIT;
    case WALKER:case NEMESIS:return m==1?HEAVY_HIT:FIRE_HIT;
    case MAW:return m==3?JAWS_HIT:CRUSH_HIT;
    case SNECKO:case REPTOMANCER:return m==1?JAWS_HIT:SLASH_HIT;
    case 5:return m==0?JAWS_HIT:TAP_HIT;
    case SNAKE_PLANT:return JAWS_HIT;
    case PARASITE:return m==1?JAWS_HIT:m==2?CRUSH_HIT:TAP_HIT;
    case 0:case 3:case 9:case 12:case 13:case 18:case 19:case SPIKE_L:
    case GROWTH:case SLIME_BOSS:case TRANSIENT:case SPIRE_SHIELD:return CRUSH_HIT;
    case 1:case 10:case 15:case 16:case GREEN_LOUSE:case TORCH:case BYRD_DOWN:return TAP_HIT;
    case BYRD:return m==2?HEAVY_HIT:m==4?CRUSH_HIT:TAP_HIT;
    case 2:case 17:case SPIKER:case REPULSOR:return STAB_HIT;
    case 6:case 7:return m?SLASH_HIT:STAB_HIT;
    case STAB_BOOK:case POINTY:return VERTICAL_HIT;
    case DAGGER:return m?HEAVY_HIT:STAB_HIT;
    case CENTURION:case SPHERE:case DARKLING:return m==2||(k==DARKLING&&m==1)?TAP_HIT:CRUSH_HIT;
    case CHOSEN:return m==2?FIRE_HIT:m==4?HEAVY_HIT:STAB_HIT;
    case TASKMASTER:case GREMLIN_LEADER:return HEAVY_HIT;
    case CHAMP:return m==1?TAP_HIT:GOLD_HIT;
    case BEAR:return m==1?SLASH_HIT:CRUSH_HIT;
    case HEART_BOSS:return m==1?BLOOD_HIT:VICE_HIT;
    case MASS:return m==1?TAP_HIT:m==3?HEAVY_HIT:CRUSH_HIT;
    case AWAKENED:return m==0?SLASH_HIT:m==3?CRUSH_HIT:FIRE_HIT;
    case SPIRE_SPEAR:return m==0?FIRE_HIT:SLASH_HIT;
    case GIANT:return m?CRUSH_HIT:FIRE_HIT;
    case 11:case 14:case MUGGER:case ROMEO:case MYSTIC:return SLASH_HIT;
    default:return SLASH_HIT;
    }
}
static void incoming_fx(int heroX){
    if(enemyPhase<WINDUP||enemyPhase>RECOVER||enemyIndex<0||enemyIndex>=bt.eN)return;
    Enemy*e=bt.e+enemyIndex;
    if(!e->alive&&!regrowing(e))return;
    int k=e->kind;
    int move=enemyPhase==WINDUP?e->move:actionMove;
    Move m=ENEMIES[k].moves[move];
    int x=foe_x(enemyIndex);
    float q=1-phaseTime/(float)phaseLength;
    float strength=softFx?.44f:1;
    if((k==AWAKENED&&move==2)||(k==DARKLING&&move>=3)){
        if(k==DARKLING&&move==3)return;
        float cy=effect_height(enemyIndex);
        if(enemyPhase==WINDUP&&k==AWAKENED){
            // Pull the periphery inward. Keep the HUD clear even on Old 3DS.
            float pulse=sinf(q*3.14159f)*strength;
            for(int j=0;j<(softFx?8:26);j++){
                float angle=j*2.4f;
                float r=42+fmodf(1-q+j*.319f,1)*167;
                float px=x+cosf(angle)*r,py=cy+sinf(angle)*r*.66f;
                if(py>48&&py<204)
                    paint(GLOW,px-54,py-5,108,10,angle,0x020611,.94f*pulse);
            }
            float shine=clamp((q-.5f)*2,0,1)*strength;
            paint(GLOW,x-98,cy-32,140,64,0,0x46dcff,shine);
            paint(GLOW,x-140,cy-4,220,8,0,0xcaffff,shine);
        }else if(enemyPhase==RECOVER){
            float a=clamp(4*(1-q),0,1);
            int hp=k==AWAKENED?e->f.maxhp:e->f.maxhp/2;
            for(int j=0;j<(softFx?4:14);j++){
                float t=fmodf(q+j*.217f,1),w=k==AWAKENED?104:62;
                float px=x+w*(fmodf(j*.382f,1)-.5f),py=184-t*74;
                paint(FX_glowSpark2,px-4,py-11,8,22,0,j%2?0xf8ff92:0xffffff,
                    a*strength*sinf(t*3.14159f));
            }
            if(q<.94f)center(x,cy-42-22*q,22,0x8dff38,"%d",hp);
        }
        return;
    }
    if(k==AWAKENED&&move==3&&enemyPhase==WINDUP){
        for(int j=0;j<2;j++){
            float t=clamp((q-.23f*j)*1.42f,0,1),w=26+122*t;
            paint(FX_combat_blurWave,x-w*.5f-42*t,151-w*.41f,w,w*.82f,0,
                j?0xb069ff:0x7352ea,sinf(t*3.14159f)*strength);
        }
        return;
    }
    if(k==AWAKENED&&move==4){
        if(enemyPhase==WINDUP){
            float t=q*q;
            paint(FX_attack_poison,x-39+(heroX-x+16)*t,127-38*sinf(t*3.14159f),46,46,q,0xbaff47,strength);
        }else paint(FX_attack_poison,heroX-39,106,78,78,0,0xaaff35,strength*(1-q));
        return;
    }
    if(k==8&&m.type==M_DAZE&&enemyPhase==WINDUP){
        float y=122;
        for(int j=0;j<2;j++){
            float t=(q-j*.34f)*1.6f;
            if(t<0||t>1)continue;
            float r=15+83*t,a=strength*sinf(t*3.14159f);
            paint(FX_combat_blurWave,x-r,y-r,2*r,2*r,t,0xb8a6ff,a);
            paint(GLOW,x-r,y-r,r*2,r*2,0,0x99dfff,a*.65f);
            for(int l=0;l<18;l++){
                float v=l*.349066f+.13f*t;
                paint(FX_glowSpark2,x+r*cosf(v)-4,y+r*sinf(v)-4,8,8,v,0xe0ccff,a);
            }
        }
        return;
    }
    if(m.type!=M_ATTACK){
        if(enemyPhase!=RECOVER)return;
        float f=sinf(q*3.14159f)*strength;
        if((k==COLLECTOR&&move==3)||(k==HEART_BOSS&&move==0)){
            u32 color=k==COLLECTOR?0x41ff96:0xd93cff;
            for(int j=0;j<5;j++){
                float xx=heroX+32*cosf(j*1.26f+4*q);
                paint(FX_combat_verticalAura,xx-15,115-47*q+10*sinf(j),30,87,0,color,f*.6f);
            }
        }else if(m.type==M_BLOCK){
            paint(FX_attack_shield,x-22,effect_height(enemyIndex)-18*q,44,49,0,0x96eaff,f);
        }else if(m.type==M_BUFF||m.type==M_CHARGE){
            float y=effect_height(enemyIndex);
            if(k==4&&move==4){
                // The Guardian folds into its shell. Glint along the metal edge.
                for(int j=-1;j<=1;j++)
                    paint(FX_glowSpark2,x-6+j*22,y+17-24*q+abs(j)*7,12,16,0,0xffdc8d,f);
            }else{
                paint(GLOW,x-30,y-25,60,50,0,0xf4ce77,.32f*f);
                if(!softFx)for(int j=-1;j<=1;j++)paint(FX_buffVFX1+j+1,x-8+j*13,y+5-q*37,16,28,0,0xe6d891,f*.74f);
            }
        }else if(m.type==M_NET||m.type==M_WEAK||m.type==M_VULN||m.type==M_FRAIL||m.type==M_DRAIN){
            paint(VFX_WEB,heroX-30,116,60,60,q*.2f,0xd591ff,f);
        }
        return;
    }
    enum EnemyEffect style=attack_style(k,move);
    bool next=enemyPhase==WINDUP||enemyPhase==REPEAT_HIT;
    int hit=next?hitIndex:hitIndex-1;
    float dir=x>heroX?1:-1;
    float t=1-clamp(phaseTime/(float)duration(16),0,1);
    if(next&&t>0){
        float fromX=x,fromY=k==8?132:effect_height(enemyIndex);
        if(k==HEXA){
            int j=hit%6;
            fromX+=((int[]){-23,23,41,23,-23,-41})[j];
            fromY=124+((int[]){-33,-33,0,33,33,0})[j];
        }
        if(style==RAY_HIT){
            float dx=heroX-fromX,dy=152-fromY;
            float len=sqrtf(dx*dx+dy*dy),angle=atan2f(dy,dx);
            paint(GLOW,x-25,fromY-25,50,50,0,0x78caff,t*strength);
            float beam=clamp((t-.54f)*2.2f,0,1);
            paint(FX_combat_laserThin,fromX+dx*beam/2-len*beam/2,fromY+dy*beam/2-5,len*beam,10,angle,0x7eeeff,beam*strength);
        }else if(style==BLOOD_HIT){
            for(int j=0;j<5;j++){
                float u=clamp(t-j*.043f,0,1),r=8-j;
                float px=fromX+(heroX-fromX)*u,py=fromY+(150-fromY)*u+((hit%3)-1)*25*sinf(u*3.14159f);
                paint(GLOW,px-r*1.4f,py-r,r*2.8f,r*2,0,0xff1c39,strength);
            }
        }else if(style==FIRE_HIT){
            u32 color=k==HEXA||k==COLLECTOR?0x4dffac:0xff713f;
            for(int j=softFx?2:6;j>=0;j--){
                float u=t-j*.043f;if(u<=0)continue;
                float px=fromX+(heroX-fromX)*u,py=fromY+(152-fromY)*u-27*sinf(u*3.14159f);
                float r=15-j*1.6f;
                paint(GLOW,px-r,py-r,2*r,2*r,0,color,.84f);
                if(j==0)paint(FX_combat_flame4+(tick/4)%3,px-12,py-17,24,34,-dir*1.57f,color,1);
            }
        }else if(style==JAWS_HIT){
            paint(FX_combat_biteTop,heroX-34,96+29*t,68,31,0,0xffe0b2,t*strength);
            paint(FX_combat_biteBot,heroX-34,176-26*t,68,31,0,0xffe0b2,t*strength);
        }else if(style==STAB_HIT||style==SLASH_HIT){
            float u=clamp((t-.56f)/.44f,0,1);
            float length=64*u;
            paint(FX_combat_streak,heroX-length*.5f,149,length,6,
                  (hit+1)%2?.22f:-.63f,0xffdfac,u*.7f*strength);
        }
    }
    if(enemyPhase==WINDUP||q>.62f)return;
    float a=(1-q/.62f)*strength;
    u32 tint=blocked&&damage[0]==0?0x87eaff:0xff754b;
    if(k==8&&style==RAY_HIT){
        float fade=clamp(1-q*3,0,1)*strength;
        for(int j=0;j<6;j++){
            box(j*4,0,4,240,0x8abfff,fade*(6-j)*.08f);
            box(396-j*4,0,4,240,0x8abfff,fade*(6-j)*.08f);
        }
    }
    if(style==VICE_HIT){
        for(int side=-1;side<=1;side+=2){
            float dx=side*(6+52*q);
            paint(FX_combat_verticalImpact,heroX+dx-16,89,32,120,.15f*side,0xff3163,a);
        }
        paint(FX_attack_blunt_heavy,heroX-46,103,92,92,0,0xff969b,a);
    }else if(style==CLEAVE_HIT){
        paint(FX_combat_cleave,heroX-53,123+hitIndex*7,x-heroX+76,31,.12f*(hitIndex-2),0xffe5c2,a);
    }else if(style==HEAVY_HIT||style==GOLD_HIT){
        paint(FX_attack_slash_heavy,heroX-53,116,106,69,hitIndex%2?.14f:-.51f,style==GOLD_HIT?0xffd345:tint,a);
    }else if(style==VERTICAL_HIT){
        paint(FX_attack_slash_vertical,heroX-8,102,16,101,.14f,WHITE,a);
    }else if(style==CRUSH_HIT){
        paint(FX_combat_weightyImpact,heroX-44,109,88,86,.2f,tint,a);
        paint(FX_combat_verticalImpact,heroX-13,52+24*q,26,116,0,0xffdf96,a);
    }else if(style==SLASH_HIT||style==STAB_HIT){
        float h=style==STAB_HIT?13:54;
        float w=68+20*clamp(q*8,0,1);
        paint(style==STAB_HIT?FX_attack_slash_horizontal:FX_attack_slash1,heroX-w/2,152-h/2,w,h,hitIndex%2?.22f:-.63f,tint,a);
    }else if(k==8&&style==RAY_HIT){
        float dx=heroX-x,len=sqrtf(dx*dx+400),angle=atan2f(20,dx);
        float left=(heroX+x-len)*.5f;
        paint(FX_combat_laserThick,left,130,len,24,angle,0x49cfff,a);
        paint(FX_combat_laserThin,left,137,len,10,angle,0xecffff,a);
        paint(GLOW,x-22,110,44,44,0,0x77eaff,a);
        paint(GLOW,heroX-30,122,60,60,0,0xd8ffff,a);
    }else if(style==RAY_HIT)paint(FX_combat_laserThick,(x+heroX)/2.f-fabsf(x-heroX)/2,136,fabsf(x-heroX),16,-.08f*dir,0xb8faff,a);
    else if(style==FIRE_HIT)paint(FX_attack_fire,heroX-36,111-32*q,72,80,0,k==HEXA?0x86ffbc:tint,a);
    else paint(FX_attack_blunt_light,heroX-29,119,58,58,0,tint,a);
    if(softFx)return;
    for(int j=0;j<13;j++){
        float angle=j*2.4f+hitIndex,dist=12+65*(1-(1-q)*(1-q));
        float px=heroX+cosf(angle)*dist,py=153+sinf(angle)*dist*.74f+32*q*q;
        paint(FX_combat_strikeLine2,px-10,py-2,20,4,angle,j%2?0xffc442:tint,a);
    }
}
