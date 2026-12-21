// Hits generated in one draw step share a single readable number per target.
typedef struct {int age,source,count,loss;} FireBurst;
static FireBurst fires[MAX_ENEMIES];
static void record_fire_hit(int source,int target,int loss){
    if((unsigned)target>=MAX_ENEMIES)return;
    FireBurst *f=fires+target;
    if(f->age||!f->count)*f=(FireBurst){.source=source};
    f->count++;
    if(loss>0)f->loss+=loss;
}
static void draw_flames(float x,float y,float t,float scale){
    float a=clamp((1-t)*1.65f,0,1),size=scale*(49+18*sinf(3.14f*t));
    paint(FX_attack_fire,x-size*.5f,y-size*.53f-15*t,size,size,0,0xffdb91,a*(softFx?.42f:.66f));
    if(softFx)return;
    for(int j=0;j<5;j++){
        float side=j-2,dx=side*(10+4*t)*scale;
        float h=scale*(24+13*(j%2)+8*sinf(3.14f*t+j));
        float rise=t*(25+9*(j%3));
        paint(FX_combat_flame4+(j+(int)(t*9))%3,x+dx-8*scale,y+20*scale-rise-h,
              16*scale,h,.13f*side,0xffad56,a*.85f);
        paint(FX_glowSpark,x+dx*1.37f-2,y+7-rise*1.9f,5,10,.21f*side,0xffde78,a);
    }
}
static void draw_fire_hits(void){
    for(int i=0;i<bt.eN;i++){
        const FireBurst *f=fires+i;
        if(!f->count)continue;
        float t=clamp(f->age/(float)duration(31),0,1),x=foe_x(i),y=effect_height(i);
        draw_flames(x,y+9,t,bt.eN>2?.8f:1);
        if(f->loss)center(x,fmaxf(38,y-25)-19*sinf(3.14f*t),17+11*(1-t)*(1-t),0xffc757,"-%d",f->loss);
    }
}
// A net HP delta cannot distinguish a blocked Burn from a missed trigger,
// or separate two cards and a heal resolved on the same combat step.
typedef struct {int id,copies,lost,blocked;} HurtSource;
static struct {
    int age,n,lost,blocked;
    bool end,fire;
    HurtSource source[MAX_HAND+2];
} harm;

static void record_card_hurt(int id,int lost,int absorbed){
    if(!harm.n||harm.age)memset(&harm,0,sizeof harm);
    id=BASE(id)+LEVEL(id)*UPGRADE;
    harm.lost+=lost;harm.blocked+=absorbed;
    harm.fire|=BASE(id)==C_BURN||BASE(id)==C_COMBUST||BASE(id)==K_DECAY||BASE(id)==K_REGRET;
    int i=0;
    while(i<harm.n&&harm.source[i].id!=id)i++;
    if(i==MAX_HAND+2)return;
    if(i==harm.n)harm.n++;
    HurtSource *r=harm.source+i;
    r->id=id;r->copies++;r->lost+=lost;r->blocked+=absorbed;
}
static void hurt_name(const HurtSource *r,char *name,int cap){
    char title[96];
    card_title(r->id,title,sizeof title);
    int n=snprintf(name,cap,"%s",title);
    if(r->copies>1&&n>0&&n<cap)snprintf(name+n,cap-n," x%d",r->copies);
}
// Red heart = actual HP spent. Blue shield = points absorbed by Block.
static void hurt_amount(float x,float y,int lost,int absorbed,int size){
    int both=lost&&absorbed;
    float offset=both?size*1.26f:0;
    if(lost||!absorbed){
        art(HEART,x-offset-size,y+1,size,size);
        if(lost)center(x-offset+.65f*size,y-1,size,0xff7671,"-%d",lost);
        else center(x-offset+.65f*size,y-1,size,ICE,"0");
    }
    if(absorbed){
        art(SHIELD,x+offset-size,y,size,size);
        center(x+offset+.65f*size,y-1,size,ICE,"%d",absorbed);
    }
}
static void show_card_hurt(int heroX){
    if(!harm.n)return;
    float t=clamp(harm.age/(float)duration(54),0,1);
    float flare=1-clamp(t*2,0,1);
    if(flare>0){
        paint(GLOW,heroX-50,90,100,100,0,harm.lost?0xff3721:0x5ddfff,flare*(softFx?.25f:.66f));
        if(harm.fire&&harm.lost)draw_flames(heroX,153,1-flare,1);
    }
    int lines=harm.end&&harm.n>1?0:harm.n>2?2:harm.n;
    float x=clamp(heroX,71,329),y=49+5*(1-t);
    for(int i=0;i<lines;i++){
        char name[112];hurt_name(harm.source+i,name,sizeof name);
        fit_text(name,NULL,0,x-69,y,(tl_box){138,16,9,14,1,1,TL_CENTER},harm.fire?AMBER:WHITE,true);
        y+=15;
    }
    hurt_amount(x,y,harm.lost,harm.blocked,17+6*flare*flare);
}
static bool show_end_harm(void){
    return harm.n&&harm.end&&enemyPhase==ROUND_END&&!orb_busy()&&!outro;
}
static void end_harm_list(void){
    // End of hand has at most Combust, Burn, Burn+, Decay and Regret.
    int rows=harm.n>5?5:harm.n;
    int step=rows<=2?62:rows==3?46:rows==4?36:29;
    int first=109-rows*step/2;
    panel(13,first-6,294,rows*step+12);
    for(int j=0;j<rows;j++){
        HurtSource *r=harm.source+j;
        int y=first+j*step,h=step-4,w=h*5/7;
        draw_face(r->id,card_def(r->id)->cost,44-w/2,y+2,w,h,0,1);
        char name[112];hurt_name(r,name,sizeof name);
        fit_text(name,NULL,0,72,y+step/2-9,(tl_box){136,19,10,16,1,1,TL_LEFT},WHITE,true);
        hurt_amount(254,y+step/2-8,r->lost,r->blocked,16);
    }
}
