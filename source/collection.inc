// Keep catalogue order separate from the persistent IDs in the run.
static int archiveIndex,archiveGroup;
static bool archivePotions;
static const int tiers[]={R_STARTER,R_COMMON,R_UNCOMMON,R_RARE,R_BOSS,R_SHOP,R_SPECIAL};
static int archive_groups(void){
    if(archivePotions)return 3;
    for(int i=I_DimensionalCoin;i<I_OldLocket;i++)if(discovered(journal.seenRelics,i))return 8;
    return 7;
}
static int archive_tier(void){return archiveGroup==7?R_SPECIAL:tiers[archiveGroup+(archivePotions?1:0)];}
static int archiveIds[I_END],archiveN,archiveCache=-1;
static int archive_count(void){
    int key=archiveGroup+8*archivePotions;
    if(key!=archiveCache){
        archiveCache=key;archiveN=0;
        for(int i=archivePotions?1:0;i<(archivePotions?P_END:I_END);i++){
            if(archivePotions&&i>=P_Tonic&&!slot5_present())continue;
            if(!archivePotions&&i>=I_OldLocket){if(slot5_present()&&RELICS[i].rarity==archive_tier()&&archiveGroup!=7)archiveIds[archiveN++]=i;continue;}
            int tier=archivePotions?POTIONS[i].rarity:RELICS[i].rarity;
            if(!archivePotions&&((i>=I_DimensionalCoin)!=(archiveGroup==7)||
                (i>=I_DimensionalCoin&&!discovered(journal.seenRelics,i))))continue;
            if(tier==archive_tier())archiveIds[archiveN++]=i;
        }
    }
    return archiveN;
}
static int archive_art(int id){return archivePotions?bottle_art(id):relic_art(id);}
static int archive_state(int id){
    if(archivePotions&&id>=P_Tonic)return discovered(hermit.potions,id-P_Tonic);
    if(!archivePotions&&id>=I_OldLocket){
        if(track_rank(hermit.points)<hermit_tier(id,true))return -1;
        return discovered(hermit.items,id-I_OldLocket);
    }
    if(id>=I_DimensionalCoin)return discovered(journal.seenRelics,id);
    if(archivePotions)return discovered(journal.seenPotions,id);
    Run profile={0};progress_snapshot(&profile);
    if(!pool_relic(&profile,id))return -1;
    return discovered(journal.seenRelics,id);
}
static void archive_icon(int id,int x,int y,int d){
    int state=archive_state(id);
    // Keep the actual alpha contour in both the grid and enlarged view.
    paint(archive_art(id),x,y,d,d,0,state>0?0xffffff:0x000000,1);
}
static int archive_cols(int n){return n>35?8:7;}
static void archive_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    if(k&(KEY_START|KEY_B)||(tap&&in(p,3,200,92,40))){change_menu(NO_MENU);return;}
    if((k&KEY_X)||(tap&&in(p,0,0,320,35))){
        archivePotions=tap?p.px>=160:!archivePotions;
        archiveGroup=archiveIndex=0;sound(S_CLICK);return;
    }
    bool prev=(k&KEY_L)||(tap&&in(p,96,200,44,40));
    bool next=(k&KEY_R)||(tap&&in(p,273,200,47,40));
    if(prev||next){
        int groups=archive_groups();
        archiveGroup=(archiveGroup+groups+(prev?-1:1))%groups;
        archiveIndex=0;sound(S_HOVER);return;
    }
    int n=archive_count(),i=archiveIndex;
    if(!n)return;
    if(k&KEY_DLEFT)i=(i+n-1)%n;
    if(k&KEY_DRIGHT)i=(i+1)%n;
    int cols=archive_cols(n),stride=cols==8?37:42;
    if(k&KEY_DUP)i=i<cols?i:i-cols;
    if(k&KEY_DDOWN)i=i+cols<n?i+cols:n-1;
    int rows=(n+cols-1)/cols,y0=37+(5-rows)*16,x0=160-stride*(n<cols?n:cols)/2;
    if(tap&&in(p,x0,y0,(n<cols?n:cols)*stride,rows*32)){
        int j=(p.py-y0)/32*cols+(p.px-x0)/stride;
        if(j<n)i=j;
    }
    if(i!=archiveIndex){archiveIndex=i;sound(S_HOVER);}
}
static void archive_draw(bool top){
    int n=archive_count(),i=archiveIndex;
    if(i>=n||!n)return;
    int id=archiveIds[i],tier=archive_tier();
    if(top){
        title_reveal();box(0,0,400,240,0x06101b,.76f);
        tooltip(12,35,376,184);
        center(200,9,16,tier_color(tier),"%s",archiveGroup==7?"Иное измерение":tier_name(tier));
        paint(GLOW,18,69,107,107,0,0xebb245,.41f);
        int frameArt=UI_FRAME_Common+(tier==R_BOSS?3:tier==R_RARE?2:tier==R_UNCOMMON?1:0);
        art(frameArt,30,79,83,81);archive_icon(id,41,89,60);
        if(archive_state(id)<=0){
            center(238,91,19,AMBER,"???");
            center(238,126,14,ICE,archive_state(id)<0?"Заблокировано":"Ещё не получено");
            center(70,171,13,ICE,"%d / %d",i+1,n);return;
        }
        fit_text(archivePotions?hm_potion_name(id):relic_name(id),NULL,0,125,54,(tl_box){240,44,12,20,2,2,TL_LEFT},AMBER,true);
        if(archivePotions)fit_text(hm_potion_desc(id),NULL,0,125,104,(tl_box){241,98,11,15,2,7,TL_LEFT},WHITE,true);
        else relic_info(id,125,98,(tl_box){241,111,10,15,1,7,TL_LEFT});
        center(70,171,13,ICE,"%d / %d",i+1,n);
        return;
    }
    art(SLATE,0,0,320,240);
    button(3,0,156,35,"Реликвии",!archivePotions);button(161,0,156,35,"Зелья",archivePotions);
    int cols=archive_cols(n),stride=cols==8?37:42;
    int rows=(n+cols-1)/cols,y0=37+(5-rows)*16,x0=160-stride*(n<cols?n:cols)/2;
    for(int j=0;j<n;j++){
        int x=x0+stride/2+j%cols*stride,y=y0+16+j/cols*32;
        if(archive_state(archiveIds[j])<=0)paint(GLOW,x-21,y-21,42,42,0,0x719cb9,.47f);
        if(j==i){paint(GLOW,x-22,y-22,44,44,0,0xffc551,.94f);reticle(x,y,22,20,AMBER);}
        int d=j==i?31:26;archive_icon(archiveIds[j],x-d/2,y-d/2,d);
    }
    button(3,200,92,38,"B  Назад",false);
    button(96,200,44,38,"L",false);button(273,200,44,38,"R",false);
    fit_text(archiveGroup==7?"Иное измерение":tier_name(tier),NULL,0,141,210,(tl_box){131,19,10,15,1,1,TL_CENTER},tier_color(tier),true);
}
