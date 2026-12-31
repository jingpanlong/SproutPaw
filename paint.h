/* Software projection, depth, strand groom and coat shaders. All positions in model units. */
#pragma once
#include "base.h"
enum { FUR,FACE,CHEEK,GLASS,PINK,SILK,METAL,PAINT,SHINE,INK,EAR,PELT,TAIL };
#include "coat.h"
static V rgb(U32 c){return v((float)(c>>16&255),(float)(c>>8&255),(float)(c&255));}
static U32 pixel(V c){return ((U32)limit(c.x+.5f,0,255)<<16)|((U32)limit(c.y+.5f,0,255)<<8)|(U32)limit(c.z+.5f,0,255);}
#define GRID 768
static int N;
static float Z[GRID*GRID];
static U32 albedo[GRID*GRID];
static float zoom,ground,originX,irisX,irisY,aperture,viewSin,bearingX,bearingZ,spread;
static V white,base,deep,tailTangent;
static float tailTaper;
static int clipped;
static V contacts[8];
static int contactCount;
static float groundRoll,footX,footY;
static float invZoom,invTilt;
static int skirt;
static U8 solid[GRID*GRID];
static void startView(int n,float units,float floorY,int coat){
    N=n;zoom=n/units;ground=n*floorY;originX=n*.5f;
    coatIndex=coat;skin=coats[coat];white=rgb(skin.white);base=rgb(skin.base);deep=rgb(skin.deep);
    for(int i=0;i<n*n;i++){Z[i]=-500;solid[i]=0;}
    groundRoll=0;clipped=contactCount=0;invZoom=1/zoom;invTilt=1/.50553334f;skirt=clamp(nearest(zoom*1.58f),1,6);
}
/* Markings are evaluated in the object's rest frame so every strand carries
   its root colour through a turn. Calico islands are deliberately asymmetric. */
