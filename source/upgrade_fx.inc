// The PCM cue has three transients 0.29 s apart. Speed settings affect
// the lead-in and fade but not the spacing inside that sound.
static void forge_card(int n){
    const int age=upgradeFx.age,first=duration(25);
    float appear=clamp(age/(float)duration(17),0,1);
    float fade=clamp((upgradeFx.len-age)/(float)duration(21),0,1);
    float alpha=appear*fade;
    float kick=0;
    for(int hit=0;hit<3;hit++){
        int dt=age-first-17*hit;
        if(dt>=0&&dt<9)kick=1-dt/9.f;
    }
    float progress=1-(1-appear)*(1-appear)*(1-appear);
    float w=(n==1?74.f:68.f)*(.26f+.74f*progress)*(1-.055f*kick),h=w*1.375f;
    float y=122+38*(1-progress)+16*(1-fade);
    if(shake&&!softFx)y+=2.6f*kick*cosf(age*2.3f);
    box(0,24,400,216,0x060a10,st==ST_CAMP?.50f*(1-appear)+.05f*alpha:.66f*alpha);
    for(int j=0;j<n;j++){
        float x=200+(j-(n-1)*.5f)*(w+12);
        int id=upgraded(upgradeFx.id[j]);
        paint(GLOW,x-w,y-h*.87f,w*2,h*1.74f,0,0xffc875,alpha*(.38f+.16f*kick));
        draw_face(id,card_def(BASE(id))->cost,x-w*.5f,y-h*.5f,w,h,0,alpha);
        if(!softFx)additive_blend(true);
        for(int hit=0;hit<3;hit++){
            int dt=age-first-17*hit;
            if(dt<0||dt>=41)continue;
            float a=alpha*(1-dt/41.f),d=w*(.4f+.12f*expf(-dt*.25f));
            float cx=x+(float[]){-.26f,.29f,.10f}[hit]*w;
            float cy=y+(float[]){0,-.27f,.29f}[hit]*h;
            float angle=(float[]){-.28f,.16f,-.09f}[hit];
            paint(FX_ui_hammerImprint,cx-d/2,cy-d/2,d,d,angle,0xffeeab,(softFx?.62f:.99f)*a*a);
            if(softFx)continue;
            if(dt<11)paint(GLOW,cx-d,cy-d,d*2,d*2,0,0xffcc54,a*(1-dt/11.f));
            for(int k=0;k<(n>1?8:18);k++){
                float r=hit*1.72f+k*2.4f;
                float speed=2.2f+.57f*((k+hit)%6);
                float distance=(dt+1)*speed*(1-.009f*dt);
                float sx=cx+cosf(r)*distance,sy=cy+sinf(r)*distance+.048f*dt*dt-dt;
                if(sy<29||sy>217||sx<0||sx>400)continue;
                float size=6+(k*7+hit)%11;
                float shine=alpha*clamp((40-dt)*.06f,0,1);
                u32 tint=k%3?0xffa222:0xffdf68;
                if(k&1)paint(FX_combat_strikeLine2,sx-size/2,sy-2,size,4,r+.032f*dt,tint,shine);
                else paint(FX_glowSpark2,sx-size,sy-size,2*size,2*size,r,tint,shine);
            }
        }
        if(!softFx)additive_blend(false);
    }
}
// Top screen feedback is nonblocking, including multi-card smithing.
static void draw_upgrade(void){
    if(!upgradeFx.n)return;
    int n=upgradeFx.n<3?upgradeFx.n:3;
    if(!upgradeFx.battle){
        forge_card(n);
        if(upgradeFx.n>3)center(200,190,17,AMBER,"+%d",upgradeFx.n-3);
        return;
    }
    float t=(float)upgradeFx.age/upgradeFx.len;
    float a=fminf(1,fminf(t*6,(1-t)*5)),pulse=fmaxf(0,1-fabsf(t-.43f)*3);
    float w=58*(1+.1f*pulse),h=w*1.35f;
    float y=127+18*(1-a)-8*t;
    for(int j=0;j<n;j++){
        int id=upgradeFx.id[j];if(t>=.4f)id=upgraded(id);
        float x=200+(j-(n-1)*.5f)*(w+8);
        paint(GLOW,x-w,y-h,2*w,2*h,0,0x63ff8c,a*(.4f+pulse*.5f));
        draw_face(id,card_def(BASE(id))->cost,x-w*.5f,y-h*.5f,w,h,0,a);
        if(!softFx){
            paint(GLOW,x-w*.8f,y-h*.8f,w*1.6f,h*1.6f,0,0xfff3a2,pulse*a*.88f);
            for(int i=0;i<8;i++){
                float r=i*2.4f+t*.36f,d=4+9*pulse;
                paint(FX_glowSpark,x+cosf(r)*w*(.38f+.38f*t)-d/2,y+sinf(r)*h*(.38f+.34f*t)-d/2,d,d,r,0xffe483,a);
            }
        }
    }
    if(upgradeFx.n>3)center(200,190,17,AMBER,"+%d",upgradeFx.n-3);
}
