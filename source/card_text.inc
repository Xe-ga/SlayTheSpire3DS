#include "../modules/text/layout.h"
#include "../modules/descriptions/describe.h"

typedef struct { char s[384];tl_span span[16];int count; } CardText;
typedef struct { int x,y; } TextOrigin;

static int glyph_index(uint32_t cp){
    return character_cell(cp);
}
static int font_step(void *ctx,uint32_t cp){
    (void)ctx;
    if(cp=='@'||cp==0xe000)return 29; // Inline energy token in translated descriptions.
    int i=glyph_index(cp);
    return i<0?-1:advances[i];
}
static void font_emit(void *ctx,uint32_t cp,int x,int y,int px,uint32_t color){
    TextOrigin *p=ctx;
    float k=px/25.f;
    if(cp==0xe000||(cp=='@'&&slot5_run(&run))){
        art(HM_ORB,p->x+x,p->y+y-.04f*px,px*1.04f,px*1.04f);
        return;
    }
    if(cp=='@'){
        int base=run.silent==3?ORB_W0:run.silent==2?ORB_BLUE1:run.silent?ORB_GREEN1:ORB1;
        float d=px*1.13f,left=p->x+x,top=p->y+y-.08f*px;
        for(int j=0;j<5;j++)art(base+(run.silent==1?(j+1)%5:j),left,top,d,d);
        float glass=run.silent==1?d*1.75f:d;
        art(run.silent==3?ORB_W4:run.silent==2?BLUE_GLASS:run.silent?ORB_GREEN6:RED_GLASS,left+(d-glass)/2,top+(d-glass)/2,glass,glass);
        return;
    }
    int idx=glyph_index(cp);
    if(idx>=0)glyph(idx,p->x+x-roundf(3*k),p->y+y-roundf(4*k),k,color);
}
// Cache final, translated labels and their geometry. Changes to damage, colour
// spans or available space miss the cache even during the same combat turn.
typedef struct {uint32_t cp,color;int x,y,px;} LayoutGlyph;
typedef struct {
    char text[384];tl_span spans[16];int n,used,lang;
    u32 color;tl_box box;tl_result result;LayoutGlyph glyphs[128];
} LabelCache;
static void save_glyph(void *ctx,uint32_t cp,int x,int y,int px,uint32_t color){
    LabelCache *c=ctx;
    if(c->used<128)c->glyphs[c->used]=(LayoutGlyph){cp,color,x,y,px};
    c->used++;
}
static tl_result fit_text(const char *s,const tl_span *spans,int n,int x,int y,tl_box box,u32 color,bool draw){
    s=tr(s);
    TextOrigin origin={x,y};
    tl_result result;
    static LabelCache entries[4];
    static unsigned replace;
    size_t len=strlen(s);
    if(st==ST_BATTLE&&len&&len<384&&n>=0&&n<=16){
        LabelCache *hit=NULL;
        for(int i=0;i<4;i++){
            LabelCache *c=&entries[i];
            if(c->lang==uiLang&&c->color==color&&c->n==n&&c->used<=128&&
               !memcmp(&c->box,&box,sizeof box)&&!strcmp(s,c->text)&&
               (!n||!memcmp(c->spans,spans,n*sizeof *spans))){hit=c;break;}
        }
        if(!hit){
            hit=&entries[replace++%4];hit->n=n;hit->lang=uiLang;hit->color=color;hit->used=0;
            hit->box=box;memcpy(hit->text,s,len+1);
            if(n)memcpy(hit->spans,spans,n*sizeof *spans);
            tl_layout(s,len,&box,color,spans,n,font_step,save_glyph,hit,&hit->result);
        }
        if(!draw)return hit->result;
        if(hit->used<=128){
            for(int i=0;i<hit->used;i++){
                LayoutGlyph *g=&hit->glyphs[i];
                font_emit(&origin,g->cp,g->x,g->y,g->px,g->color);
            }
            return hit->result;
        }
    }
    tl_layout(s,len,&box,color,spans,n,font_step,draw?font_emit:NULL,&origin,&result);
    return result;
}
static cd_value fixed_value(int n){return (cd_value){n,n,n};}
static bool generated_description(CardText *out,const Battle *b,int id,int t,bool compact){
    if(slot5_card(id))return false;
    int base=BASE(id);
    const CardDef *c=card_def(id);
    cd_value magic={CARDS[base].magic,PLUS[base].magic,c->magic};
    int current=card_damage(b,id,t);
    if(b&&t>=0&&t<b->eN)current=limit_enemy_damage(b,b->e+t,current,true);
    cd_value dmg={CARDS[base].damage,PLUS[base].damage,current};
    cd_value block={CARDS[base].block,PLUS[base].block,card_block(b,id)};
    cd_effect fx[5];
    int n=0;
#define ADD(op,to,v) fx[n++]=(cd_effect){op,to,CD_ALWAYS,v,fixed_value(1)}
    switch(base){
    case C_STRIKE:case C_BLUDGEON:case C_SWIFT_STRIKE:ADD(CD_DAMAGE,CD_ONE,dmg);break;
    case C_CLEAVE:ADD(CD_DAMAGE,CD_ALL,dmg);break;
    case C_DEFEND:case C_GOOD_INSTINCTS:case C_IMPERVIOUS:ADD(CD_BLOCK,CD_SELF,block);break;
    case C_BODY_SLAM:ADD(CD_ARMOR_DAMAGE,CD_ONE,dmg);break;
    case C_IRON_WAVE:ADD(CD_BLOCK,CD_SELF,block);ADD(CD_DAMAGE,CD_ONE,dmg);break;
    case C_TWIN_STRIKE:case C_PUMMEL:case C_SWORD_BOOMERANG:
        ADD(CD_DAMAGE,base==C_SWORD_BOOMERANG?CD_RANDOM:CD_ONE,dmg);
        fx[0].hits=base==C_TWIN_STRIKE?fixed_value(2):magic;break;
    case C_SHRUG_IT_OFF:case C_FINESSE:ADD(CD_BLOCK,CD_SELF,block);ADD(CD_DRAW,CD_SELF,fixed_value(1));break;
    case C_POMMEL_STRIKE:case C_FLASH_OF_STEEL:
        ADD(CD_DAMAGE,CD_ONE,dmg);ADD(CD_DRAW,CD_SELF,base==C_FLASH_OF_STEEL?fixed_value(1):magic);break;
    case C_CLOTHESLINE:case C_BASH:case C_UPPERCUT:
        ADD(CD_DAMAGE,CD_ONE,dmg);
        if(base!=C_BASH){ADD(CD_WEAK,CD_ONE,magic);}
        if(base!=C_CLOTHESLINE){ADD(CD_VULN,CD_ONE,magic);}
        break;
    case C_INFLAME:case C_DEMON_FORM:
        ADD(CD_POWER,CD_SELF,magic);
        if(base==C_DEMON_FORM)fx[0].when=CD_TURN_START;
        break;
    case C_BANDAGE_UP:ADD(CD_HEAL,CD_SELF,magic);break;
    case C_BLIND:case C_TRIP:ADD(base==C_BLIND?CD_WEAK:CD_VULN,LEVEL(id)?CD_ALL:CD_ONE,magic);break;
    case C_INTIMIDATE:case C_SHOCKWAVE:
        ADD(CD_WEAK,CD_ALL,magic);
        if(base==C_SHOCKWAVE){ADD(CD_VULN,CD_ALL,magic);}
        break;
    case C_THUNDER_CLAP:ADD(CD_DAMAGE,CD_ALL,dmg);ADD(CD_VULN,CD_ALL,fixed_value(1));break;
    case C_BLOODLETTING:ADD(CD_LOSE_HP,CD_SELF,fixed_value(3));ADD(CD_ENERGY,CD_SELF,magic);break;
    case C_SEEING_RED:ADD(CD_ENERGY,CD_SELF,fixed_value(2));break;
    case C_OFFERING:ADD(CD_LOSE_HP,CD_SELF,fixed_value(6));ADD(CD_ENERGY,CD_SELF,fixed_value(2));ADD(CD_DRAW,CD_SELF,magic);break;
    case C_MASTER_OF_STRATEGY:ADD(CD_DRAW,CD_SELF,magic);break;
    default:return false;
    }
    if(c->exhaust){ADD(CD_BURN,CD_SELF,fixed_value(0));}
#undef ADD
    cd_request req={fx,n,!!LEVEL(id),b!=NULL,compact};
    cd_span spans[16];cd_size need;
    if(cd_describe(&req,out->s,sizeof out->s,spans,16,&need)!=CD_OK)return false;
    static const u32 colors[]={WHITE,0xaaff61,0xff8980,AMBER,ICE};
    out->count=need.spans;
    for(int j=0;j<out->count;j++)out->span[j]=(tl_span){spans[j].begin,spans[j].end,colors[spans[j].style]};
    return true;
}
static void localized_card(const Battle*b,int id,int t,char*out,int cap){
    if(slot5_card(id)||!uiLang){describe_card(b,id,t,out,cap);return;}
    char key[16];snprintf(key,sizeof key,"@%d",BASE(id)+(LEVEL(id)?CARD_TOTAL:0));
    const char *s=tr(key);
    render_description(b,id,t,out,cap,s==key?card_def(id)->desc:s);
}
static int read_number(const char **cursor,int fallback){
    const char *p=*cursor;
    while(*p&&(*p<'0'||*p>'9'))p++;
    int value=*p?atoi(p):fallback;
    while(*p>='0'&&*p<='9')p++;
    *cursor=p;
    return value;
}
// Compare against the printed level first. Combat modifiers take precedence
// over the permanent upgrade, including when they cancel its benefit.
static void printed_text(CardText *out,const Battle *b,int id,int t){
    out->count=0;
    localized_card(b,id,t,out->s,sizeof out->s);
    if(slot5_card(id)){
        const char *word=uiLang?"Dead On":"В яблочко";
        const char *start=strstr(out->s,word);
        if(start){
            int pos=(int)(start-out->s);
            bool ready=b==&bt&&slot5_ready(b,sel)&&b->hand[sel]==id;
            out->span[out->count++]=(tl_span){pos,pos+strlen(word),ready?0xaaff61:AMBER};
        }
    }
    if(!LEVEL(id)&&!b)return;
    char printed[384],base[384];
    const char *ref=out->s,*old;
    if(b){localized_card(NULL,id,0,printed,sizeof printed);ref=printed;}
    old=ref;
    if(LEVEL(id)){
        localized_card(NULL,numbered_upgrade(id)?id-UPGRADE:BASE(id),0,base,sizeof base);
        old=base;
    }
    const char *p=out->s;
    while(*p&&out->count<16){
        if(*p<'0'||*p>'9'){p++;continue;}
        const char *start=p;
        int now=read_number(&p,0),normal=read_number(&ref,now);
        int prior=read_number(&old,normal);
        if(now!=normal||prior!=normal){
            // The keyword may be after the damage number. Layout expects byte order.
            int at=out->count++;
            while(at>0&&out->span[at-1].begin>(size_t)(start-out->s)){
                out->span[at]=out->span[at-1];at--;
            }
            out->span[at]=(tl_span){start-out->s,p-out->s,now<normal?0xff8980:0xaaff61};
        }
    }
}
static tl_result prepare_text(CardText *out,const Battle *b,int id,int t,tl_box box){
    out->count=0;
    if(!uiLang&&generated_description(out,b,id,t,false)){
        tl_result fit=fit_text(out->s,out->span,out->count,0,0,box,WHITE,false);
        if(fit.consumed==strlen(out->s))return fit;
        generated_description(out,b,id,t,true);
    }else{
        printed_text(out,b,id,t);
    }
    return fit_text(out->s,out->span,out->count,0,0,box,WHITE,false);
}
static void effect_text(const Battle *b,int id,int t,int x,int y,int w,int h){
    CardText d;
    tl_box box={w,h,11,16,2,0,TL_LEFT};
    prepare_text(&d,b,id,t,box);
    fit_text(d.s,d.span,d.count,x,y,box,WHITE,true);
}