// Only encounters with actors use the room view. Never seed a battle for a preview.
static bool room_dialog(void){return eventId==BANDITS||eventId==SPHERE_EVENT;}
static void draw_room_dialog(bool top){
    bool band=eventId==BANDITS;
    int field=band?(roomStep?roomStep-1:4):roomStep;
    if(top){
        room_rear(false);
        actor(6,(run.silent||slot5_run(&run))?90:66,186,run.silent?75:96,run.silent?72:73,0);
        if(band){
            actor(POINTY,168,186,73,78,1);
            actor(ROMEO,251,186,86,92,2);
            actor(BEAR,341,186,108,118,3);
        }else{
            float q=roomStep==1?clamp((tick-roomTick)/24.f,0,1):0;
            actor(WALKER,246,179,82,82+17*q,1);
            actor(WALKER,343,179,82,82+17*q,2);
            paint(GLOW,119,112,93,89,0,0xfcd87d,.43f+.1f*sinf(tick*.08f));
            art(roomStep==1?ROOM_ORB_OPEN:ROOM_ORB_CLOSED,140,115,51,76);
            if(q>0&&q<1)paint(GLOW,97,87,138,136,0,0xffedac,sinf(q*3.14159f));
        }
        room_front();header();
        const struct StoryPage *title=art_page(-1);
        if(title)art(title->first,24,201,352,26);
        else center(200,203,17,AMBER,"%s",event_line(-1));
        return;
    }
    box(0,0,320,146,0x02070c,.78f);
    const struct StoryPage *page=art_page(field);
    if(page){
        storyPages=page->count;
        if(storyPage>=storyPages)storyPage=0;
        art(page->first+storyPage,46,9,228,128);
    }else draw_story(event_line(field),46,9);
    if(storyPages>1){
        button(3,50,38,37,"L  <",false);button(279,50,38,37,"R  >",false);
        center(298,93,12,ICE,"%d/%d",storyPage+1,storyPages);
    }
    int count=roomStep?1:2;
    for(int i=0;i<count;i++){
        const char *label=options[i];
        if(roomStep)label=part(band?(roomStep==4?3:2):(roomStep==1?2:1));
        int y=roomStep?172:150+44*i;
        button(6,y,308,42,"",i==eventSel);
        if(i==eventSel)art(PAD_A,18,y+13,15,15);
        tl_box area={246,26,10,15,1,2,TL_CENTER};
        tl_result r=fit_text(label,NULL,0,0,0,area,WHITE,false);
        fit_text(label,NULL,0,37,y+21-r.height/2,area,
                 band&&!roomStep&&!i?0xffad90:WHITE,true);
    }
}
static void room_input(u32 k,touchPosition p){
    if(!roomStep&&(k&(KEY_DUP|KEY_DDOWN))){eventSel^=1;sound(S_HOVER);return;}
    if(k&KEY_TOUCH){
        int d=p.py-(roomStep?172:150);
        if(p.px<6||p.px>=314||d<0||d>=(roomStep?42:86)||d%44>=42)return;
        if(eventSel!=d/44){eventSel=d/44;sound(S_HOVER);return;}
    }else if(!(k&KEY_A))return;
    if(eventId==BANDITS){
        if(!roomStep&&eventSel){start_battle(ROOM_BANDITS);return;}
        if(roomStep==4){enter_map();return;}
        if(!roomStep)run.gold=0;
        roomStep++;
    }else{
        if(roomStep==1){start_battle(ROOM_SPHERE);return;}
        if(roomStep==2){enter_map();return;}
        roomStep=eventSel?2:1;
    }
    roomTick=tick;eventSel=storyPage=0;storyPages=1;sound(S_CLICK);
}
