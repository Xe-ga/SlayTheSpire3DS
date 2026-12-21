#define RIG_TEST
#include "source/rig.c"
int test(void){
    const Rig *r=(const Rig*)0x200000;
    unsigned *args=(unsigned*)0x300000;
    int key=args[0];
    if(r->bones>MAXBONES||r->points>MAXPOINTS||r->weights>MAXWEIGHTS||
       r->indices>MAXINDICES||!r->clips[key])return 1;
    float phase=args[1]/10000.f;
    Vertex *out=(Vertex*)0x400000;
    if(args[2]==59&&key==0){
        // Check the pose blend independently of the framebuffer comparison.
        if(r->sockets!=2||!r->clips[3])return 3;
        int count=skin(r,RIG_RISE,phase,phase,289,187,218,102,1,out,59);
        if(count<=0||count%3||count>MAXINDICES)return 4;
        for(int j=0;j<count;j++)if(!isfinite(out[j].x)||!isfinite(out[j].y))return 5;
        for(int j=0;j<2;j++){
            float x,y;
            if(!rig_socket(59,j,&x,&y)||!(x>160&&x<400&&y>30&&y<190))return 6;
        }
    }
    int n=skin(r,key,phase,phase,80,144,134,129,1,out,args[2]);
    for(int i=0;i<r->sockets;i++){
        float x,y;
        if(!rig_socket(args[2],i,&x,&y)||!isfinite(x)||!isfinite(y)||fabsf(x)>400||fabsf(y)>400)return 2;
    }
    args[0]=n;
    return n<0||n%3||n>MAXINDICES;
}