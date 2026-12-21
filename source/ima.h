#pragma once
#include <stdint.h>
// Mono Microsoft IMA WAV, 1024-byte blocks, low nibble first.
static inline int ima_decode(const uint8_t *in,int16_t *out){
    static const int step[89]={
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,
        60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,
        337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,
        1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,
        5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,
        16818,18500,20350,22385,24623,27086,29794,32767};
    static const int delta[]={-1,-1,-1,-1,2,4,6,8};
    int index=in[2],sample=(int16_t)(in[0]|in[1]<<8);
    if(index>88)return 0;
    *out++=sample;
    for(int i=0;i<2040;i++){
        int code=(in[4+i/2]>>((i&1)*4))&15;
        int s=step[index];
        int diff=(s>>3)+((code&4)?s:0)+((code&2)?s>>1:0)+((code&1)?s>>2:0);
        sample+=(code&8)?-diff:diff;
        if(sample>32767)sample=32767;
        if(sample< -32768)sample=-32768;
        *out++=sample;
        index+=delta[code&7];
        if(index<0)index=0;
        if(index>88)index=88;
    }
    return 2041;
}
