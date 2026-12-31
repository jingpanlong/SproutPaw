/* In stance the local paw retreats at constant speed. A Hermite swing keeps its
   endpoint velocities continuous. Hind legs lead, then the front feet follow. */
static float phase(float value){return value-(int)value;}
static V stride(float u,float contact,float strideLength,float height){
    if(u<contact)return v(0,0,strideLength*(.5f*contact-u));
    float a=(u-contact)/(1-contact);
    float h=sn(PI*a);
    return v(0,height*h*h,strideLength*(ease(a)-a*(1-contact)-.5f*contact));
}
static V sparkOrigin;
static JOB void feet(Space b,Pose *p,V rump,V neck,int s){
    float w=p->walk,r=p->stand,g=p->gallop;
    float phase0=p->cycle;
    float roll=p->tuck,fold=p->sleep,stretch=p->stretch;
    float spin=p->spin*(p->rollDir<0?-1:1);
    V up=v(sn(spin),cs(spin),0);
    float supine=.5f-.5f*cs(spin),beat=s*p->paddle;
    float kick=supine*(1+.58f*beat);
    float knead=s>0?p->pressR:p->pressL;
    float offset=s>0?.5f:0;
    float forePhase=phase0+1+mix(offset,s*.062f,g);
    float hindPhase=phase0+1+mix(offset+.57f,.52f+s*.056f,g);
    V hindStep=stride(phase(hindPhase),mix(.59f,.31f,g),mix(73,158,g),14+12*g);
    V foreStep=stride(phase(forePhase),mix(.59f,.31f,g),mix(73,158,g),16+10*g);
    V hip=add(rump,v(s*14,-1,0));
    V back=add(v(s*(27-12*r),8,2-34*r),mul(hindStep,w));
    back=blend(back,v(s*18,20,-7),p->jump);
    back=blend(back,v(s*17,12,-7),fold);
    back=blend(back,v(s*16,8,-34),stretch);
    V backCurl=v(s*(16+4*kick),-20-14*kick,-20-10*kick);
    backCurl=add(backCurl,mul(up,high(0,10-29.9f*skin.bulk-dot(backCurl,up))));
    back=blend(back,backCurl,roll);
    V knee=blend(hip,back,.45f);knee.z+=12+4*r+hindStep.y*.24f*w;
    V heel=blend(knee,back,.62f);heel.z-=17*r;
    heel.y+=3*r;
    knee=blend(knee,v(s*17,-11-7*kick,-11),roll);
    heel=blend(heel,v(s*16,-19-6*kick,-27),roll);
    ell(b,hip,v(16.4f,22.4f,22.4f),PELT,skin.body);
    groom(b,hip,v(16.4f,22.4f,22.4f),421,PELT,skin.body,3.0f);
    bone(b,hip,knee,14.4f,15,FUR,skin.body);
    bone(b,knee,heel,11.3f,10,FUR,skin.body);
    bone(b,heel,back,8.3f,7,FUR,coatIndex==SIAM?skin.mask:skin.body);
    paw(b,back,.49f*p->jump+roll*(.44f+.76f*supine),s,.99f);
    V shoulder=add(neck,v(15*s,-7,0));
    V foot=add(v(s*(12.2f+2*r),8,25+r*4),mul(foreStep,w));
    float lead=p->side==s?high(p->wave,p->raise):0;
    float hold=high(p->grab,p->jump*.92f);
    foot=blend(foot,v(s*18,43+9*p->jump,61+8*r+4*p->jump),hold);
    if(s==p->side){
        V reach=v(s*43,77,66+3*r);
        V onScreen=pos(b,reach);
        float dx=p->pointerX-onScreen.x,dy=p->pointerY-onScreen.y;
        float k=low(1,22/root(dx*dx+dy*dy+.001f));
        /* Leave space for the toes when tapping during a fast side run. */
        V diff=v(limit(onScreen.x+k*dx,-101,101)-onScreen.x,k*dy,0);
        reach=add(reach,v(dot(b.x,diff),dot(b.y,diff),dot(b.z,diff)));
        foot=blend(foot,reach,p->raise);
        sparkOrigin=pos(b,reach);
    }
    foot=blend(foot,v(s*(38+10*p->wave+9*p->front),63+16*p->wave-5*sq(p->front),49+11*r),p->side==s?p->wave:0);
    if(s==p->side)foot=blend(foot,v(s*(8+6*p->lick),56+9*p->lick,54-2*p->lick),p->groom);
    foot=blend(foot,v(s*16,9,43),fold);
    foot=blend(foot,v(s*16,8,62+s*3),stretch);
    foot.y+=knead*15;
    foot.z+=p->knead*11+5*knead;
    V foreCurl=v(s*(14+4*supine),-19-supine*(12-7*beat),38-6*supine-7*beat);
    foreCurl=add(foreCurl,mul(up,high(0,10-29.9f*skin.bulk-dot(foreCurl,up))));
    foot=blend(foot,foreCurl,roll);
    V elbow=blend(shoulder,foot,.54f);
    elbow.z-=7+4*r;elbow.x+=s*(lead*8+hold*4+p->groom*6);
    elbow.y-=lead*13+hold*6+p->groom*10;
    elbow.z-=w*foreStep.y*.40f;
    elbow=blend(elbow,v(s*16,-21-3*supine,12-3*beat),roll);
    bone(b,shoulder,elbow,11.73f,10,FUR,skin.body);
    bone(b,elbow,foot,9.04f,8,FUR,toeColor());
    float angle=1.46f*high(hold,lead)+.32f*foreStep.y*w/20+.73f*p->groom*(s==p->side);
    angle+=.27f*knead-.15f*p->front*(s==p->side);
    paw(b,foot,mix(angle,.33f+supine*(.82f+.19f*beat),roll),s,1+.12f*lead);
}
static JOB void confetti(Pose *p){
    float e=p->effect;
    if(p->heart>.008f)for(int j=0;j<3;j++){
        float u=ss(j*.126f, .73f+j*.126f,e);
        float size=sn(PI*u)*(j==1?10:7);
        if(size<.25f)continue;
        float x=(j==1?-1:1)*(62+10*sn(4*u+j)+8*j);
        Space h=rz(shift(identity(),v(x,87+86*u,100)),(j==1?.3f:-.28f)+.1f*sn(8*u));
        for(int k=-1;k<=1;k+=2){
            Space m=rz(shift(h,v(size*.32f*k,0,0)),-.70f*k);
            ell(m,v(0,0,0),v(.62f*size,1.03f*size,.56f*size),PINK,0xff5478);
        }
        ball(h,v(-.50f*size,.47f*size,.43f*size),.165f*size,SHINE,0xffefef);
    }
    if(p->star>.01f){
        float r=9*p->star;
        /* Reserve an antialiased margin for the entire rotating sparkle. */
        float edge=(skirt+2.5f)*invZoom+1.36f*r;
        float x=limit(sparkOrigin.x+p->side*(4+12*e),edge-originX*invZoom,(N-originX)*invZoom-edge);
        float y=limit(sparkOrigin.y+13*e,edge-(N-ground)*invZoom,ground*invZoom-edge);
        Space h=rz(shift(identity(),v(x,y,149)),e);
        ell(h,v(0,0,0),v(.31f*r,1.36f*r,.25f*r),METAL,0xffb322);
        ell(h,v(0,0,0),v(r,.37f*r,.25f*r),METAL,0xffcf21);
        ball(h,v(0,0,0),.36f*r,SHINE,0xffef9d);
    }
}
