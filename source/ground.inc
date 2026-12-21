// Footprints sampled from the opaque part of the idle poses, ignoring
// weapons, horns and effects. Values are percentages of fitted size.
// Landing offset applies only to rigs. The fallback atlas has per-frame soles.
typedef struct {signed char center;unsigned char span,landing,stance;} GroundContact;
static const GroundContact contacts[MONSTER_COUNT]={
    [0]={-3,90,2},[1]={2,92,4},[2]={-7,54,1,11},[3]={-15,80,3,23},
    [4]={0,80,0,23},[5]={-5,78,1},[6]={23,42,0,6},[7]={6,28,0,4},
    [8]={0,85},[9]={0,100,2},[10]={-5,90,2},[11]={22,64,2,19},
    [12]={-2,92,2},[13]={-4,89,6},[14]={3,73,2},[15]={4,70,1},
    [16]={0,62,1,13},[17]={23,53,8,10},[18]={0,89,1},[19]={-2,91,6},
    [GREEN_LOUSE]={2,92,5},[SPIKE_L]={3,94,5},[WIZARD]={21,44,1,8},
    [SLIME_BOSS]={0,96,1},[BYRD]={0,77},[CHOSEN]={-5,96},[SPHERE]={0,72},
    [MUGGER]={22,64,2,19},[PARASITE]={1,104,1,43},[CENTURION]={10,71,1,15},
    [MYSTIC]={6,68,1,17},[SNAKE_PLANT]={-5,79,2},[SNECKO]={13,85,1,27},
    [STAB_BOOK]={-4,80},[GREMLIN_LEADER]={10,64,0,14},[TASKMASTER]={6,81,1,16},
    [CHAMP]={-6,87,1,15},[AUTOMATON]={4,65,0,14},[TORCH]={10,79,1,17},
    [BYRD_DOWN]={6,93,1},[BEAR]={1,74,1,21},[POINTY]={14,78,2,26},[ROMEO]={11,73,1,21},
    [WALKER]={-4,83},[SPIKER]={4,73},[EXPLODER]={0,74},[REPULSOR]={0,74},
    [DARKLING]={8,87,1},[GROWTH]={6,94,1},[TRANSIENT]={0,103,1,38},
    [MAW]={-8,49,1,9},[MASS]={0,105,1},[GIANT]={6,92},[NEMESIS]={6,65},
    [REPTOMANCER]={-15,49,1},[TIME_EATER]={12,78,1},[AWAKENED]={-12,63,2,13},
    [DONU]={2,87,2,27},[DECA]={1,66,1,16},[SPIRE_SHIELD]={-15,81,2},
    [SPIRE_SPEAR]={9,55,1},[HEART_BOSS]={0,87},
};
static GroundContact foe_contact(int k,int form){
    if(form==3){
        if(k==4)return (GroundContact){3,58,4};
        if(k==9)return (GroundContact){-3,81,2};
        if(k==1||k==GREEN_LOUSE)return (GroundContact){3,68,4};
        if(k==AWAKENED)return (GroundContact){10,89,2};
    }
    return contacts[k];
}
static float fitted_width(int k,int w,int h){
    int id=k>=WALKER?k-1:k;
    return fminf(w,h*(float)naturalSize[id][0]/naturalSize[id][1]);
}
#ifndef UI_TEST
static float rig_landing(int k,int form,int w,int h){
    int id=k>=WALKER?k-1:k;
    float height=fminf(h,w*(float)naturalSize[id][1]/naturalSize[id][0]);
    return height*.01f*foe_contact(k,form).landing;
}
#endif
static void foe_shadow(int k,int i,float x,float y,int w,int h,float opacity,bool flying){
    // The throne and the Hexaghost include a shadow. Summoned blades
    // and bronze orbs hang at several depths, far from the visible floor.
    if(k==COLLECTOR||k==HEXA||k==DAGGER||k==BRONZE_ORB)return;
    int form=st==ST_BATTLE?form_key(bt.e+i):0;
    GroundContact c=foe_contact(k,form);
    float width=fitted_width(k,w,h);
    float cx=x+width*c.center*.01f;
    float span=fmaxf(14,width*c.span*.01f);
    float depth=clamp(span*.22f,11,23);
    if(k==HEART_BOSS&&y>140)y=187;
    if(flying||k==EXPLODER||k==SPIKER||k==REPULSOR||k==NEMESIS||k==STAB_BOOK){
        paint(GLOW,cx-span*.85f,y-depth*.45f,span*1.7f,depth,0,0x060309,opacity*.56f);
        return;
    }
    // Soft penumbra and a denser core under each supporting foot.
    paint(GLOW,cx-span*.9f,y-depth*.48f,span*1.8f,depth,0,0x060309,.91f*opacity);
    if(c.stance){
        float d=width*c.stance*.01f,r=clamp(width*.21f,7,23);
        for(int side=-1;side<=1;side+=2)
            paint(GLOW,cx+side*d-r,y-4.5f,2*r,9,0,0x060404,.97f*opacity);
    }else paint(GLOW,cx-span*.65f,y-4.5f,span*1.3f,9,0,0x060404,.94f*opacity);
}
