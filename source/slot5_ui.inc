// The framed art, localized ribbon and dynamic price share one pivot.
static void slot5_face(int id,int price,float x,float y,float w,float h,float angle,float alpha){
    int index=BASE(id)-S5_FIRST;
    paint(HM_CARD+index,x,y,w,h,angle,0xffffff,alpha);
    if(alpha<.1f||w<20)return;
    float s=sinf(angle),c=cosf(angle);
    float lh=h*(224.f/451.f),off=(h-lh)*.5f;
    int label=HM_NAME0+index+S5_N*(!!LEVEL(id)+2*!!uiLang);
    paint(label,x+off*s,y+off*(1-c),w,lh,angle,0xffffff,alpha);
    if(price==-2)return;
    float d=w*.227f,dx=(d-w)*.5f,dy=(d-h)*.5f;
    float cx=x+w*.5f+dx*c-dy*s,cy=y+h*.5f+dx*s+dy*c;
    if(price<=10){
        int base=card_def(BASE(id))->cost;
        int shade=price<0||price==base?0:price<base?1:2;
        int token=price<0?11:price;
        paint(HM_PRICE0+shade*12+token,cx-d/2,cy-d/2,d,d,angle,0xffffff,alpha);
    }else{
        paint(HM_ORB,cx-d/2,cy-d/2,d,d,angle,0xffffff,alpha);
        center(cx,cy-d*.42f,d*.7f,WHITE,"%d",price);
    }
}
