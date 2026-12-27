#include "save_memory.h"
#include "source/history.inc"
static int save_tests(void){
    Run src,dst;
    {
        // The legacy discovery arrays ended two bytes earlier than today's.
        Journal encoded={0};encoded.total=6;encoded.wins=2;encoded.plays[3]=3;
        unsigned char *bits=(unsigned char*)&encoded+offsetof(Journal,seenCards);
        bits[45]=128;bits[46+21]=64;bits[68+5]=4;
        RunStream stream={.history=true};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,&encoded,JOURNAL_V4_BYTES,3,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        read_history();
        if(historyError||journal.plays[3]!=3||!discovered(journal.seenCards,367)||
           !discovered(journal.seenRelics,174)||!discovered(journal.seenPotions,42)||
           discovered(journal.seenCards,K_PRIDE)||discovered(journal.seenRelics,I_CursedKey))return __LINE__;
        discover(journal.seenRelics,I_DarkstonePeriapt);discover(journal.seenCards,K_CURSE_OF_THE_BELL);
        write_history();memset(&journal,0,sizeof journal);read_history();
        if(historyError||!discovered(journal.seenCards,K_CURSE_OF_THE_BELL)||
           !discovered(journal.seenRelics,I_DarkstonePeriapt)||!discovered(journal.seenPotions,42))return __LINE__;
        // New fields survive a reboot, then a torn write falls back to this record.
        journal.details[0]=(RunDetails){.hero=3,.mode=2,.known=1,.score=1234,.mods=(unsigned)VALID_RULES};journal.highMods[0]=VALID_RULES>>32;
        journal.rows[0].deck=DECK_INLINE;journal.rows[0].relics=MAX_RELICS;
        journal.details[0].deck[DECK_INLINE-1]=C_SEARING_BLOW+4*UPGRADE;
        journal.details[0].relics[MAX_RELICS-1]=I_Anchor;
        journal.stats[3].streak=6;journal.badges=15;
        journal.scores[0]=(DailyScore){45000,670,3,1,520,670};
        write_history();memset(&journal,0,sizeof journal);read_history();
        if(historyError||journal.stats[3].streak!=6||journal.badges!=15||journal.scores[0].best!=670||
           history_rules(0)!=VALID_RULES||journal.details[0].relics[MAX_RELICS-1]!=I_Anchor||
           journal.details[0].deck[DECK_INLINE-1]!=C_SEARING_BLOW+4*UPGRADE)return __LINE__;
        journal.badges=31;write_history();
        fileLen[5]/=2;
        memset(&journal,0,sizeof journal);read_history();
        if(historyError||journal.badges!=15)return __LINE__;
        fileLen[4]=fileLen[5]=0;memset(&journal,0,sizeof journal);
    }
    run_new(&src);src.floor=3;
    for(int i=0;i<CARD_COUNT;i++){
        src.deck[1]=upgraded(i);src.deck[2]=C_SEARING_BLOW+UPGRADE*13;
        if(!save_run(&src)||!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
    }
    // Interrupt the latest write and then damage its payload. Both must recover A.
    clear_run();
    src.gold=60;if(!save_run(&src))return __LINE__;
    src.gold=96;if(!save_run(&src))return __LINE__;
    fileLen[3]--;
    if(!load_saved_run(&dst)||dst.gold!=60)return __LINE__;
    fileLen[3]++;memoryFile[3][26]^=1;
    if(!load_saved_run(&dst)||dst.gold!=60)return __LINE__;
    if(!save_run(&src)||!load_saved_run(&dst)||dst.gold!=96)return __LINE__;
    src.deck[1]=C_STRIKE|FREE_TURN;
    if(save_run(&src)||!load_saved_run(&dst)||dst.gold!=96)return __LINE__;
    src.deck[1]=C_WOUND;
    if(save_run(&src))return __LINE__;
    clear_run();
    if(load_saved_run(&dst))return __LINE__;
    run_new(&src);
    // A newer schema or changed payload length must leave both slots untouched.
    for(unsigned i=0;i<2;i++){
        RunStream stream={0};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,&src,sizeof src-i,RUN_SCHEMA+1-i,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        if(save_run(&src)||fileLen[3]||ps_load(&io,&dst,sizeof dst,&meta)!=PS_OK||
            meta.generation!=1||meta.schema!=RUN_SCHEMA+1-i||meta.bytes!=sizeof src-i||run_close(&stream))return __LINE__;
        clear_run();
    }
    // Recreate the previous 163-relic payload on the same ARM ABI.
    {
        run_defect(&src);src.difficulty=6;src.seenEvents|=ASCEND_ONE;
        src.spent[I_Enchiridion]=1;src.count[I_TinyChest]=2;
        src.unlocks[2]=4;src.floor=9;
        unsigned char legacy[OLD_RUN_BYTES]={0};
        size_t offset=offsetof(Run,spent);
        memcpy(legacy,&src,offset+163);
        memcpy(legacy+offset+163,src.count,163);
        memcpy(legacy+OLD_ACT,(unsigned char*)&src+offsetof(Run,act),OLD_TAIL);
        RunStream stream={0};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,legacy,sizeof legacy,1,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        if(!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
        dst.floor=10;dst.count[I_Omamori]=1;
        if(!save_run(&dst)||!load_saved_run(&src)||memcmp(&src,&dst,sizeof src))return __LINE__;
        clear_run();run_new(&src);
    }
    src.difficulty=20;enter_act(&src,3);src.floor=16;
    src.seenEvents|=ASCEND_ONE;src.boss=TIME_EATER;src.secondBoss=DONU;
    src.bossWins=3;src.champions=2;src.perfects=1;src.goldEarned=1298;
    if(!save_run(&src)||!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
    {
        // Previous (0.9.24) storage had three unlock tracks and 166 relic slots.
        unsigned char v2[OLD_RUN_BYTES+4]={0};
        src.count[165]=1;src.spent[164]=1;src.unlocks[2]=5;
        size_t pos=offsetof(Run,spent);
        memcpy(v2,&src,pos+166);memcpy(v2+pos+166,src.count,166);
        memcpy(v2+OLD_ACT+4,&src.act,OLD_TAIL-1);v2[sizeof v2-1]=src.secondBoss;
        clear_run();RunStream stream={0};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,v2,sizeof v2,2,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        if(!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
        if(!save_run(&dst)||!load_saved_run(&src)||memcmp(&src,&dst,sizeof src))return __LINE__;
    }
    {
        unsigned char v3[RUN_V4_BYTES-8]={0};
        size_t pos=offsetof(Run,spent),act=offsetof(Run,act);
        src.spent[174]=1;src.count[174]=19;src.unlocks[3]=6;
        memcpy(v3,&src,pos+175);memcpy(v3+pos+175,src.count,175);
        memcpy(v3+act-8,&src.act,RUN_V4_BYTES-act);
        clear_run();RunStream stream={0};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,v3,sizeof v3,3,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        if(!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
        if(!save_run(&dst)||!load_saved_run(&src)||memcmp(&src,&dst,sizeof src))return __LINE__;
    }
    {
        clear_run();RunStream stream={0};ps_io io=run_io(&stream);ps_info meta;
        if(ps_save(&io,&src,RUN_V4_BYTES,4,&meta)!=PS_OK||run_close(&stream))return __LINE__;
        if(!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
    }
    dst.difficulty=19;if(validate_run(&dst,sizeof dst))return __LINE__;
    dst=src;dst.secondBoss=dst.boss;if(validate_run(&dst,sizeof dst))return __LINE__;
    clear_run();run_new(&src);
    size_t oldSize=offsetof(Run,act);
    unsigned oldHash=checksum(&src,oldSize);
    FILE *old=open_memory(SAVE,"wb");
    write_memory(&src,oldSize,1,old);write_memory(&oldHash,sizeof oldHash,1,old);
    if(!load_saved_run(&dst)||dst.act||memcmp(&src,&dst,oldSize))return __LINE__;
    enter_city(&src);src.floor=7;
    if(!save_run(&src)||!load_saved_run(&dst)||memcmp(&src,&dst,sizeof src))return __LINE__;
    src.boss=4;
    if(save_run(&src))return __LINE__;
    clear_run();
    run_new(&src);
    int gap=(MAX_RELICS-16)*sizeof(int);
    memmove((char*)&src+offsetof(Run,relicN)-gap,(char*)&src+offsetof(Run,relicN),offsetof(Run,purges)-offsetof(Run,relicN));
    size_t lens[]={offsetof(Run,route),offsetof(Run,fights),offsetof(Run,version),offsetof(Run,purges)};
    for(int i=0;i<4;i++){
        lens[i]-=gap;
        unsigned h=checksum(&src,lens[i]);
        FILE *fp=open_memory(SAVE,"wb");
        write_memory(&src,lens[i],1,fp);write_memory(&h,sizeof h,1,fp);
        if(!read_run(&dst,SAVE)||memcmp(src.deck,dst.deck,sizeof src.deck))return __LINE__;
    }
    // Round-trip a deck larger than both inline buffers, with a high rule bit.
    clear_run();run_new(&src);src.variant=2;
    src.modifiers=RULE_BIT(MOD_HOARDER)|RULE_BIT(MOD_SEALED)|RULE_BIT(MOD_CHAOS)|RULE_BIT(MOD_BLUE);
    for(int i=0;i<150;i++)if(!acquire_card(&src,i%2?C_DEFEND:C_STRIKE))return __LINE__;
    if(src.deckN!=460||!save_run(&src)||!load_saved_run(&dst)||dst.deckN!=src.deckN||
       dst.modifiers!=src.modifiers||memcmp(DECK_OF(&src),DECK_OF(&dst),src.deckN*sizeof(int)))return __LINE__;
    // Shrinking below the inline threshold must serialize the live IDs.
    src.deckN=45;DECK_OF(&src)[44]=C_BASH;
    Run small;
    if(!save_run(&src)||!load_saved_run(&small)||small.deckN!=45||small.extended||
       DECK_OF(&small)[44]!=C_BASH)return __LINE__;
    if(!save_run(&dst)||!load_saved_run(&small)||small.deckN!=460||
       memcmp(DECK_OF(&small),DECK_OF(&dst),460*sizeof(int)))return __LINE__;
    deck_release(&small);deck_release(&src);
    Battle huge;battle_start(&huge,&dst,ROOM_NORMAL);
    if(pile_total(&huge)!=470||huge.handN!=5)return __LINE__;
    huge.p.hp=huge.p.maxhp=9000;
    for(int turn=0;turn<20;turn++)end_turn(&huge);
    if(pile_total(&huge)<670||huge.handN>10||huge.pileCap<670)return __LINE__;
    free(huge.piles);
    log_result(&dst,false);
    memset(&journal,0,sizeof journal);read_history();
    if(historyError||journal.rows[0].deck!=dst.deckN||history_rules(0)!=dst.modifiers)return __LINE__;
    for(int i=0;i<dst.deckN;i++)if(history_card(0,i)!=DECK_OF(&dst)[i])return __LINE__;
    free(longDecks[0]);longDecks[0]=NULL;deck_release(&dst);
    fileLen[4]=fileLen[5]=0;memset(&journal,0,sizeof journal);clear_run();
    // A fifth-hero history tail must coexist with unmodified base records.
    historyError=false;hermit=(HermitProgress){0};
    journal.points[0]=123;journal.level[0]=2;
    write_history();read_history();
    if(historyError||hermit.tag||hero_points(0)!=123)return __LINE__;
    slot5_install();slot5_start(&src);src.act=3;src.floor=16;
    src.potions[0]=P_Tonic;src.foesKilled=40;
    if(!note_owned(&src))return __LINE__;
    log_result(&src,true);
    unsigned earned=hermit.points;
    if(earned<300||hermit.level!=1||unlockedPack!=1||historyError)return __LINE__;
    hermit=(HermitProgress){0};journal=(Journal){0};
    read_history();progress_snapshot(&src);
    if(historyError||hero_points(0)!=123||hero_level(0)!=2||hero_level(4)!=1||
       hermit.points!=earned||hermit.plays!=1||hermit.stats.completed!=1||hermit.stats.wins!=1||
       journal.details[0].hero!=4||src.hUnlock!=1||!pool_card(&src,H_LoneWolf)||pool_relic(&src,I_Spyglass)||
       library_hidden(H_Snapshot)||!discovered(hermit.items,0)||!discovered(hermit.potions,0))return __LINE__;
    slot5_start(&src);progress_snapshot(&src);src.floor=1;
    if(!save_run(&src)||!load_saved_run(&dst)||!slot5_run(&dst)||dst.variant||dst.hUnlock!=1)return __LINE__;
    deck_release(&dst);deck_release(&src);
    run_new(&src);log_result(&src,false);read_history();
    if(historyError||hero_points(4)!=earned||journal.details[1].hero!=4||journal.details[0].hero!=0)return __LINE__;
    fileLen[4]=fileLen[5]=0;memset(&journal,0,sizeof journal);hermit=(HermitProgress){0};clear_run();
    return 0;
}
