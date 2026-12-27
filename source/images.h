#pragma once
#include <stdbool.h>
#include "art_ids.h"
#include "hermit_art.h"
bool images_load_hermit(const char *path);
enum { FOE=24, HERO=30, DUNGEON, TITLE, NODE_ART, RELIC_ART=40,  };
bool images_load(void);
void images_free(void);
void art(int id,float x,float y,float w,float h);
void sprite(int id,float cx,float bottom,float w,float h);


void additive_blend(bool enabled);
void paint(int id,float x,float y,float w,float h,float angle,unsigned color,float alpha);
void glyph_rot(int i,float x,float y,float scale,unsigned color,float angle,float alpha);
void glyph(int i,float x,float y,float scale,unsigned color);
void box(float x,float y,float w,float h,unsigned color,float alpha);
#ifndef UI_TEST
void compass_triangle(float x,float y,float x1,float y1,float x2,float y2,unsigned color,float opacity);
#else
static inline void compass_triangle(float x,float y,float x1,float y1,float x2,float y2,unsigned color,float opacity){
    box(x,y,1,1,color,opacity);
}
#endif

void sprite_fade(int id,float cx,float bottom,float w,float h,float alpha);
#ifdef UI_TEST
#define warm_clip(a,b,c) ((void)0)
#ifdef GROUP_HIT_TEST
static float testEye,testDepth;
#define scene_depth(z) (testDepth=(z))
#define stereo_strength() (testEye<0?-testEye:testEye)
#else
#define scene_depth(z) ((void)0)
#define stereo_strength() (0.f)
#endif
#else
void stereo_begin(float slider);
float stereo_strength(void);
void scene_depth(float z);
bool stereo_ready(void);
void stereo_right(void);
void stereo_rig(int page,int first,int count);
bool rig_submit(int page,int first,int count);
void warm_clip(int first,int count,int k);
void images_next_frame(void);
bool images_evict_idle(void);
unsigned images_reads(void);
#endif


#include "bottle_aspect.h"
// Bottle crops are stored in 48x48 cells. Keep their center when fitting the slot.
static inline void fit_bottle(int id,float*x,float*y,float*w,float*h){
    unsigned i=(unsigned)(id-ELIXIR0);
    if(i>=sizeof bottleAspect/sizeof *bottleAspect)return;
    // Optical compensation for the narrow diagonal test tubes (T).
    if(id==ELIXIR3||id==ELIXIR25){
        float scale=*h<=21?1.16f:1.20f;
        *x-=*w*(scale-1)*.5f;*y-=*h*(scale-1)*.5f;
        *w*=scale;*h*=scale;
    }
    float r=bottleAspect[i];
    if(*w>*h*r){*x+=(*w-*h*r)*.5f;*w=*h*r;}
    else {*y+=(*h-*w/r)*.5f;*h=*w/r;}
}
