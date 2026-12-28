static void reticle(int,int,int,int,unsigned);
// Slots retain their storage indices. Vertical navigation remembers both cursors.
static int bottleCursor,relicCursor;
enum { RELIC_COLS=9 };
static bool target_potion(void){
    if(item<run.relicN||item>=run.relicN+slots(&run))return false;
    int p=*potion_slot(item-run.relicN);
    return p==P_BlackBile||p==P_FirePotion||p==P_PoisonPotion||p==P_WeakenPotion||p==P_FearPotion;
}
static void open_items(void){
    mode=2;aiming=false;relicCursor=bottleCursor=0;
    int first=-1;
    for(int i=0;i<slots(&run);i++){
        item=run.relicN+i;
        if(*potion_slot(i)&&first<0)first=i;
        if(can_use()){bottleCursor=i;return;}
    }
    bottleCursor=first>=0?first:0;
    item=run.relicN+bottleCursor;
}
static int relic_start(void){return (item<run.relicN?item:relicCursor)/RELIC_COLS*RELIC_COLS;}
static int relic_visible(int start){
    return run.relicN-start<RELIC_COLS?run.relicN-start:RELIC_COLS;
}
static bool move_item(u32 k,touchPosition p){
    int n=slots(&run),nr=run.relicN;
    bool potion=item>=nr;
    int dir=(k&KEY_DLEFT)?-1:(k&KEY_DRIGHT)?1:0;
    if(!target_potion()||st!=ST_BATTLE){
        if(k&KEY_L)dir=-1;
        if(k&KEY_R)dir=1;
    }
    if(k&KEY_TOUCH){
        if(p.py>=82)return false;
        if(p.py<42){
            int left=160-20*n;
            if(p.px>=left&&p.px<left+40*n)item=nr+(p.px-left)/40;
        }else if(nr){
            int start=relic_start(),shown=relic_visible(start),left=160-16*shown;
            if(p.px>=left&&p.px<left+shown*32)item=start+(p.px-left)/32;
            else if(nr>RELIC_COLS)item=p.px<left?(start?start-1:nr-1):(start+shown)%nr;
        }
    }else if(k&KEY_DUP)item=nr+bottleCursor;
    else if(k&KEY_DDOWN){if(nr)item=relicCursor;}
    else if(dir)item=potion?nr+(item-nr+dir+n)%n:(item+dir+nr)%nr;
    else return false;
    if(item>=nr)bottleCursor=item-nr;else relicCursor=item;
    return true;
}
static void inventory_rows(void){
    int n=slots(&run);
    for(int i=0;i<n;i++){
        int x=160+(2*i+1-n)*20,p=*potion_slot(i);
        if(item==run.relicN+i){
            paint(GLOW,x-24,-3,48,48,0,0xffcc54,.47f);
            reticle(x,21,19,18,AMBER);
        }
        if(p)art(bottle_art(p),x-15,6,30,30);
        else art(EMPTY_SLOT,x-12,9,24,24);
    }
    box(19,41,282,1,0xb0defa,.27f);
    int start=relic_start(),shown=relic_visible(start);
    for(int j=0;j<shown;j++){
        int i=start+j,id=run.relics[i],x=160+(2*j+1-shown)*16;
        if(item==i)reticle(x,62,17,16,AMBER);
        art(relic_art(id),x-13,49,26,26);relic_badge(id,x+14,68,12);
    }
    if(run.relicN>RELIC_COLS){
        center(8,54,16,AMBER,"<");center(312,54,16,AMBER,">");
        center(278,14,13,ICE,"%d / %d",1+start/RELIC_COLS,(run.relicN+RELIC_COLS-1)/RELIC_COLS);
    }
}
