#ifndef UI_TEST
// A new quill every 100 ms. Derive every property from the birth index so
// the two screens, the two passes and the combat RNG stay independent.
static void wing_particles(bool behind,float width,float alpha){
    float x,y;
    if(!rig_socket(AWAKENED-1,1,&x,&y)||alpha<=0)return;
    float units=width/523.f;
    for(int i=19;i>=0;i--){
        unsigned age=wingAge%6+6*i;
        if(age>=wingAge)continue;
        unsigned id=wingAge/6-i;
        unsigned r=mix(id+0x78b91u);
        if(((r%5)==0)!=behind)continue;
        float u=((r>>4)&255)/255.f,v=((r>>12)&255)/255.f;
        float dx,dy;
        switch(id%3){
        case 0:dx=-237+170*u;dy=10+40*v;break;
        case 1:dx=-117+200*u;dy=-10+30*v;break;
        default:dx=-167+210*u;dy=30*v;break;
        }
        float q=age>=60?1:age/60.f;
        float grow=1-(1-q)*(1-q);
        if(!softFx)grow+=.14f*sinf(10*q)*sinf(3.14159f*q);
        float length=124*(.4f+(id%3==2?.3f:.1f)*((r>>20)&63)/63.f)*units*grow;
        if(length<1.5f)continue;
        float angle=-(29+60*(r>>26)/63.f)*.017453293f;
        float dxUnit=cosf(angle),dyUnit=sinf(angle);
        float px=x+dx*units,py=y-dy*units;
        float opacity=(.5f+.4f*v)*alpha*(age>108?(120-age)/12.f:1);
        float w=length*1.18f,h=length*.24f;
        // The root of the spike is 8% from its left edge, not at its centre.
        paint(FX_combat_spike2,px+w*(.42f*dxUnit-.5f),py+.42f*w*dyUnit-h*.5f,
              w,h,angle,0x92ffff,opacity*.70f);
        w=length;
        paint(FX_combat_spike2,px+w*(.42f*dxUnit-.5f),py+.42f*w*dyUnit-h*.5f,
              w,h,angle,0x37334e,opacity);
        if(width>140&&!softFx){
            w*=.70f;h*=.70f;
            paint(FX_combat_spike2,px+w*(.42f*cosf(angle+.698f)-.5f),
                  py+.42f*w*sinf(angle+.698f)-h*.5f,w,h,angle+.698f,0x030315,opacity*.23f);
        }
    }
}
#endif
