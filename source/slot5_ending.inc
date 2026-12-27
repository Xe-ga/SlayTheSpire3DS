// Downfall's three transparent panels already have a common origin.
// Draw the scene once per victory over the Heart. A normal Act III ending
// still uses the shared "Victory?" sequence.
static void hermit_victory(bool top){
    if(!top){
        art(HM_BADGE,144,32,32,32);
        center(160,75,20,AMBER,"%s",slot5_name());
        center(160,106,16,WHITE,"%s",tr("Сердце побеждено"));
        keyed_button(61,175,198,43,'A',"Дальше",true);
        return;
    }
    float age=tick-defeatTick;
    box(0,0,400,240,0x100b16,1);
    scene_depth(1.7f);
    float moon=clamp((age-28)/87.f,0,1);
    paint(HM_MOON_GLOW,35,-64,330,330,0,WHITE,.45f+.45f*moon);
    paint(HM_MOON,110,8,180,180,0,WHITE,.64f+.36f*moon);
    for(int j=0;j<3;j++){
        float q=clamp((age-j*42)/18.f,0,1);
        if(!q)continue;
        scene_depth(.8f-j*.28f);
        paint(HM_END1+j,8,10*(1-q),384,240,0,WHITE,q);
    }
    scene_depth(0);
    for(int j=0;j<(softFx?4:13);j++){
        float u=((tick+j*29)%156)/156.f,alpha=sinf(u*3.14159f)*.75f;
        float x=(j*127+13)%400+18*sinf(u*5+j),y=245-250*u;
        bool streak=j%3==0;
        float d=7+j%5,w=streak?d*3:d;
        paint(streak?HM_STREAK_GLOW:HM_EMBER_GLOW,x-w,y-d,w*2,d*2,streak?-1.18f:0,WHITE,alpha*.45f);
        paint(streak?HM_STREAK:HM_EMBER,x-w*.5f,y-d*.5f,w,d,streak?-1.18f:0,WHITE,alpha);
    }
}
