// Modular enemies with separate artwork, no Spine files. Joint offsets are
// local to the parent. The fire tips remain upright as their pivots rotate.
typedef struct {float x,y,angle;} Joint2D;
static Joint2D child_joint(Joint2D p,float x,float y,float a){
    float c=cosf(p.angle),s=sinf(p.angle);
    return (Joint2D){p.x+c*x-s*y,p.y+s*x+c*y,p.angle+a};
}
static void joint_art(Joint2D p,int id,float w,float h,u32 color,float opacity){
    paint(id,p.x-w*.5f,p.y-h*.5f,w,h,p.angle,color,opacity);
}
static void orbit_draw(int kind,int x,int y,int w,int h,int index,float phase){
    float t=tick*.017f+index;
    float pulse=phase>=0?sinf(3.141593f*phase):0;
    if(kind==BRONZE_ORB){
        float d=h;
        Joint2D core={x-d*.12f*pulse,y-h*.5f+d*.05f*sinf(3*t),.08f*sinf(2*t)-.25f*pulse};
        joint_art(core,GLOW,d*1.6f,d*1.6f,0xffb852,.25f+.48f*pulse);
        joint_art(core,BRONZE_ART,w,h,0xffffff,1);
        Joint2D ring=child_joint(core,0,0,1.25f*t+pulse);
        for(int i=0;i<3;i++){
            Joint2D hub=child_joint(ring,0,0,i*2.094395f);
            Joint2D spark=child_joint(hub,d*(.31f+.1f*pulse),0,0);
            joint_art(spark,GLOW,d*.20f,d*.20f,0xffc372,.86f);
        }
        return;
    }
    // Hexaghost uses a fixed hexagon. Only the three plasma layers rotate.
    float k=fminf(h/500.f,w/470.f);
    Joint2D core={x-8*k*pulse,y-(250+7*sinf(t*2))*k,0};
    sprite(GHOST_shadow,x,y+2*k,319*k,67*k);
    const float widths[]={250,348,348},heights[]={245,297,336};
    for(int j=2;j>=0;j--){
        Joint2D plasma=child_joint(core,0,0,t*((float[]){.21f,-.105f,.065f})[j]+pulse*.22f);
        joint_art(plasma,GHOST_plasma1+j,widths[j]*k,heights[j]*k,0xffffff,.96f);
    }
    joint_art(core,GHOST_core,127*k,132*k,0xffffff,1);
    int move=st==ST_BATTLE&&index>0&&index<=bt.eN?bt.e[index-1].move:1;
    int lit=move==1?6:move>1?move-2:0;
    if(st==ST_BATTLE&&index==enemyIndex+1&&enemyPhase==REPEAT_HIT)
        lit=6-hitIndex;
    for(int j=0;j<6;j++){
        Joint2D tip=child_joint(core,((int[]){-90,90,160,90,-90,-160})[j]*k,
                               ((int[]){-130,-130,0,130,130,0})[j]*k+4*k*sinf(t*3+j),0);
        if(j>=lit){
            joint_art(tip,GLOW,80*k,80*k,0x10212a,.89f);
            joint_art(tip,FX_combat_orbFlareInner,39*k,39*k,0x69b09c,.6f);
        }else{
            joint_art(tip,GLOW,133*k,133*k,0x4bff9f,.78f);
            tip.y-=19*k;
            joint_art(tip,FX_combat_flame4+((tick/5+j)%3),88*k,136*k,0x42ff98,.96f);
            tip.y+=10*k;
            joint_art(tip,GLOW,48*k,82*k,0xe0ffab,.97f);
            if(!softFx){
                float r=((tick+j*11)%38)/38.f;
                tip.y-=r*103*k;
                tip.x+=sinf(t*3+j)*20*k;
                joint_art(tip,FX_glowSpark,21*k,39*k,0x84ffbc,1-r);
            }
        }
    }
}
