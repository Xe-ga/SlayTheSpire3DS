// World-space strokes follow both screens and never affect room selection.
enum { INK_CAP=512 };
static struct InkPoint {short x,y;bool start;} ink[INK_CAP];
static int inkN;
static bool drawing,penDown;
static void ink_reset(void){inkN=0;drawing=penDown=false;}
static bool ink_input(u32 k,touchPosition p){
    bool tap=k&KEY_TOUCH;
    if(!drawing){
        if(!(k&KEY_SELECT))return false;
        drawing=true;penDown=false;goalY=scrollY;speed=0;return true;
    }
    if(k&(KEY_SELECT|KEY_B)||(tap&&p.py>=205&&p.px>=212)){drawing=penDown=false;return true;}
    if(k&KEY_L||(tap&&p.py>=205&&p.px<106)){
        while(inkN&&!ink[--inkN].start){}
        penDown=false;return true;
    }
    if(k&KEY_R||(tap&&p.py>=205)){inkN=0;penDown=false;return true;}
    if(!((hidKeysHeld()|k)&KEY_TOUCH)||p.py>=205){
        penDown=false;
        if(hidKeysHeld()&(KEY_DUP|KEY_DDOWN))
            scrollY=goalY=clamp(scrollY+((hidKeysHeld()&KEY_DUP)?4:-4),-run.floor*STEP_Y,crest_scroll());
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
