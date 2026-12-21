static const u32 orbColors[]={0x90c1db,0xffec53,0x77eeff,0xce87ff,0xff9759};
static void orb_icon(int k,float x,float y,float d,float alpha){
    if(d<1||alpha<=0)return;
    if(k==O_FROST)for(int i=0;i<2;i++)paint(SLOT_frostLeft+i,x-d/2,y-d/2,d,d,0,0xffffff,alpha);
    paint(SLOT_empty1+k,x-d/2,y-d/2,d,d,0,k?0xffffff:0xb4e6ff,alpha);
    if(!k)paint(SLOT_empty2,x-d/2,y-d/2,d,d,0,0xffffff,alpha*.72f);
}
static int orb_step(void){return bt.slots>6?292/bt.slots:46;}
static int orb_x(int i){return 160+(bt.slots-1-2*i)*orb_step()/2;}
static void orb_input(u32 k,touchPosition p){
    if(!bt.slots||(k&(KEY_B|KEY_X))||((k&KEY_TOUCH)&&p.py>=197)){
        set_mode(1);return;
    }
    int dir=(k&(KEY_DLEFT|KEY_L|KEY_A))?1:(k&(KEY_DRIGHT|KEY_R))?-1:0;
    int prev=orbIndex;
    orbIndex=(orbIndex+bt.slots+dir)%bt.slots;
    if((k&KEY_TOUCH)&&p.py>=30&&p.py<=79)
        for(int i=0;i<bt.slots;i++)if(abs(p.px-orb_x(i))<=orb_step()/2){orbIndex=i;break;}
    if(prev!=orbIndex)sound(S_HOVER);
}
static void orb_description(char *dst,size_t cap,const Battle *b,Orb orb,bool evoke){
    static const char *passive[]={"","В конце хода наносит %d урона случайному врагу.","В конце хода даёт %d защиты.","В конце хода накапливает ещё %d урона.","В начале хода даёт %d энергии."};
    static const char *evoked[]={"","При разрядке наносит %d урона случайному врагу.","При разрядке даёт %d защиты.","При разрядке наносит %d урона врагу с наименьшим запасом ОЗ.","При разрядке даёт %d энергии. Фокус не влияет на Плазму."};
    int n=orb_value(b,orb,evoke);
    if(orb.kind==O_LIGHTNING&&b->electro){
        if(evoke)ui_print(dst,cap,"%s   %d",tr("Разрядка"),n);
        else ui_print(dst,cap,"%s   %d",tr("Молнии поражают всех противников"),n);
    }else ui_print(dst,cap,evoke?evoked[orb.kind]:passive[orb.kind],n);
}
static bool orb_details(void){
    static const char *names[]={"Слот для сфер","Молния","Лёд","Тьма","Плазма"};
    Orb o=orbIndex<bt.orbN?bt.orbs[orbIndex]:(Orb){0};
    int kind=o.kind;
    page_keys(160,9,134);
    center(160,7,17,orbColors[kind],"%s   %d / %d",names[kind],orbIndex+1,bt.slots);
    for(int i=0;i<bt.slots;i++){
        int x=orb_x(i),k=i<bt.orbN?bt.orbs[i].kind:0,d=orb_step()-3;
        if(i==orbIndex){
            paint(GLOW,x-d,53-d,2*d,2*d,0,orbColors[k],.9f);
            reticle(x,53,d-11,d-11,AMBER);
        }
        orb_icon(k,x,53,d,i==orbIndex?1:.73f);
    }
    tooltip(6,81,308,112);
    bool fits=true;
    if(!kind)fit_text("Зарядите сферу, чтобы заполнить этот слот.",NULL,0,22,118,(tl_box){276,52,10,15,2,3,TL_CENTER},ICE,true);
    else for(int j=0;j<2;j++){
        int value=orb_value(&bt,o,j),y=89+j*49;
        char label[512];
        orb_description(label,sizeof label,&bt,o,j);
        if(j)box(20,136,280,1,0x648997,.6f);
        art(j?FX_combat_orbFlareInner:SLOT_empty1+kind,13,y+2,41,41);
        center(34,y+12,value>99?14:18,j?AMBER:ICE,"%d",value);
        tl_box area={239,44,9,14,1,4,TL_LEFT};
        tl_result r=fit_text(label,NULL,0,0,0,area,WHITE,false);
        fits&=r.consumed==strlen(label);
        fit_text(label,NULL,0,59,y+(44-r.height)/2,area,j?0xffe3ac:WHITE,true);
    }
    button(6,199,119,37,"B  Назад",false);
    art(POW_focus,149,207,20,20);
    center(234,209,14,ICE,"%s  %+d",tr("Фокус"),bt.focus);
    return fits;
}
// Keep the first slot at the right, close to the enemy. Split long queues into two arcs.
static void draw_slots(int heroX){
    if(!bt.slots)return;
    float slide=0;
    for(int j=0;j<6;j++)if(flashes[j].life&&flashes[j].removed){
        float t=clamp(flashes[j].age/(float)duration(16),0,1);
        slide=fmaxf(slide,(1-t)*(1-t));
    }
    // Leave room above the head for both rows, including the idle sway.
    int slotY=186-fieldHeight[run.silent]-22;
    int group=bt.slots>5?5:bt.slots;
    int centerX=heroX<65?65:heroX;
    float step=group>4?23:group==4?27:32;
    for(int i=bt.slots-1;i>=0;i--){
        Orb o=i<bt.orbN?bt.orbs[i]:(Orb){0};
        int row=i/5,n=row?bt.slots-5:group;
        float pos=(n-1)*.5f-i%5;
        float x=centerX+step*pos,y=slotY+row*25-(bt.slots>5?20:0)+pos*pos*2+1.6f*sinf(tick*.055f+i);
        int d=group>=4?29:34;
        u32 color=orbColors[o.kind];
        float birth=1,pulse=0;
        for(int j=0;j<6;j++){
            OrbFlash *f=flashes+j;
            if(!f->life||f->slot!=i||f->kind!=o.kind||f->evoke)continue;
            float q=f->age/(float)f->life;
            if(f->channel)birth=fminf(birth,clamp(q*1.55f,0,1));
            else pulse=fmaxf(pulse,sinf(3.14159f*q));
        }
        if(slide>0&&o.kind&&birth==1&&i+1<bt.slots){
            int prevRow=(i+1)/5;
            float oldPos=((prevRow?bt.slots-5:group)-1)*.5f-(i+1)%5;
            x+=(oldPos-pos)*step*slide;
            y+=((prevRow-row)*25+2*(oldPos*oldPos-pos*pos))*slide;
        }
        if(o.kind){
            float grow=1-birth;
            y+=grow*grow*18;
            float scale=1-grow*grow*grow+.19f*sinf(birth*3.14159f)+.19f*pulse;
            paint(GLOW,x-d*.8f,y-d*.8f,d*1.6f,d*1.6f,0,color,(.43f+.28f*pulse)*birth);
            orb_icon(o.kind,x,y,d*scale,clamp(birth*2,0,1));
            if(!softFx&&o.kind==O_LIGHTNING&&birth>.5f){
                int seed=tick+17*i,frame=(seed%28)/3;
                if(frame<5)paint(ARC_1+frame,x-22,y-22,44,44,seed/28*2.4f,0xfff491,.88f);
            }
            int value=orb_value(&bt,o,o.kind==O_DARK);
            if(birth>.5f)center(x,y+1,value>99?9:12,WHITE,"%d",value);
        }else orb_icon(0,x,y,d,.82f);
        if(mode==4&&orbIndex==i)reticle(x,y,19,19,ICE);
    }
    for(int j=0;j<6;j++){
        const OrbFlash*f=flashes+j;
        if(!f->life||f->slot<0)continue;
        float q=f->age/(float)f->life,fall=1-q;
        float flash=clamp(1-1.45f*q,0,1)*(softFx?.38f:1.f);
        int row=f->slot/5,n=row?bt.slots-5:group;
        float pos=(n-1)*.5f-f->slot%5;
        float x=centerX+step*pos,y=slotY+row*25-(bt.slots>5?20:0)+pos*pos*2;
        u32 c=orbColors[f->kind];
        if(f->evoke){
            float u=clamp(q*2,0,1);
            y-=u*16;x+=u*12;
            orb_icon(f->kind,x,y,32*(1-u*u),1-u*u);
        }
        if(f->channel&&!softFx){
            int sparks=6;
            for(int k=0;k<sparks;k++){
                float angle=k*6.283185f/sparks+q*2.4f,r=26*fall+2;
                float px=x+r*cosf(angle),py=y+r*sinf(angle);
                paint(FX_glowSpark,px-4,py-6,8,12,angle,c,sinf(q*3.14159f));
            }
        }
        float d=(f->channel?48-27*q:27+36*q);
        paint(FX_combat_orbFlareOuter,x-d/2,y-d/2,d,d,-2*q,c,flash*.68f);
        paint(FX_combat_orbFlareInner,x-d/2,y-d/2,d,d,q,0xfffdea,flash*.66f);
        if(f->channel)continue;
        if(f->kind==O_LIGHTNING){
            for(int a=0;!softFx&&a<3;a++)
                paint(ARC_1+(f->age/3)%5,x-29,y-29,58,58,2.1f*a+q,c,fall);
        }else if(f->kind==O_FROST||f->kind==O_DARK){
            for(int a=0;a<3;a++){
                float r=f->kind==O_DARK?fall*16:5+q*19;
                float dx=x+r*cosf(a*2.1f+q),dy=y+r*sinf(a*2.1f+q);
                paint((f->kind==O_DARK?PART_d1:PART_f1)+a,dx-17,dy-17,34,34,q*2,c,fall);
            }
        }
        if(f->kind==O_FROST||f->kind==O_PLASMA){
            for(int a=0;a<5;a++){
                float u=clamp(1.65f*q-a*.09f,0,1);
                float xx=x+(heroX-x)*u+(a-2)*9*sinf(u*3.14f);
                paint(FX_glowSpark,xx-5,y+(147-y)*u-10,10,20,0,c,sinf(u*3.14f));
            }
            if(f->kind==O_FROST)paint(FX_attack_shield,heroX-18,131-q*22,36,36,0,c,.78f*fall);
        }
        if(!f->targets&&f->value>0)center(x,y-18-17*q,13,c,"+%d",f->value);
        for(int i=0;i<bt.eN;i++)if(f->targets&(1u<<i)){
            float tx=foe_x(i),ty=effect_height(i);
            if(f->kind==O_LIGHTNING){
                float w=f->evoke?59:42;
                paint(FX_combat_lightning,tx-w/2,ty-108,w,131,(j%3-1)*.1f,0xffef84,flash);
                paint(FX_combat_verticalImpact,tx-19,ty-28,38,52,0,0xfff8df,flash);
            }else{
                float u=clamp(q*4,0,1),dx=x+u*(tx-x),dy=y+u*(ty-y);
                paint(PART_darkEvoke2,dx-45,dy-23,90,46,0,0xcf8aff,fall);
                paint(GLOW,tx-40,ty-40,80,80,0,c,flash*.8f);
            }
            for(int a=0;!softFx&&a<7;a++){
                float ang=a*2.4f+j,r=6+31*(1-fall*fall);
                paint(FX_glowSpark,tx-3+cosf(ang)*r,ty-7+sinf(ang)*r,6,14,ang+1.57f,c,fall);
            }
            center(tx+(j%2?8:-8),ty-15-37*q,16+5*fall*fall,c,"%d",f->loss[i]);
        }
    }
}
