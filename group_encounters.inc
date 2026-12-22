// A representative roll of every multi-enemy room, including event rooms,
// summoned allies and the largest formations after splitting.
static const struct {int act,room,group;} groups[]={
    {1,ROOM_NORMAL,3},{1,ROOM_NORMAL,4},{1,ROOM_NORMAL,6},{1,ROOM_NORMAL,9},
    {1,ROOM_NORMAL,10},{1,ROOM_NORMAL,11},{1,ROOM_NORMAL,13},{1,ROOM_NORMAL,14},
    {2,ROOM_NORMAL,4},{2,ROOM_NORMAL,5},{2,ROOM_NORMAL,6},{2,ROOM_NORMAL,7},
    {2,ROOM_NORMAL,10},{2,ROOM_NORMAL,11},{2,ROOM_NORMAL,12},{2,ROOM_NORMAL,13},
    {3,ROOM_NORMAL,1},{3,ROOM_NORMAL,3},{3,ROOM_NORMAL,6},{3,ROOM_NORMAL,8},
    {3,ROOM_NORMAL,9},{3,ROOM_NORMAL,10},
    {1,ROOM_ELITE,3},{2,ROOM_ELITE,1},{2,ROOM_ELITE,2},{3,ROOM_ELITE,3},{4,ROOM_ELITE,1},
    {1,ROOM_FUNGI,0},{1,ROOM_AMBUSH,0},{2,ROOM_SLAVERS,0},{2,ROOM_ARENA,0},
    {2,ROOM_BANDITS,0},{3,ROOM_SPHERE,0},
    {3,ROOM_BOSS,DONU},{3,ROOM_BOSS,AWAKENED},
    {2,ROOM_BOSS,AUTOMATON},{2,ROOM_BOSS,COLLECTOR},{1,ROOM_BOSS,SLIME_BOSS},
    {1,ROOM_NORMAL,8},{3,ROOM_ELITE,3},{2,ROOM_ELITE,1}
};
enum { GROUP_COUNT=sizeof groups/sizeof *groups };
static void group_start(int n){
    int g=groups[n].group;
    RoomType r=groups[n].room;
    run_new(&run);run.hints=0;run.act=groups[n].act;run.floor=2;run.seed=6;
    run.version=ACT5;run.normal[0]=g;run.elite[0]=g;
    if(r==ROOM_BOSS)run.boss=g;
    start_battle(r);intro=0;
    Enemy *e=bt.e;
    if(e->kind==SLIME_BOSS||e->kind==13||e->kind==SPIKE_L){
        bool boss=e->kind==SLIME_BOSS;
        e->move=ENEMIES[e->kind].moveN-1;enemy_step(&bt,0,0);
        if(boss)for(int j=0;j<2;j++){
            e[j].newborn=false;e[j].move=ENEMIES[e[j].kind].moveN-1;enemy_step(&bt,j,0);
        }
    }else if(e->kind==COLLECTOR||e->kind==AUTOMATON){
        e->move=0;enemy_step(&bt,0,0);
    }else if(n==GROUP_COUNT-2){
        e[1].difficulty=18;e[1].move=0;enemy_step(&bt,1,0);
    }else if(n==GROUP_COUNT-1){
        e[0].alive=e[1].alive=false;e[2].move=2;enemy_step(&bt,2,0);
    }
    for(int i=0;i<bt.eN;i++)e[i].newborn=false;
    bt.handN=5;bt.energy=3;sel=target=0;
    bt.hand[0]=UPGRADE+C_THUNDER_CLAP;
    for(int j=1;j<5;j++)bt.hand[j]=C_DEFEND;
}