static float patch(float x,float y,float a,float b,float w,float h){
    return ss(1.15f,.86f,sq((x-a)/w)+sq((y-b)/h));
}
static V pattern(V p){
    float x=F(p.x),y=p.y,front=ss(-.4f,.64f,p.z);
    float fiber=sn(91*p.x+8*sn(7*y))*sn(48*y-16*x);
    float silk=sn(143*p.x*(1-.22f*y)+8*sn(4*y))*sn(41*x+27*y);
    y+=.024f*fiber;
    V c=base;
    if(coatIndex==DOLL||coatIndex==TUX){
        if(coatIndex==DOLL){
            float mask=sat(.23f+.72f*front-.59f*y-.29f*x*x);
            c=blend(rgb(skin.tip),rgb(skin.mask),mask);
            c=blend(c,deep,.56f*patch(x,y,.46f,-.01f,.355f,.345f)*front+.22f*ss(.36f,.94f,y));
        }else c=blend(base,deep,ss(.35f,-.68f,y)*.63f);
        float arch=.60f-2.45f*x+1.25f*x*x;
        if(coatIndex==TUX)arch=.16f-2.9f*x+1.81f*x*x;
        float flame=ss(.052f,-.067f,y-arch+.034f*sn(p.x*13))*front;
        c=blend(c,white,high(flame,ss(-.28f,-.64f+.08f*x,y)*front));
    }else if(coatIndex==SIAM){
        float mask=ss(.95f,.29f,1.08f*x*x+sq(y+.17f)*1.38f)*front;
        c=blend(rgb(skin.tip),rgb(skin.mask),mask);
        c=blend(c,deep,mask*ss(.66f,.11f,x*x+sq(y+.08f))*.92f);
    }else if(coatIndex==CALICO){
        float xx=p.x+.06f*sn(y*10)+.04f*fiber;
        c=blend(white,rgb(skin.tip),high(patch(xx,y,.61f,.38f,.58f,.66f),patch(xx,y,-.09f,.88f,.54f,.41f)));
        c=blend(c,deep,high(patch(xx,y,-.65f,.48f,.53f,.82f),patch(xx,y,.9f,-.17f,.25f,.295f)));
    }else if(barred()||coatIndex==GOLD){
        float u=x-.12f*y+.052f*sn(y*7+x*4);
        float center=ss(.073f,.017f,x+.021f*sn(y*10))*ss(.31f,.72f,y);
        float brow=ss(.094f,.019f,F(u-.173f))*ss(.20f,.5f,y);
        float side=ss(.089f,.013f,F(u-.415f))*ss(.29f,.67f,y);
        float cheek=ss(.50f,.79f,x);
        float h=y-.40f*x-.052f*sn(x*11);
        float bars=(ss(.081f,.023f,F(h+.33f))+ss(.077f,.012f,F(h+.54f)))*cheek;
        float stripes=sat(center+brow+side+bars);
        c=blend(base,rgb(skin.tip),ss(.69f,-.33f,y)*.91f);
        c=blend(c,deep,stripes*(coatIndex==GOLD?.29f:.92f));
        float bib=ss(.081f,-.092f,y+.455f-.55f/(1+28*x*x))*front;
        c=blend(c,white,high(bib,ss(-.44f,-.82f,y)*.68f));
        float line=ss(.0f,.13f,y)*ss(.39f,.17f,y)*ss(.2f,.33f,x)*ss(.73f,.52f,x);
        c=blend(c,white,line*.8f*front);
    }else{
        c=blend(base,rgb(skin.tip),.46f*ss(.12f,-.79f,y));
        c=blend(c,deep,.26f*ss(-.06f,.96f,y));
    }
    float socket=sq((x-.376f)*3.56f)+sq((y+.087f)*3.07f);
    c=mul(c,1-.19f*ss(1.45f,.58f,socket)*front);
    return add(c,mul(v(5,5,5),fiber+silk));
}
static V mantle(V p,V c){
    float y=p.y,x=F(p.x);
    if(coatIndex==CALICO){
        float z=p.z+.06f*sn(9*y+3*x);
        c=blend(c,rgb(skin.tip),patch(z,y,-.44f,.24f,.63f,.75f));
        c=blend(c,deep,high(patch(z,y,.55f,.6f,.51f,.63f),patch(z,y,-.73f,-.17f,.47f,.39f)));
    }else if(coatIndex==BENGAL){
        float u=(p.z+.076f*sn(8*y))*2.41f,v=y*2.04f+.22f*sn(7*p.z);
        u+=.44f*nearest(v);
        float r=sq(u-nearest(u))+.83f*sq(v-nearest(v));
        c=blend(c,rgb(skin.mask),ss(.153f,.082f,r));
        c=blend(c,deep,ss(.024f,.059f,r)*ss(.17f,.10f,r));
    }else if(barred()){
        float bars=sn(13*p.z+3.2f*sq(x)+1.4f*y+.4f*sn(12*y));
        c=blend(c,deep,ss(.42f,.96f,bars)*ss(-.56f,.25f,y)*.79f);
    }else if(coatIndex==GOLD||coatIndex==BLUE||coatIndex==BOMBAY)c=blend(c,deep,ss(.11f,1,y)*.36f);
    else if(coatIndex==DOLL||coatIndex==SIAM)c=blend(c,base,ss(.05f,.88f,y)*.61f);
    return blend(c,rgb(chestColor()),ss(-.27f,-.83f,y));
}
static V material(int kind,V n,V p,V c,float height){
    if(kind==SHINE)return c;
    if(kind==INK)return mul(c,.88f+.12f*n.z);
    if(kind==GLASS){
        float x=p.x-irisX,y=p.y-irisY,r=sq(x)+sq(y);
        float glint=sat(.56f-.66f*p.y-.10f*x);
        float grain=.09f*sn(37*x-23*y)*sn(55*y+29*x)+.057f*sn(48*x+8*y);
        glint+=.15f*ss(.65f,.23f,r)-.18f*ss(.26f,.64f,p.y);
        V ir=blend(rgb(skin.shadow),rgb(skin.eye),sat(glint+grain));
        ir=blend(ir,rgb(0x15111b),ss(.62f,.96f,p.x*p.x+p.y*p.y));
        float iris=ss(.91f,1.08f,sq(x/(.521f+aperture))+sq(y/(.687f+.55f*aperture)));
        V lens=blend(rgb(0x130e1d),ir,iris);
        float glow=ss(.04f,.4f,p.y)*ss(.98f,.59f,r);
        return add(lens,mul(v(32,33,51),glow));
    }
    if(kind==FACE)c=pattern(p);
    if(kind==PELT)c=mantle(p,c);
    if(kind==EAR)c=blend(c,rgb(0xffb8ae),ss(.6f,-.75f,p.y)*.5f);
    float light=-.405f*n.x+.64f*n.y+.655f*n.z;
    float mid=sat(.50f+.50f*light);
    float rim=sq(1-sat(n.z))*(.42f+.42f*sat(n.y+.42f));
    float l=.555f+.484f*mid+.055f*ss(-16,36,height);
    if(kind==CHEEK)l+=.04f;
    V out=v(c.x*(l+.015f),c.y*(l-.02f*(1-mid)),c.z*l+13*(1-mid));
    return add(out,mul(v(65,60,54),rim));
}
static JOB void ell(Space a,V center,V size,int kind,U32 color){
    V o=pos(a,center),rx=mul(a.x,1/size.x),ry=mul(a.y,1/size.y),rz=mul(a.z,1/size.z);
    V dx=v(rx.x,ry.x,rz.x),dy=v(rx.y,ry.y,rz.y),dz=v(rx.z,ry.z,rz.z);
    float inv=1/dot(dz,dz), step=1/zoom;
    float zMax=o.z+root(sq(size.x*a.x.z)+sq(size.y*a.y.z)+sq(size.z*a.z.z))+(kind==FACE?6:0);
    float cx=originX+o.x*zoom,cy=ground-o.y*zoom;
    float w=zoom*root(sq(size.x*a.x.x)+sq(size.y*a.y.x)+sq(size.z*a.z.x));
    if(kind==FACE)w*=1.065f;
    float h=zoom*root(sq(size.x*a.x.y)+sq(size.y*a.y.y)+sq(size.z*a.z.y));
    if(cx-w<0||cx+w>N||cy-h<0||cy+h>N)clipped=1;
    int x0=max(0,(int)(cx-w)),x1=min(N,(int)(cx+w+1));
    int y0=max(0,(int)(cy-h)),y1=min(N,(int)(cy+h+1));
    V tint=rgb(color);
    for(int y=y0;y<y1;y++){
        V row=mul(dy,(cy-y-.5f)*step);
        for(int x=x0;x<x1;x++){
            int i=y*N+x;
            if(Z[i]>=zMax)continue;
            V q=add(row,mul(dx,(x+.5f-cx)*step));
            V ray=dz;
            float slope=0,scaleX=1,localInv=inv;
            if(kind==FACE){
                float y0=q.y-dz.y*dot(q,dz)*inv;
                scaleX=1+.119f*y0;
                q.x*=scaleX;ray.x*=scaleX;
                localInv=1/dot(ray,ray);slope=.119f;
            }
            float b=dot(q,ray),f=1-dot(q,q)+b*b*localInv;
            if(f<=0)continue;
            float t=root(f*localInv)-b*localInv,z=o.z+t;
            if(z<=Z[i])continue;
            V p=add(q,mul(ray,t)),pn=v(p.x*scaleX,p.y+slope*p.x*p.x/scaleX,p.z);
            V normal=unit(v(dot(pn,dx),dot(pn,dy),dot(pn,dz)));
            /* Remove the longitudinal part of the normal on the swept
               tail. Leave the very end spherical for a rounded tip. */
            if(kind==TAIL){
                float along=dot(normal,tailTangent);
                normal=unit(sub(normal,mul(tailTangent,along*(along<0?.97f:tailTaper))));
            }
            U32 col=pixel(material(kind,normal,p,tint,o.y+(cy-y)*step));
            if((kind==FUR||kind==PELT||kind==TAIL)&&z-Z[i]<4.0f&&(albedo[i]>>24)==1){
                float mixAmt=.5f+.125f*(z-Z[i]);
                col=pixel(blend(rgb(albedo[i]),rgb(col),mixAmt));
            }
            solid[i]=1;Z[i]=z;albedo[i]=col|((kind==FUR||kind==PELT||kind==TAIL)?0x01000000u:0x02000000u);
        }
    }
}
static void ball(Space a,V p,float r,int kind,U32 color){ell(a,p,v(r,r,r),kind,color);}
static void bone(Space a,V p,V q,float radius,float ext,int kind,U32 color){
    Space b=shift(a,blend(p,q,.5f));
    V d=sub(q,p);float len=root(dot(d,d));
    if(len<.001f){ball(a,p,radius,kind,color);return;}
    b.y=unit(tangent(a,d));b.x=unit(cross(b.y,F(b.y.z)<.96f?v(0,0,1):v(0,1,0)));
    b.z=cross(b.x,b.y);
    ell(b,v(0,0,0),v(radius,.5f*len+ext,radius),kind,color);
}
static void cord(Space a,V p,V q,V r,V s,float w,int count,int kind,U32 color){
    V b=p;
    for(int i=1;i<=count;i++){
        V n=bezier(p,q,r,s,(float)i/count);
        bone(a,b,n,w,.74f*w,kind,color);b=n;
    }
}
/* Fine tapered strokes bound to the local coordinate frame. */
static void hair(V a,V end,float width,U32 col){
    V d=sub(end,a);
    int steps=1+(int)(high(F(d.x),F(d.y))*zoom*1.25f);
    float step=1.f/steps,rad=width*zoom;
    for(int i=0;i<=steps;i++){
        float t=i*step;
        float x=originX+(a.x+d.x*t)*zoom,y=ground-(a.y+d.y*t)*zoom,z=a.z+d.z*t;
        float w=high(.47f,rad*(1-.95f*t));
        int r=(int)(w+.48f);
        for(int j=(int)y-r;j<=(int)y+r;j++)for(int k=(int)x-r;k<=(int)x+r;k++){
            if((unsigned)k>=(unsigned)N||(unsigned)j>=(unsigned)N)continue;
            if(r&&sq(k+.5f-x)+sq(j+.5f-y)>w*w)continue;
            int idx=j*N+k;
            if(z>Z[idx]){
                /* Let the fine tips fade into the coat or the light outer rim. */
                if(width>=.60f){
                    V under=Z[idx]>-400?rgb(albedo[idx]):rgb(col);
                    albedo[idx]=pixel(blend(under,rgb(col),.91f-.38f*t));
                }else {
                    V under=Z[idx]>-400?rgb(albedo[idx]):v(249,240,229);
                    albedo[idx]=pixel(blend(under,rgb(col),sat(width*1.63f)));
                }
                Z[idx]=z;
            }
        }
    }
}
static float noise(U32 *seed){
    *seed=*seed*1664525u+1013904223u;
    return (float)(*seed>>8)*(1.f/16777216.f);
}
/* Low-discrepancy follicles. Comb away from muzzle, over cheek and down the
   ruff. Split a few locks at the silhouette to break up the outline. */
