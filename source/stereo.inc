// One scene evaluation per frame. Only primitive submissions are repeated.
// In particular, skinned meshes reuse the first eye's linear vertex stream.
enum DrawKind { D_IMAGE, D_TINT, D_RECT, D_LETTER, D_BLEND, D_RIG, D_DEPTH, D_TRIANGLE };
typedef struct {
    enum DrawKind kind;
    int id;
    float x,y,w,h,angle,alpha;
    unsigned color;
} EyeDraw;
enum { EYE_LIMIT=2304 };
static EyeDraw eyeDraws[EYE_LIMIT];
static int eyeN;
static float eyeScale,eyeZ;
static bool collecting,overflow;
static inline void remember(EyeDraw cmd){
    if(eyeN<EYE_LIMIT)eyeDraws[eyeN++]=cmd;
    else overflow=true;
}
void stereo_begin(float slider){
    eyeScale=-slider;eyeZ=0;eyeN=0;overflow=false;collecting=slider>0;
}
float stereo_strength(void){return fabsf(eyeScale);}
void scene_depth(float z){
    if(!eyeScale||eyeZ==z)return;
    if(collecting)remember((EyeDraw){.kind=D_DEPTH,.x=z});
    eyeZ=z;
    C2D_Flush();
    C2D_ViewReset();
    if(z)C2D_ViewTranslate(eyeScale*z,0);
}
void stereo_rig(int page,int first,int count){
    if(collecting)remember((EyeDraw){D_RIG,page,first,count});
}
bool stereo_ready(void){
    scene_depth(0);
    collecting=false;
    if(overflow)eyeScale=0;
    return !overflow;
}
void stereo_right(void){
    eyeScale=-eyeScale;
    for(int i=0;i<eyeN;i++){
        const EyeDraw *d=eyeDraws+i;
        switch(d->kind){
        case D_DEPTH:scene_depth(d->x);break;
        case D_IMAGE:art(d->id,d->x,d->y,d->w,d->h);break;
        case D_TINT:paint(d->id,d->x,d->y,d->w,d->h,d->angle,d->color,d->alpha);break;
        case D_TRIANGLE:
            compass_triangle(d->x,d->y,d->w,d->h,d->angle,d->alpha,d->color,d->id/255.f);break;
        case D_RECT:box(d->x,d->y,d->w,d->h,d->color,d->alpha);break;
        case D_LETTER:glyph_rot(d->id,d->x,d->y,d->w,d->color,d->angle,d->alpha);break;
        case D_BLEND:additive_blend(d->id);break;
        case D_RIG:rig_submit(d->id,(int)d->x,(int)d->y);break;
        }
    }
    scene_depth(0);
    eyeScale=0;
}
