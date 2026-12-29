// A continuous stroke projected along a world-space curve. Its width is in
// metres. Keep the sub-pixel tip stable by transferring coverage into radiance.
template<class Point,class Pressure>
void brushTrace(int count,Point at,float width,V color,float root,float end,Pressure pressure){
    if(width<=.00001f||dot(color,color)<.00001f)return;
    V p=at(0.f),previous=p,axis=u.right;
    for(int j=0;j<=count;++j){
        const float h=float(j)/count;
        const V next=j<count?at(float(j+1)/count):p;
        V side=unit(cross(next-previous,unit(p-u.eye)));
        if(dot(side,side)<.5f)side=axis;
        axis=dot(side,axis)<0?-side:side;
        const float f=lerp(lerp(root,end,h),1.f,std::max(0.f,sinf(h*pi)));
        const float pixel=fxPixel(p);
        const float painted=width*f*pressure(h);
        const float size=std::max(1.43f*pixel,painted);
        V w=axis*size,c=color*(sat(painted/size)*(.36f+.64f*f));
        const int row=int(fx.v.size());
        fx.v.push_back({p-w,{-1,0,0},c});
        fx.v.push_back({p+w,{1,0,0},c});
        if(j)joinRows(fx,row-2,row,1);
        previous=p;p=next;
    }
}
template<class Point>
void lightTrace(int count,Point at,float width,V color,float root=0.f,float end=0.f){
    brushTrace(count,at,width,color,root,end,[](float){return 1.f;});
}
// Irregular veins move continuously, with two forks locked to the same bends.
// Keeping the knot seed fixed is important during the stop on contact.
void lightning(V a,V b,float width,V tint,float phase,int seed){
    const V d=b-a,x=ortho(unit(d)),y=cross(unit(d),x);
    const float reach=len(d);
    if(reach<.018f||dot(tint,tint)<.0005f)return;
    auto knot=[&](float h){
        const int k=seed*163+int(h*14+.5f);
        const float v=phase+h*14;
        return a+d*h+(x*(rnd(k)-.5f+.31f*sinf(v))+y*(rnd(k+88)-.5f+.24f*cosf(v*.61f)))
                        *(reach*.167f*sinf(pi*h));
    };
    lightTrace(14,knot,width,tint,.64f);
    for(int i:{4,9}){
        V p=knot(i/14.f);
        V drift=(x*(i==4?.195f:-.135f)+y*(rnd(i+seed)-.5f)*.38f)*reach+d*.27f;
        lightTrace(6,[&](float h){
            float j=rnd(int(h*6+.5f)+seed*31+i);
            return p+drift*h+(x*(j-.5f)+y*(.37f*sinf(phase+h*8)))*(.112f*reach*sinf(pi*h));
        },width*.62f,tint*.72f,.81f);
    }
}
// A suspended spear of hot plasma. A perturbed double flame hugs the point.
void spearFlame(V a,V b,V across,float radius,float phase,float force){
    if(force<.025f||radius<.001f)return;
    const V d=unit(b-a),x=unit(across-d*dot(d,across)),y=cross(d,x);
    for(int j:{-1,1}){
        auto at=[&](float h){
            float theta=j*2.15f+phase+t*6.f-4.f*h;
            return mix(a,b,h)+(x*cosf(theta)+y*sinf(theta))*(radius*(1.f-h)*(.64f+.31f*sinf(7*h+phase)));
        };
        fringe(13,at,[&](float h){return (x+y*.52f)*(radius*(1.71f-1.42f*h));},cinnabar*(force*1.95f));
        lightTrace(13,at,.13f*radius,cinnabar*(2.9f*force),0,.41f);
    }
    lightTrace(8,[&](float h){return mix(a,b,h);},.31f*radius,porcelain*(3.25f*force),0,.19f);
    spot(b,radius*1.28f,cinnabar*(force*.95f));
}
// The outside strokes describe the danger boundary. The inner strokes peel
// away in the direction of spin, leaving room to read the fighter through it.
void seal(V p,V n,float radius,V color,float power,float spin,int teeth=16,bool sky=false){
    if(power<.022f||radius<.028f)return;
    n=unit(n);
    const V x=ortho(n),y=cross(n,x);
    const bool enemy=color.y<.18f*color.x;
    const V heat=mix(color,enemy?porcelain:color.z>color.x?frost:hotPearl,.41f);
    const float px=fxPixel(p);
    const int count=std::clamp(teeth/4,3,6);
    const int segments=radius>px*83.f?22:12;
    const float edge=std::clamp(px*2.06f,.005f*radius,.022f*radius);
    for(int i=0;i<count;++i){
        const float seed=rnd(243+i*51),arc=tau/count;
        const float start=i*arc+spin*(sky?.33f:.71f);
        auto at=[&](float h){
            float a=start+h*arc*1.08f;
            float r=.997f-.084f*sq(1-h)+.013f*sinf(a*6-spin);
            if(sky)r+=.063f*sinf(3.f*a+spin)+.045f*sinf(5.f*h+seed*3.f);
            return p+((x*cosf(a)+y*sinf(a))*r+n*(.037f*sinf(a*3+spin)))*radius;
        };
        auto curl=[&](float h){
            float a=start+(.47f+.58f*h)*arc;
            float r=.962f+(.051f+.19f*seed)*sinf(h*3.97f);
            return p+((x*cosf(a)+y*sinf(a))*r+n*(h*h*(.13f+.19f*seed)))*radius;
        };
        fringe(segments,at,[&](float h){
            return (unit(at(h)-p)+n*.53f)*(radius*(.07f+.134f*sinf(pi*h)));
        },color*(power*1.32f));
        lightTrace(segments,at,edge,heat*(power*2.23f),.15f,.23f);
        lightTrace(segments,curl,edge*.67f,color*(power*1.64f));
        for(int j=0;j<3;++j){
            float h=fmodf(seed+.33f*j+t*.72f,1.f);
            V q=curl(h),out=unit(q-p);
            mote(q+out*(radius*h*.144f),cross(n,out)+n*.32f,radius*.101f,edge*1.26f,
                 heat*(power*2.9f*sinf(pi*h)));
        }
    }
}
void stream(V from,V to,V color,float width,int count,float power,float bend=0.f){
    if(power<.005f||len(from-to)<.01f)return;
    const V d=unit(to-from),x=ortho(d),y=cross(d,x);
    const bool enemy=color.y<.18f*color.x;
    const float px=fxPixel(mix(from,to,.5f));
    const float core=std::clamp(2.26f*px,width*.108f,width*.31f);
    V normal=unit(cross(u.forward,d));
    if(len(normal)<.51f)normal=x;
    const int total=std::clamp((count+1)/2,3,6);
    for(int j=0;j<total;++j){
        const float seed=rnd(87*j+13),start=j==0?0:seed*.26f,off=t*3.f+j*2.399f;
        auto at=[&](float h){
            float a=off+2.9f*h+1.17f*sinf(4*h+seed*3.f+t*2.f);
            float s=lerp(start,1.f,h);
            V q=mix(from,to,s)+Y*(bend*sinf(s*pi));
            return q+(x*cosf(a)+y*sinf(a))*(width*(.51f+seed)*sinf(s*pi)*(j?.97f:.09f));
        };
        if(j<2){
            float span=std::min(width*(j?.71f:1.75f),41.f*px);
            fringe(16,at,[&](float h){return normal*(span*(.21f+.79f*sinf(pi*h)));},
                   color*(power*(j?.81f:1.97f)));
        }
        const V hot=j?color:mix(color,enemy?porcelain:hotPearl,.63f);
        lightTrace(16,at,core*(j?.41f+.16f*seed:1.f),hot*(power*(j?1.14f:2.68f)),0.f,j?.05f:.64f);
        float phase=fmodf(seed+t*1.63f,1.f);
        mote(at(phase),d,width*.62f,width*.117f,color*power*(3.f*sinf(pi*phase)));
    }
}
