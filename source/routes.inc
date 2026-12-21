// Six upward paths on the 7 x 15 grid. Store occupied columns in screen order.
static unsigned char width[17],column[17][7],edges[17][7];
static void build_paths(void){
    static unsigned cached;
    static bool wasSingle;
    bool single=daily_has(&run,MOD_SINGLE_PATH);
    if(width[16]&&cached==run.seed&&single==wasSingle)return;
    wasSingle=single;
    cached=run.seed;
    unsigned char used[17][7]={0},raw[17][7]={0};
    memset(width,0,sizeof width);memset(edges,0,sizeof edges);
    if(single){
        for(int f=1;f<=16;f++){width[f]=1;column[f][0]=3;edges[f][0]=1;}
        return;
    }
    int first=-1;
    for(int path=0;path<6;path++){
        int x=roll_at(0,100+path)%7;
        if(!path)first=x;
        if(path==1&&x==first)x=(x+1+roll_at(0,42)%6)%7;
        used[1][x]=1;
        for(int f=1;f<15;f++){
            int low=x?x-1:0,high=x<6?x+1:6;
            for(int a=0;a<7;a++)for(int j=0;j<7;j++)if(raw[f][a]&(1<<j)){
                if(a<x&&low<j)low=j;
                if(a>x&&high>j)high=j;
            }
            unsigned r=roll_at(f,880+path);
            int y=low+r%(high-low+1);
            // Prefer a branch over immediately merging into the same path again.
            if(high>low&&used[f+1][y]&&!raw[f][x]){
                for(int j=low;j<=high;j++)if(!used[f+1][j]){y=j;break;}
            }
            raw[f][x]|=1<<y;used[f+1][y]=1;x=y;
        }
    }
    for(int f=1;f<=15;f++)for(int x=0;x<7;x++)if(used[f][x])column[f][width[f]++]=x;
    for(int f=1;f<15;f++)for(int a=0;a<width[f];a++)for(int j=0;j<width[f+1];j++)
        if(raw[f][column[f][a]]&(1<<column[f+1][j]))edges[f][a]|=1<<j;
    width[16]=1;
    for(int j=0;j<width[15];j++)edges[15][j]=1;
}
// Unknown rooms share one roll. Deadly Events allocates two consecutive
// elite ranges ahead of the ordinary fight range, starting at global floor 6.
static Node unknown_roll(int x){
    bool deadly=daily_has(&run,MOD_DEADLY);
    int elite=deadly&&floor_number(&run)+1>=6?2*run.unknownElite:0;
    const int step[]={10,3,deadly?4:2};
    int hit=-1;
    x-=elite;
    if(x<0)hit=3;
    else for(int i=0;i<3;i++){
        if(i==1&&run.lastShop)continue;
        x-=run.unknown[i];
        if(x<0){hit=i;break;}
    }
    // Forced treasure is resolved before resetting the accumulated chances.
    if(has_relic(&run,I_TinyChest)&&++run.count[I_TinyChest]>=4){
        run.count[I_TinyChest]=0;hit=2;
    }
    if(deadly)run.unknownElite=hit==3?10:run.unknownElite>=40?50:run.unknownElite+10;
    for(int i=0;i<3;i++){
        int next=hit==i?(i==2?2:step[i]):run.unknown[i]+step[i];
        run.unknown[i]=next>100?100:next;
    }
    if(hit==0&&has_relic(&run,I_JuzuBracelet))return N_EVENT;
    return hit<0?N_EVENT:(Node[]){N_FIGHT,N_SHOP,N_TREASURE,N_ELITE}[hit];
}
static Node resolve_unknown(void){
    return unknown_roll(roll_at(run.floor+1,311)%100);
}
