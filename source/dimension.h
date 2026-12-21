#pragma once
#include <math.h>
enum { DIM_CHEST=1, DIM_BLOCK=2, DIM_HEAL=4, DIM_PENDING=8, DIM_PAID=16,
       DIM_ARENA_BLOCK=32, DIM_ARENA_HEAL=64 };
static inline void dim_clear_room(Run*r){r->dimFlags=0;r->coinBefore=0;}
static inline bool dim_offer(Run*r,unsigned roll){
    if(r->variant==1||r->dimReward||r->relicN>=MAX_RELICS-1||roll%300>=3)return false;
    r->dimReward=1+roll%300;r->dimFlags|=DIM_CHEST;
    return true;
}
typedef struct {
    bool low,stable;
    float x,y,z,scale;
    unsigned neutral,hold,last;
} DimMotion;
static inline bool dim_slider(DimMotion*m,float raw){
    if(raw<=.015f)m->low=true;
    if(raw<.06f||!m->low)return false;
    m->low=false;return true;
}
static inline bool dim_tilt(DimMotion*m,float x,float y,float z,unsigned now){
    float g=sqrtf(x*x+y*y+z*z);
    if(now-m->last>140)*m=(DimMotion){0};
    m->last=now;
    if(g<40||(m->scale>0&&fabsf(g/m->scale-1)>.18f)){
        m->hold=0;if(!m->stable)m->scale=0;
        return false;
    }
    x/=g;y/=g;z/=g;
    float dot=x*m->x+y*m->y+z*m->z;
    if(!m->stable){
        if(m->scale==0||dot<.993f){
            m->x=x;m->y=y;m->z=z;m->scale=g;m->neutral=now;
        }else if(now-m->neutral>=320)m->stable=true;
        return false;
    }
    // Gravity in the console's frame, relative to the player's neutral pose.
    if(dot>.74f||dot<.15f||fabsf(x-m->x)<.36f){m->hold=0;return false;}
    if(!m->hold)m->hold=now;
    return now-m->hold>=400;
}
static inline int dim_balance(const unsigned char *buf,size_t size){
    if(size!=20||buf[0]||buf[1]!=0x4f||buf[2]||buf[3])return -1;
    unsigned amount=buf[4]+256u*buf[5];
    return amount<=300?(int)amount:-1;
}
static inline int dim_settle(Run*r,int observed){
    if(!(r->dimFlags&DIM_PENDING)||!r->coinBefore||observed<0)return -1;
    if(observed+1!=r->coinBefore&&observed!=r->coinBefore)return -1;
    int spent=observed+1==r->coinBefore;
    r->dimFlags=(r->dimFlags&~DIM_PENDING)|(spent?DIM_PAID:0);
    r->coinBefore=0;return spent;
}
