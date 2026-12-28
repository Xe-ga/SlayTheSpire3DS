#pragma once
#include <stdbool.h>
#include <stdio.h>
bool rig_hermit(FILE*);
enum {RIG_BASE_FIRST=8,RIG_RISE=16};
enum {RIG_MERCHANT=65,RIG_NEOW=66,RIG_SILENT=67,RIG_DEFECT=68,RIG_WATCHER=69,RIG_HERMIT=70,RIG_COUNT=71};
// Both passes use the same sampled skeleton, even during a blended attack.
typedef void (*RigLayer)(bool behind,float width,float opacity);
bool rig_layered(int id,int key,float idle,float action,float x,float floorY,float width,float height,float opacity,RigLayer layer);
bool rig_draw(int id,int key,float idle,float action,float x,float floorY,float width,float height,float opacity);
void rig_begin(void);
unsigned rig_failures(void);
void rig_free(void);
bool rig_socket(int id,int emitter,float *x,float *y);
