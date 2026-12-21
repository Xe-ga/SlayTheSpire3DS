#ifndef CD_DESCRIBE_H
#define CD_DESCRIBE_H
#include <stdint.h>
#include <stddef.h>
typedef enum { CD_DAMAGE,CD_BLOCK,CD_DRAW,CD_WEAK,CD_VULN,CD_POWER,
 CD_ENERGY,CD_HEAL,CD_LOSE_HP,CD_BURN,CD_REPEAT,CD_COPY,CD_DISCARD,
 CD_ARMOR_DAMAGE,CD_END_TURN } cd_op;
typedef enum { CD_SELF,CD_ONE,CD_ALL,CD_RANDOM } cd_target;
typedef enum { CD_ALWAYS,CD_IF_WEAK,CD_IF_BLOCK,CD_IF_KILL,CD_TURN_START } cd_when;
typedef enum { CD_PLAIN,CD_UP,CD_DOWN,CD_KEYWORD,CD_RESOURCE } cd_style;
typedef struct { int base, upgraded, current; } cd_value;
typedef struct { cd_op op; cd_target target; cd_when when; cd_value amount,hits; } cd_effect;
typedef struct { const cd_effect *effects; size_t count; int upgraded,combat,compact; } cd_request;
typedef struct { size_t begin,end; cd_style style; } cd_span;
typedef struct { size_t bytes, spans; } cd_size;
typedef enum { CD_OK,CD_SMALL,CD_BAD } cd_status;
cd_status cd_describe(const cd_request *r,char *buf,size_t cap,cd_span *styles,size_t slots,cd_size *required);
#endif