static JOB void groom(Space b,V o,V size,int count,int kind,U32 color,float length){
    U32 seed=(U32)count;
    V tint=rgb(color);
    float ax=1,az=0;
    for(int j=0;j<count;j++){
        float tmp=ax*(-.73736888f)-az*.67549029f;
        az=az*(-.73736888f)+ax*.67549029f;ax=tmp;
        float y=2*(j+.5f)/count-1,r=root(1-y*y);
        V n=v(ax*r,y,az*r);
        float h=noise(&seed),bunch=noise(&seed),shade=noise(&seed);
        V normal=tangent(b,n);
        if(normal.z<-.21f)continue;
        float x=F(n.x),len=length*(.35f+.68f*h);
        V slope=v(n.x*.41f,-.78f,n.z*.24f-.42f);
        if(kind==FACE){
            if(n.z>.40f&&x<.651f&&y<.32f&&y>-.65f)continue;
            float cheek=ss(.53f,.81f,x)*ss(.34f,-.08f,y);
            len*=.70f+.36f*cheek+.15f*sn(y*29+3*n.z)+.31f*sat(y);
            slope=v(n.x*.69f,.43f*y-.58f*x+.15f*sn(29*y+3*n.z),-.35f-.91f*sat(y));
        }else len*=.49f+.65f*skin.ruff;
        V rootPos=pos(b,add(o,v(size.x*n.x/(kind==FACE?1+.119f*n.y:1),size.y*n.y,size.z*n.z)));
        V dir=add(slope,add(mul(n,.5f),v((h-.5f)*.38f,(bunch-.5f)*.47f,(shade-.5f)*.42f)));
        V tip=add(rootPos,mul(tangent(b,dir),len));
        V pigment=material(kind,normal,n,tint,rootPos.y);
        V c=mul(pigment,.914f+shade*.185f);
        V start=sub(rootPos,mul(normal,.28f));
        hair(start,tip,.65f+.28f*bunch,pixel(c));
        if(normal.z<.34f&&len>2.4f){
            V fly=add(tip,v((shade-.5f)*3,(bunch-.5f)*2,(h-.5f)*2));
            hair(start,fly,.60f,pixel(mul(c,1.066f)));
        }
    }
}
static float occ(int idx,float z,float range){
    float h=Z[idx]-z;
    return sat(h/range-.15f)*sat((48-h)*.045f);
}
static U32 sample(int x,int y,float lift){
    int i=y*N+x;float z=Z[i];
    if(z<-400){
        if(x>=skirt&&x<N-skirt&&y>=skirt&&y<N-skirt){
            int r=skirt,b=r*N,d=(r*7+4)/10,e=d*N;
            if(solid[i-r]|solid[i+r]|solid[i-b]|solid[i+b]|
               solid[i-d-e]|solid[i+d-e]|solid[i-d+e]|solid[i+d+e])
               return 0xdcdad8d4u;
        }
        if(ground<.65f*N||F(ground-y)>zoom*57)return 0;
        float u=(x-originX)*invZoom,v=(ground-y)*invZoom;
        float local=u*bearingZ+v*bearingX*invTilt;
        float depth=u*bearingX-v*bearingZ*invTilt;
        float s=sat(1-sq(local/54)-sq((depth-1)/(66+20*spread)));
        float s2=sat(1-sq(local/34)-sq((depth-1)/(46+11*spread)));
        float shadow=(s*s*47+s2*s2*42)*(1-lift*.82f);
        for(int j=0;j<contactCount;j++){
            V pt=contacts[j];
            float sx=j<3?footX:1.f/18,sy=j<3?footY:1.f/8;
            float foot=sat(1-sq((u-pt.x)*sx)-sq((v-pt.y)*sy));
            shadow+=foot*foot*pt.z;
        }
        int a=(int)low(shadow,125);
        return (U32)a<<24|(U32)(a/5)<<16|(U32)(a/8)<<8|(U32)(a/5);
    }
    int r=nearest(3.7f*zoom),r2=nearest(6.8f*zoom);
    float shade=0;
    if(x>=r2&&x<N-r2&&y>=r2&&y<N-r2){
        float t=occ(i-r,z,6)+occ(i+r,z,6)+occ(i-r*N,z,6)+occ(i+r*N,z,6);
        t+=.62f*(occ(i-r2*N-r2,z,12)+occ(i-r2*N+r2,z,12)+occ(i+r2*N-r2,z,12)+occ(i+r2*N+r2,z,12));
        shade=.053f*t;
    }
    if(x>0&&x+1<N&&y>0&&y+1<N&&
        (Z[i-1]<-400||Z[i+1]<-400||Z[i+N]<-400||Z[i-N]<-400))shade+=.040f;
    V c=rgb(albedo[i]);return 0xff000000u|pixel(v(c.x*(1-.77f*shade),c.y*(1-shade),c.z*(1-.91f*shade)));
}
static void resolve(Surface out,int aa,float lift){
    footX=1/(18+groundRoll*25);footY=1/(8+groundRoll*10);
    for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++){
        U32 c;
        if(aa==1)c=sample(x,y,lift);
        else{
            U32 rb=0,ag=0;
            for(int i=0;i<aa;i++)for(int j=0;j<aa;j++){
                U32 q=sample(x*aa+i,y*aa+j,lift);
                rb+=q&0xff00ff;ag+=(q>>8)&0xff00ff;
            }
            c=(((rb+0x20002)>>2)&0xff00ff)|(((ag+0x20002)<<6)&0xff00ff00);
        }
        out.bits[y*out.w+x]=c;
    }
}
