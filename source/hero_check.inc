// Equal conditions for measuring character silhouettes on the actual 3DS renderer.
// Dedicated Azahar profiles only. Capture the rig and the low-memory fallback.
static int sizeFrame,sizeFailures;
static void rcPrepare(u32 *keys){
    *keys=0;
    if(sizeFrame%90==0){
        selectedSilent=sizeFrame/90;
        seenHints=ALL_HINTS;uiLang=0;tempo=1;
        useSeed=true;seedValue=37;variant=2;
        new_run();actTime=tutorial=0;run.floor=1;
        start_battle(ROOM_NORMAL);intro=0;
        bt.eN=1;init_enemy(&bt,bt.e,2,160);
        sel=target=0;bonesOn=true;rigFallback=false;
    }
    tick=66+sizeFrame%90;
    if(sizeFrame%90==58)bonesOn=false;
}
static void rcCapture(void){
    int t=sizeFrame%90;
    if(t!=48&&t!=82)return;
    if(st!=ST_BATTLE||run.silent!=sizeFrame/90||rigFallback)sizeFailures++;
    const char *names[]={"iron","silent","defect","watcher"};
    char path[64];
    snprintf(path,sizeof path,"sdmc:/%s%s.bgr",names[run.silent],bonesOn?"":"-fallback");
    FILE *f=fopen(path,"wb");
    if(!f){sizeFailures++;return;}
    for(int j=0;j<2;j++){
        const u8 *fb=gfxGetFramebuffer(j?GFX_BOTTOM:GFX_TOP,GFX_LEFT,NULL,NULL);
        size_t size=(j?320:400)*240*3;
        GSPGPU_InvalidateDataCache(fb,size);
        static u8 sample[400*240*3];
        for(size_t i=0;i<size;i++)sample[i]=((const volatile u8 *)fb)[i];
        if(fwrite(sample,1,size,f)!=size)sizeFailures++;
    }
    fclose(f);
}
static bool rcFrame(unsigned elapsed,bool isNew){
    (void)elapsed;
    if(++sizeFrame<360)return false;
    FILE *f=fopen("sdmc:/heroes.done","w");
    if(f){fprintf(f,"new=%d captures=8 errors=%d\n",isNew,sizeFailures);fclose(f);}
    return true;
}
