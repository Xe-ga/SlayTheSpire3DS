// World-space strokes follow both screens and never affect room selection.
enum { INK_CAP=512 };
static struct InkPoint {short x,y;bool start;} ink[INK_CAP];
static int inkN;
static bool drawing,penDown,inkButtonHeld;
static void ink_reset(void){inkN=0;drawing=penDown=inkButtonHeld=false;}
enum { PEN_X=4, PEN_Y=5, PEN_SIZE=38 };
enum { INK_WIDTH=100, INK_LEFT=(320-INK_WIDTH)/2, INK_TOP=1, INK_HEIGHT=8 };
static int ink_width(void){
    // Keep a sliver until the final point, then show the empty track.
    return ((INK_CAP-inkN)*INK_WIDTH+INK_CAP-1)/INK_CAP;
}
static void ink_toolbar(void){
    int x=PEN_X+PEN_SIZE/2,y=PEN_Y+PEN_SIZE/2;
    int feather=relic_art(I_EternalFeather);
    if(drawing)paint(GLOW,x-22,y-22,44,44,0,0x6eebff,.85f);
    // Trace the alpha silhouette without changing the stylus target.
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
        if(i||j)paint(feather,x-13+i,y-13+j,26,26,0,0x121622,1);
    art(feather,x-13,y-13,26,26);
    if(!drawing)return;

    int fill=ink_width();
    paint(BAR,INK_LEFT-2,INK_TOP,INK_WIDTH+4,INK_HEIGHT,0,0x394b62,1);
    if(fill)paint(LIFE,INK_LEFT,INK_TOP+2,fill,INK_HEIGHT-4,0,0xd48a77,1);
}
static bool ink_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    u32 held=held_directions()|k;
    if(tap||!(held&KEY_TOUCH))inkButtonHeld=false;
    if((k&KEY_SELECT)||(tap&&in(p,PEN_X,PEN_Y,PEN_SIZE,PEN_SIZE))){
        drawing=!drawing;penDown=false;inkButtonHeld=(held&KEY_TOUCH)!=0;
        goalY=scrollY;speed=0;pressNode=-1;sound(S_CLICK);return true;
    }
    if(!drawing)return false;
    if((k&KEY_B)||(tap&&p.py>=205&&p.px>=212)){drawing=penDown=false;return true;}
    if(tap&&p.py>=205)inkButtonHeld=true;
    if(k&KEY_L||(tap&&p.py>=205&&p.px<106)){
        while(inkN&&!ink[--inkN].start){}
        penDown=false;return true;
    }
    if(k&KEY_R||(tap&&p.py>=205)){inkN=0;penDown=false;return true;}
    if(inkButtonHeld||!(held&KEY_TOUCH)||p.py>=205||in(p,PEN_X,PEN_Y,PEN_SIZE,PEN_SIZE)||
       in(p,INK_LEFT-2,INK_TOP,INK_WIDTH+4,INK_HEIGHT)){
        penDown=false;
        if(held&(KEY_DUP|KEY_DDOWN))
            scrollY=goalY=map_limit(scrollY+((held&KEY_DUP)?4:-4));
        return true;
    }
    int x=p.px,y=p.py+240-ny(1);
    if(inkN<INK_CAP&&(!penDown||abs(x-ink[inkN-1].x)+abs(y-ink[inkN-1].y)>=3)){
        ink[inkN++]=(struct InkPoint){x,y,!penDown};penDown=true;
    }
    return true;
}
static void ink_draw(int dx,int dy){
    for(int i=0;i<inkN;i++){
        struct InkPoint p=ink[i],q=ink[p.start?i:i-1];
        float x=(p.x+q.x)*.5f+dx,y=(p.y+q.y)*.5f+ny(1)-dy;
        float width=hypotf(p.x-q.x,p.y-q.y)+3;
        if(y+width*.5f<0||y-width*.5f>240)continue;
        paint(INK_STROKE,x-width*.5f,y-1.5f,width,3,p.start?0:atan2f(p.y-q.y,p.x-q.x),0xab2519,.96f);
    }
}
