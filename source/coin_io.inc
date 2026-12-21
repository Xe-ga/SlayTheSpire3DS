// The worker never touches Run, renderer, or saves. Only an explicit confirmed
// debit may open for write. Never create, resize, replace, or repair extdata.
static int coinBalance=-1;
static bool coinBusy,coinFailed,coinFocus,coinConfirm;
static struct { int expected,balance;bool attempted; } coinJob;
static bool coin_complete(int waitResult){
    // threadJoin(thread,0) returns a positive timeout (0x09401BFE) while
    // the worker still owns coinJob. Only zero is a completed join.
    if(!coinBusy||waitResult!=0)return false;
    coinBusy=false;
    coinBalance=coinJob.balance;
    if(run.dimFlags&DIM_PENDING){
        int paid;
        if(coinJob.expected&&!coinJob.attempted){
            // Changed before the write, no amount was debited by us.
            run.dimFlags&=~DIM_PENDING;run.coinBefore=0;paid=0;
        }else paid=dim_settle(&run,coinBalance);
        if(paid>=0)dim_checkpoint();
        if(paid>0){
            gain_gold(&run,25);dimPulse=42;dimPulseId=I_DimensionalCoin;sound(S_GOLD);
        }else if(paid<0||coinJob.expected){coinFailed=true;sound(S_REJECT);}
    }
    return true;
}
#ifndef UI_TEST
static Thread coinThread;
static bool coinCanSleep,coinCanHome;
static int coin_read(Handle f){
    unsigned char record[20];u32 done=0;u64 size=0;
    if(R_FAILED(FSFILE_GetSize(f,&size))||size!=sizeof record||
       R_FAILED(FSFILE_Read(f,&done,0,record,sizeof record))||done!=size)return -1;
    return dim_balance(record,done);
}
static void coin_worker(void *unused){
    (void)unused;
    FS_Archive archive=0;
    u32 path[]={MEDIATYPE_NAND,0xf000000bu,0};
    if(R_FAILED(FSUSER_OpenArchive(&archive,ARCHIVE_SHARED_EXTDATA,
        (FS_Path){PATH_BINARY,sizeof path,path})))return;
    Handle f=0;
    int expected=coinJob.expected;
    if(R_SUCCEEDED(FSUSER_OpenFile(&f,archive,fsMakePath(PATH_ASCII,"/gamecoin.dat"),
        FS_OPEN_READ|(expected>0?FS_OPEN_WRITE:0),0))){
        int before=coin_read(f);
        if(expected>0&&before==expected){
            const u16 next=(u16)(before-1);u32 written=0;
            coinJob.attempted=true;
            Result res=FSFILE_Write(f,&written,4,&next,sizeof next,FS_WRITE_FLUSH);
            // Verify through a freshly opened handle even on a transport error.
            if(R_SUCCEEDED(res)&&written==sizeof next)FSFILE_Flush(f);
        }else coinJob.balance=before;
        FSFILE_Close(f);
        if(coinJob.attempted&&R_SUCCEEDED(FSUSER_OpenFile(&f,archive,
            fsMakePath(PATH_ASCII,"/gamecoin.dat"),FS_OPEN_READ,0))){
            coinJob.balance=coin_read(f);FSFILE_Close(f);
        }
    }
    FSUSER_CloseArchive(archive);
}
static bool coin_launch(int expected){
    if(coinBusy)return false;
    coinJob.expected=expected;coinJob.balance=-1;coinJob.attempted=false;
    if(expected){
        coinCanSleep=aptIsSleepAllowed();coinCanHome=aptIsHomeAllowed();
        aptSetSleepAllowed(false);aptSetHomeAllowed(false);
    }
    coinThread=threadCreate(coin_worker,NULL,16*1024,0x30,-2,false);
    coinBusy=coinThread!=NULL;
    if(!coinBusy&&expected){aptSetSleepAllowed(coinCanSleep);aptSetHomeAllowed(coinCanHome);}
    return coinBusy;
}
static void coin_poll(bool close){
    if(!coinBusy||!coin_complete(threadJoin(coinThread,close?UINT64_MAX:0)))return;
    threadFree(coinThread);coinThread=NULL;
    if(coinJob.expected){aptSetSleepAllowed(coinCanSleep);aptSetHomeAllowed(coinCanHome);}
}
#else
static bool coin_launch(int expected){(void)expected;return false;}
#endif
static void coin_open(void){
    coinFocus=coinConfirm=coinFailed=false;coinBalance=-1;
    if(!has_relic(&run,I_DimensionalCoin))return;
    // A resumed room starts from its pre-entry gold. Restore the benefit once.
    if(run.dimFlags&DIM_PAID)gain_gold(&run,25);
    if(!coin_launch(0))coinFailed=true;
}
static bool coin_available(void){
    return !coinBusy&&coinBalance>0&&!(run.dimFlags&(DIM_PAID|DIM_PENDING))&&
           !has_relic(&run,I_Ectoplasm)&&saved;
}
static void coin_pay(void){
    coinConfirm=false;
    if(!coin_available())return;
    run.coinBefore=coinBalance;run.dimFlags|=DIM_PENDING;
    // A recoverable intent must reach the SD before a debit is allowed.
    if(!dim_checkpoint()||!coin_launch(coinBalance)){
        run.dimFlags&=~DIM_PENDING;run.coinBefore=0;
        coinFailed=true;coinBalance=-1;sound(S_REJECT);
    }
}
