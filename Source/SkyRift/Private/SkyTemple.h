// Included by SkyTemple.inl inside Stage. The shrine is in Y-up metres.
// All materials are linear RGB. Wood, masonry, glazed tile and inlay share a single draw.
struct TempleArt {
    struct Finish {
        V rgb;
        float metal,rough,glow;
        constexpr Finish(V color,float alloy=0,float grain=.76f,float light=0)
            :rgb(color),metal(alloy),rough(grain),glow(light){}
        constexpr Finish(float r,float g,float b):Finish(V{r,g,b}){}
        Finish operator*(float f)const{return {rgb*f,metal,rough,glow};}
    };
    struct Lantern {V p;float scale;};
    struct Pennant {V pole,x;float w,h;int type;};
    struct Cascade {V lip,side;float width,height;};
    struct World {
        std::vector<Lantern> lights;
        std::vector<Pennant> silk;
        std::vector<Cascade> falls;
    };
    Mesh& m;
    World& scene;
    uint32_t seq=14365;
    TempleArt(Mesh& dst,World& stage):m(dst),scene(stage){}
    float rand01(){return rnd(++seq);}
    float range(float lo,float hi){return lerp(lo,hi,rand01());}
    static float fract(float a){return a-floorf(a);}
    static float hashGrid(int a,int b){
        return rnd(uint32_t(a)*0x792bc6adu+uint32_t(b)*0x34a6dcb1u);
    }
    static float noise(float x,float y){
        int i=int(floorf(x)),j=int(floorf(y));
        float a=sstep(0,1,x-i),b=sstep(0,1,y-j);
        return lerp(lerp(hashGrid(i,j),hashGrid(i+1,j),a),lerp(hashGrid(i,j+1),hashGrid(i+1,j+1),a),b);
    }
    static float fBm(float x,float y){
        return .54f*noise(x,y)+.27f*noise(1.7f*x-y,1.7f*y+x)+.13f*noise(4.4f*y,4.4f*x)+.06f*noise(x*10,y*10);
    }
    static V cubic(V a,V b,V c,V d,float s){
        float f=1-s;
        return a*(f*f*f)+b*(3*f*f*s)+c*(3*f*s*s)+d*(s*s*s);
    }
    static V polar(float a,float radius,float height=0){return pair(a)*radius+Y*height;}
    static Finish bronze(){return {{.57f,.315f,.098f},.79f,.46f};}
    static Finish brass(){return {{.88f,.525f,.164f},.73f,.32f};}
    static Finish iron(){return {{.046f,.059f,.068f},.48f,.64f};}
    static Finish red(){return {{.268f,.038f,.025f},.12f,.58f};}
    static Finish timber(){return {{.075f,.024f,.018f},.042f,.77f};}
    static Finish tile(){return {{.034f,.101f,.116f},.18f,.39f};}
    static Finish jade(){return {{.052f,.22f,.196f},.22f,.44f};}
    static Finish ivoryStone(){return {{.44f,.415f,.346f},.035f,.75f};}
    static Finish slate(){return {{.129f,.167f,.20f},.062f,.69f};}
    static Finish granite(){return {{.245f,.265f,.267f},.04f,.78f};}
    static Finish mortar(){return {{.051f,.071f,.098f},.03f,.89f};}
    static Finish ember(){return {{1.f,.214f,.026f},0,.53f,2.73f};}
    static Vert point(V p,V n,Finish s,float factor=1){
        return {p,n,s.rgb*factor,s.metal,s.rough,s.glow};
    }
    void tri(V a,V b,V c,V facing,Finish s,float wa=1,float wb=1,float wc=1){
        V n=unit(cross(b-a,c-a));if(dot(n,facing)<0)n=-n;
        if(dot(n,n)<.6f)return;
        if(dot(n,n)<.999f)n=unit(n);
        int k=int(m.v.size());
        m.v.push_back(point(a,n,s,wa));m.v.push_back(point(b,n,s,wb));m.v.push_back(point(c,n,s,wc));
        m.tri(k,k+1,k+2);
    }
    void face(V a,V b,V c,V d,V facing,Finish s,float wa=1,float wb=1,float wc=1,float wd=1){
        V n=unit(cross(c-a,d-b));if(dot(n,facing)<0)n=-n;
        if(dot(n,n)<.6f)return;
        if(dot(n,n)<.999f)n=unit(n);
        m.quad(point(a,n,s,wa),point(b,n,s,wb),point(c,n,s,wc),point(d,n,s,wd));
    }
    void cuboid(V p,V ex,V ey,V ez,Finish s,bool lid=true){
        auto panel=[&](V a,V b,V c,float w){
            face(p+a-b-c,p+a+b-c,p+a+b+c,p+a-b+c,a,s*w,.83f,.83f,1,1);
        };
        panel(ex,ez,ey,1);panel(-ex,ez,ey,.96f);
        panel(ez,ex,ey,1);panel(-ez,ex,ey,.94f);
        if(lid){panel(ey,ex,ez,1.08f);panel(-ey,ex,ez,.68f);}
    }
    void box(V p,V size,Finish s,float a=0,bool lid=true){
        cuboid(p,pair(a)*(.5f*size.x),Y*(.5f*size.y),pair(a+pi*.5f)*(.5f*size.z),s,lid);
    }
    void spar(V from,V to,float radius,float other,Finish mat,int sides=6,bool caps=false){
        V axis=unit(to-from);
        if(dot(axis,axis)<.5f)return;
        V e=unit(cross(axis,fabsf(axis.y)<.98f?Y:Z)),f=cross(axis,e);
        V last=e;
        for(int i=1;i<=sides;++i){
            float phi=tau*i/sides;
            V next=e*cosf(phi)+f*sinf(phi);
            V a=from+last*radius,b=from+next*radius,c=to+next*other,d=to+last*other;
            if(other<.00001f)tri(a,b,to,next+last,mat,.84f,.84f,1.06f);
            else face(a,b,c,d,next+last,mat,.82f,.82f,1,1);
            if(caps&&other>0)tri(c,d,to,axis,mat);
            if(caps&&radius>0)tri(a,b,from,-axis,mat*.71f);
            last=next;
        }
    }
    void beam(V from,V to,float w,float h,Finish mat,bool caps=true){
        V axis=to-from;
        V ex=unit(cross(axis,fabsf(unit(axis).y)>.98f?Z:Y));
        V ey=unit(cross(ex,axis));
        cuboid((from+to)*.5f,ex*(.5f*w),axis*.5f,ey*(.5f*h),mat,caps);
    }
    void disc(V center,V x,V y,float r,float R,Finish mat,int sections=64,float a0=0,float span=tau){
        V n=unit(cross(x,y));
        for(int i=0;i<sections;++i){
            float a=a0+span*i/sections,b=a0+span*(i+1)/sections;
            V A=x*cosf(a)+y*sinf(a),B=x*cosf(b)+y*sinf(b);
            if(r>0)face(center+A*r,center+B*r,center+B*R,center+A*R,n,mat);
            else tri(center,center+B*R,center+A*R,n,mat);
        }
    }
    // A fluted frustum for lamps, carved collars, bell crowns and lotus plinths.
    void drum(V center,float lowR,float highR,float height,Finish mat,int n=12,bool top=false,float start=0){
        for(int i=0;i<n;++i){
            float a=start+tau*i/n,b=start+tau*(i+1)/n;
            V A=pair(a),B=pair(b);
            V v0=center+A*lowR,v1=center+B*lowR;
            V v2=center+B*highR+Y*height,v3=center+A*highR+Y*height;
            if(highR>.00001f)face(v0,v1,v2,v3,A+B,mat,.74f,.74f,1.02f,1.02f);
            else tri(v0,v1,v2,A+B,mat,.76f,.76f,1.08f);
            if(top&&highR>.00001f)tri(v2,v3,center+Y*height,Y,mat*1.1f);
        }
    }
    void orb(V p,V radii,Finish mat,int n=8,int levels=5){
        int offset=int(m.v.size());
        for(int j=0;j<=levels;++j){
            float h=pi*j/levels;
            for(int i=0;i<n;++i){
                float a=tau*i/n;
                V q=pair(a)*sinf(h)+Y*cosf(h);
                m.v.push_back(point(p+q*radii,unit({q.x/radii.x,q.y/radii.y,q.z/radii.z}),mat,.86f+.16f*q.y));
            }
        }
        for(int j=0;j<levels;++j)for(int i=0;i<n;++i){
            int a=offset+j*n+i,b=offset+j*n+(i+1)%n;
            if(j>0)m.tri(a,b,a+n);
            if(j<levels-1)m.tri(b,b+n,a+n);
        }
    }
    // Piecewise-constant section density lets long carved borders share their vertices.
    template<class P, class R>
    void sweep(P path,R radius,V up,Finish mat,int segments,int sides=6){
        int begin=int(m.v.size());
        V ey=up;
        for(int i=0;i<=segments;++i){
            float s=float(i)/segments;
            V center=path(s),axis=unit(path(s+.001f)-path(s-.001f));
            V ex=unit(cross(axis,ey));
            if(len(ex)<.6f)ex=unit(cross(axis,fabsf(axis.x)>.98f?Z:X));
            ey=unit(cross(ex,axis));
            float r=std::max(.0001f,radius(s));
            for(int k=0;k<sides;++k){
                float a=tau*k/sides;
                V n=ex*cosf(a)+ey*sinf(a);
                m.v.push_back(point(center+n*r,n,mat,.91f+.10f*n.y));
                if(i){
                    int j=begin+i*sides+k,h=begin+i*sides+(k+1)%sides;
                    m.tri(j-sides,h-sides,j);m.tri(j,h-sides,h);
                }
            }
        }
    }
    // Flat engraved band in the floor; nodes follow the motion of the brush.
    template<class P, class R>
    void stroke(P path,R width,Finish mat,int segments){
        int k=int(m.v.size());
        for(int i=0;i<=segments;++i){
            float s=float(i)/segments;
            V center=path(s),dx=unit(cross(path(s+.002f)-path(s-.002f),Y))*width(s);
            m.v.push_back(point(center-dx,Y,mat));m.v.push_back(point(center+dx,Y,mat));
            if(i){m.tri(k,k+1,k+2);m.tri(k+1,k+2,k+3);k+=2;}
        }
    }
    void latticeArc(float radius,float width,float y,Finish mat,int n=256,float from=0,float span=tau){
        disc(Y*y,X,-Z,radius-width*.5f,radius+width*.5f,mat,n,-from-span,span);
    }
    void lineInlay(V start,V end,float width,Finish mat,float depth=0){
        V side=unit(cross(end-start,Y))*(width*.5f),off=Y*depth;
        face(start-side+off,start+side+off,end+side+off,end-side+off,Y,mat);
    }
    void pad(){
        // A 39 m wide ceremonial court. The playable inside is flat to within 4 mm.
        constexpr int edges=384;
        drum(Y*(-.52f),19.67f,19.53f,.485f,mortar(),edges,true);
        const float stops[]={.56f,1.73f,2.48f,3.8f,5.24f,5.78f,6.12f,7.36f,8.64f,9.97f,11.31f,11.93f,12.36f,13.68f,14.23f,15.51f,16.87f,18.05f,19.5f};
        const int counts[]={12,16,16,24,24,32,32,32,48,48,64,64,64,64,64,96,96,96};
        disc({},X,-Z,0,.574f,slate()*.62f,48);
        for(int j=0;j<18;++j){
            int n=counts[j],segments=edges/n;
            float outer=stops[j+1],inner=stops[j];
            bool dark=j==1||j==4||j==5||j==10||j==12||j==16;
            Finish stoneColor=dark?slate()*.67f:Finish({.121f,.149f,.167f},.09f,.60f);
            if(j==11||j==13)stoneColor=Finish({.16f,.217f,.212f},.12f,.43f);
            if(j==17)stoneColor=granite()*.79f;
            for(int i=0;i<n;++i){
                float a=tau*(i+(j%2?.5f:0.f))/n;
                float b=a+tau/n,chisel=range(.012f,.021f);
                float y=range(-.0038f,.0002f);
                Finish slab=stoneColor*range(.86f,1.094f);
                int start=int(m.v.size());
                for(int l=0;l<=segments;++l){
                    float f=float(l)/segments;
                    for(int e=0;e<2;++e){
                        float radius=e?outer-chisel:inner+chisel;
                        V p=polar(lerp(a+chisel/radius,b-chisel/radius,f),radius,y);
                        float cloud=fBm(p.x*.62f+p.z*.22f,p.z*1.03f);
                        float tone=.71f+.43f*cloud+range(-.055f,.055f);
                        if(l==0||l==segments)tone*=.88f;
                        V normal=unit({range(-.017f,.017f),1,range(-.017f,.017f)});
                        m.v.push_back(point(p,normal,slab,tone));
                    }
                }
                for(int l=0;l<segments;++l){
                    int k=start+l*2;
                    m.tri(k,k+1,k+3);m.tri(k,k+2,k+3);
                    for(int e=0;e<2;++e){
                        V p=m.v[k+e].p,q=m.v[k+e+2].p;
                        V dx=unit(p+q)*(e?chisel*.91f:-chisel*.91f)-Y*.018f;
                        face(p,q,q+dx,p+dx,Y,slab*(e?.77f:1.04f),1,1,.31f,.31f);
                    }
                }
                for(int k:{start,start+segments*2}){
                    V p=m.v[k].p,q=m.v[k+1].p;
                    V dx=unit(cross(Y,p+q))*(k==start?chisel:-chisel)-Y*.022f;
                    face(p,q,q+dx,p+dx,Y,slab*.86f,1,1,.35f,.35f);
                }
            }
        }
        // Narrow brass rails outline the lotus and the four wind rose quadrants.
        for(float r:{.52f,1.78f,2.37f,5.3f,5.71f,6.02f,11.4f,11.82f,12.18f,13.81f,14.10f,16.94f,17.92f,19.31f}){
            latticeArc(r,.071f,.004f,mortar());
            latticeArc(r,.034f,.007f,bronze()*.85f);
        }
        for(int i=0;i<16;++i){
            float a=tau*i/16;
            V dir=pair(a),side=pair(a+pi*.5f);
            float reach=(i%2?4.44f:5.11f);
            for(float hand:{-1.f,1.f}){
                V sign=side*hand;
                auto petal=[&](float f){
                    return cubic(dir*2.35f,dir*2.96f+sign*.94f,dir*3.48f+sign*.32f,dir*reach,f)+Y*.011f;
                };
                stroke(petal,[](float s){return .057f*sinf(pi*(.19f+.75f*s));},mortar(),17);
                stroke([&](float s){return petal(s)+Y*.002f;},
                       [](float s){return .027f*sinf(pi*(.21f+.72f*s));},bronze(),17);
                auto curl=[&](float f){
                    float phi=2.43f+f*7.7f;
                    return dir*4.73f+sign*.77f+(dir*cosf(phi)+sign*sinf(phi))*(.36f-.334f*f)+Y*.013f;
                };
                if(!(i%2))stroke(curl,[](float s){return .031f*(1.f-s*.79f);},bronze(),22);
                auto leaf=[&](float s){return dir*(.31f+s*1.24f)+sign*(sinf(s*pi)*.18f)+Y*.018f;};
                stroke(leaf,[](float s){return .027f*(1.16f-.46f*s);},brass(),9);
            }
            tri(dir*3.04f+Y*.018f+side*.155f,dir*3.04f+Y*.018f-side*.155f,dir*(reach-.22f)+Y*.018f,Y,jade());
            auto rune=[&](float phi,float distance){return polar(a+phi,distance,.011f);};
            lineInlay(rune(-.016f,5.98f),rune(0,6.58f),.041f,bronze());
            lineInlay(rune(.016f,5.98f),rune(0,6.58f),.041f,bronze());
            if(i%4==0){
                lineInlay(rune(0,6.51f),rune(0,10.94f),.034f,bronze());
                lineInlay(rune(-.011f,11.31f),rune(0,10.61f),.035f,bronze());
                lineInlay(rune(.011f,11.31f),rune(0,10.61f),.035f,bronze());
            }
        }
        for(int i=0;i<96;++i){
            float phi=tau*i/96;
            V dir=pair(phi),side=pair(phi+pi*.5f);
            float length=i%3?.14f:.29f;
            lineInlay(dir*11.52f,dir*(11.52f+length),i%3?.024f:.054f,bronze(),.011f);
            V p=dir*17.42f+Y*.011f;
            for(int e=0;e<2;++e){
                float sign=e?1.f:-1.f;
                V a=p+dir*(.26f*sign)-side*.56f;
                V b=p+dir*(.26f*sign)+side*.37f;
                V c=p+dir*(-.068f*sign)+side*.37f;
                V d=p+dir*(-.068f*sign)+side*.1f;
                lineInlay(a,b,.055f,bronze());lineInlay(b,c,.055f,bronze());lineInlay(c,d,.055f,bronze());
                side=-side;
            }
        }
        // Old impacts, with dark splintered cuts and a thin exposed stone edge.
        for(int i=0;i<29;++i){
            V p=polar(range(0,tau),range(3.1f,18.6f),.016f);
            float a=atan2f(-p.z,-p.x)+range(-1.3f,1.3f);
            float width=range(.008f,.034f);
            for(int j=0;j<14;++j){
                V q=p+pair(a+range(-.39f,.39f))*range(.048f,.27f);
                lineInlay(p,q,width,mortar()*.64f);
                V offset=pair(a+1.57f)*width*.61f;
                lineInlay(p+offset,q+offset,width*.25f,ivoryStone()*.87f);
                if(j%5==1)lineInlay(p,p+pair(a+.62f)*.21f,width*.56f,mortar());
                width*=.92f;p=q;
            }
        }
    }
    // Red silk lamps. The brass hoops support the paper ribs and the hanging tassel.
    void lamp(V hook,float s,bool close){
        V p=hook-Y*(s*.76f);
        spar(hook,p+Y*(.37f*s),.024f*s,.023f*s,iron(),4);
        if(close){
            drum(p-Y*(.46f*s),s*.17f,s*.27f,s*.12f,bronze(),8);
            drum(p+Y*(.34f*s),s*.27f,s*.17f,s*.13f,bronze(),8,true);
            orb(p,V{.282f,.385f,.282f}*s,ember()*.76f,9,5);
            for(int i=0;i<5;++i){
                float a=tau*i/5;
                spar(p-Y*(.41f*s),p+(pair(a)*.053f-Y*.87f)*s,.032f*s,.009f*s,red()*2,3);
            }
            drum(p-Y*(.62f*s),.051f*s,.055f*s,.06f*s,brass(),6);
        } else {
            drum(p-Y*(.34f*s),s*.235f,s*.235f,s*.68f,ember(),6,true);
        }
        scene.lights.push_back({p,s});
    }

    // Hip roofs are generated patch by patch. Tile seams follow the narrowing of the ridge,
    // the outer layer of timber and the underside meet at the swept corners.
    void roof(V base,float w,float d,float height,float a,int detail){
        V axis=pair(a),side=pair(a+pi*.5f);
        float ridge=.5f*(w-d);
        float lift=std::min(d*.111f,height*.62f);
        float lip=std::clamp(height*.096f,.12f,.46f);
        V summit=base+Y*height;
        auto at=[&](int direction,float h,float f){
            float tail=1-f;
            V out=(direction&1?axis:side)*(direction>=2?-1.f:1.f);
            V tangent=(direction&1?side:axis);
            float extent=d*.5f*tail;
            V p=base+out*(extent+(direction&1?ridge:0.f))
                    +tangent*(h*(extent+(direction&1?0.f:ridge)));
            p+=Y*(height*f*(.24f+.76f*f)+lift*sq(sq(h))*tail*(.47f+.53f*tail));
            return p;
        };
        for(int k=0;k<4;++k){
            float span=k%2?d:w;
            V out=(k%2?axis:side)*(k>=2?-1.f:1.f);
            V tangent=k%2?side:axis;
            int width=detail==2?std::max(16,int(span/.31f)):detail?std::max(12,int(span/.59f)):9;
            int depth=detail==2?8:detail?5:3;
            V edge=at(k,-1,0),tip=edge-Y*lip;
            for(int n=0;n<width;++n){
                float u0=2.f*n/width-1,u1=2.f*(n+1)/width-1;
                float tint=range(.86f,1.08f)*((n&1)?1.05f:.86f);
                V lastA=at(k,u0,0),lastB=at(k,u1,0);
                for(int l=1;l<=depth;++l){
                    float f=float(l)/depth;
                    V nextA=at(k,u0,f),nextB=at(k,u1,f);
                    Finish pan=tile()*(tint*range(.87f,1.07f));
                    face(lastA,lastB,nextB,nextA,Y,pan,1,1,.76f,.76f);
                    if(detail==2&&l<=depth-1){
                        V mid=out*.037f+Y*.037f;
                        V half=tangent*(.048f*(1.f-f*.75f));
                        face(lastA-half,nextA-half,nextA+mid,lastA+mid,Y,tile()*1.34f,.78f,.7f,1.12f,1.18f);
                        face(lastA+mid,nextA+mid,nextA+half,lastA+half,Y,tile()*1.06f,1.13f,1.08f,.75f,.76f);
                    }
                    lastA=nextA;lastB=nextB;
                }
                V A=at(k,u0,0),B=at(k,u1,0);
                face(A,B,B-Y*lip,A-Y*lip,out,timber()*.94f);
                face(A-Y*lip,B-Y*lip,at(k,u1,.47f)-Y*(lip+.25f),at(k,u0,.47f)-Y*(lip+.25f),-Y,timber()*.59f);
                face(A+Y*.054f+out*.019f,B+Y*.054f+out*.019f,
                        B-Y*.062f+out*.019f,A-Y*.062f+out*.019f,out,bronze()*1.12f);
                if(detail>0){
                    V lower=out*.026f-Y*(lip*.84f);
                    face(A+lower,B+lower,B+lower+Y*.05f,A+lower+Y*.05f,out,jade()*.87f);
                    if(detail==2){
                        V cap=mix(A,B,.5f)+out*.062f-Y*.02f;
                        disc(cap,tangent,Y,0,.076f,brass(),7);
                        beam(mix(A,B,.5f)-Y*lip,at(k,(u0+u1)*.5f,.28f)-Y*(lip+.41f),
                             .12f,.13f,timber()*1.42f,false);
                    }
                }
            }
            // One raised hip per corner and an upturned carved finial at the eave.
            float boundary=(k==0||k==3)?1.f:-1.f;
            edge=at(k,boundary,0);
            V diagonal=unit(out+tangent*boundary);
            auto rib=[&](float f){return at(k,boundary,f)+Y*(lip*.48f);};
            sweep(rib,[&](float){return lip*.62f;},Y,tile()*1.52f,depth+1,5);
            if(detail>0)sweep([&](float f){return rib(f)+Y*(lip*.58f);},
                                [&](float){return lip*.127f;},Y,brass(),depth+1,4);
            tip=edge+diagonal*(.36f*lift)+Y*(.49f*lift+.36f*lip);
            sweep([&](float f){return cubic(edge-diagonal*.38f,edge+diagonal*.22f,
                                                  tip-Y*(.45f*lift),tip,f);},
                       [&](float f){return lip*(.94f-.923f*f);},tangent,bronze(),detail?7:4,detail?6:4);
            if(detail>0){
                for(int j=0;j<(detail==2?5:2);++j){
                    float s=.075f+j*.059f;
                    V p=rib(s);
                    spar(p,p+Y*(.225f+.17f*lip)+diagonal*.105f,.105f,.025f,brass(),5);
                }
                lamp(edge-diagonal*(.33f*lift)-Y*(lip*.43f),detail==2?.93f:.74f,detail==2);
            }
        }
        if(ridge>.3f){
            box(summit+Y*(.21f*lip),{ridge*2+.37f,.79f*lip,lip*1.76f},tile()*1.32f,a);
            box(summit+Y*(.68f*lip),{ridge*2+.44f,.212f*lip,lip*1.72f},bronze(),a);
            for(float sign:{-1.f,1.f}){
                V end=summit+axis*(sign*ridge);
                sweep([&](float f){return end+axis*(sign*(.87f*f-.27f))+Y*(.17f+f*f*height*.25f);},
                      [&](float f){return lip*(.93f-.89f*f);},side,bronze(),6,5);
            }
        } else {
            float s=height*.38f;
            drum(summit,.45f*s,.27f*s,s*.35f,bronze(),8);
            for(int i=0;i<4;++i){
                drum(summit+Y*((.31f+i*.29f)*s),s*(.325f-i*.043f),s*.086f,s*.29f,brass(),8);
            }
            drum(summit+Y*(s*1.41f),s*.128f,0,s*.97f,bronze(),7);
            orb(summit+Y*(s*1.68f),{.17f*s,.17f*s,.17f*s},brass(),6,4);
        }
    }

    void hall(V base,float w,float d,float h,float a,int detail,bool palace){
        float rad=std::clamp(h*.063f,.145f,.49f);
        float ledge=std::clamp(h*.102f,.27f,.67f);
        V Xh=pair(a),Zh=pair(a+pi*.5f);
        box(base+Y*(ledge*.45f),{w+1.23f,ledge,d+1.23f},slate(),a);
        box(base+Y*(ledge*.88f),{w+1.07f,.173f,d+1.07f},ivoryStone()*.76f,a);
        box(base+Y*(h*.55f),{w-.4f,h*.89f,d-.4f},timber(),a);
        box(base+Y*(h*.93f),{w+1.18f,h*.184f,d+1.18f},red()*.66f,a);
        for(int k=0;k<4;++k){
            V n=(k%2?Xh:Zh)*(k>=2?-1.f:1.f);
            V x=k%2?Zh:Xh;
            float width=k%2?d:w;
            V center=base+n*((k%2?w:d)*.5f);
            int bays=std::max(2,int(roundf(width/(palace?3.7f:2.55f))));
            if(palace&&(bays%2==0))++bays;
            float step=width/bays;
            auto cut=[&](V p,float lenX,float lenY,float lenZ,Finish mat){
                cuboid(p,x*(lenX*.5f),Y*(lenY*.5f),n*(lenZ*.5f),mat);
            };
            for(int i=0;i<bays;++i){
                V p=center+x*(i*step-width*.5f);
                V middle=p+x*(.5f*step);
                bool doorway=palace&&k%2==0&&i==bays/2;
                float eh=h*.552f,ew=step*.75f;
                V pane=middle+Y*(.491f*h)-n*.145f;
                float lampLight=sq(rand01());
                if((i+k)%3!=0)lampLight*=.22f;
                Finish paper=doorway?red()*.69f:
                    Finish(mix({.089f,.042f,.025f},{.862f,.267f,.048f},.062f+.938f*lampLight),0,.76f,.41f+1.41f*lampLight);
                if(detail==0){
                    V q=pane+n*.11f;
                    face(q-x*(ew*.5f)-Y*(eh*.53f),q+x*(ew*.5f)-Y*(eh*.53f),
                         q+x*(ew*.5f)+Y*(eh*.53f),q-x*(ew*.5f)+Y*(eh*.53f),n,paper,.67f,.67f,1,1);
                    for(int j=-1;j<2;++j){
                        V mid=q+n*.034f+x*(ew*.244f*j);
                        face(mid-x*.047f-Y*(.53f*eh),mid+x*.047f-Y*(.53f*eh),
                             mid+x*.047f+Y*(.53f*eh),mid-x*.047f+Y*(.53f*eh),n,timber());
                    }
                    cut(p+n*.125f+Y*(h*.527f),rad*2.35f,h*.89f,rad*2.f,red());
                    cut(p+n*.134f+Y*(h*.827f),rad*3.01f,h*.11f,rad*2.1f,bronze());
                } else {
                    cut(pane,ew,eh,.158f,paper);
                    cut(pane+n*.17f-Y*(eh*.44f),ew,.094f,.11f,bronze());
                    cut(pane+n*.17f+Y*(eh*.44f),ew,.094f,.11f,bronze());
                    if(!doorway){
                        int slats=detail==2?9:5;
                        for(int j=1;j<slats;++j){
                            cut(pane+x*((float(j)/slats-.5f)*ew)+n*.16f,.064f,eh,.092f,timber()*.79f);
                        }
                        if(detail==2){
                            for(int j=-1;j<2;++j)cut(pane+n*.154f+Y*(eh*.266f*j),ew,.061f,.09f,timber()*.84f);
                        }
                    } else {
                        cut(pane+n*.165f,.071f,eh,.13f,bronze());
                        cut(middle+Y*(.18f*h),ew,h*.16f,.122f,red()*.53f);
                        for(int row=0;row<5;++row)for(int col=0;col<6;++col){
                            V brassStud=pane+n*.19f+x*((col-2.5f)*.157f*ew)+Y*((row-2)*.175f*eh);
                            disc(brassStud,x,Y,0,.058f,brass(),6);
                        }
                        disc(pane+n*.26f,x,Y,.29f,.42f,brass(),18);
                    }
                }
                if(detail==0)continue;
                drum(p,rad*1.03f,rad*.87f,h*.96f,red(),detail==2?10:6);
                drum(p,rad*1.64f,rad*1.22f,ledge*1.21f,granite(),8,true);
                for(float f:{.153f,.774f,.858f})
                    drum(p+Y*(h*f),rad*1.05f,rad*1.08f,h*.027f,bronze(),8);
                // Stepped dougong brackets with blue-green crosspieces and gilded tips.
                int tiers=detail==2?3:2;
                for(int l=0;l<tiers;++l){
                    V hub=p+Y*(h*(.80f+l*.069f))+n*(rad*(.61f+.49f*l));
                    cut(hub,rad*(2.85f+l*1.77f),h*.059f,rad*1.42f,l%2?red():jade()*.78f);
                    cut(hub+n*(rad*.66f),rad*1.03f,h*.064f,rad*(1.71f+.67f*l),bronze());
                }
            }
            if(detail>0){
                cut(center+Y*(h*.74f)+n*(rad*.22f),width,.124f,.126f,bronze());
                cut(center+Y*(h*.94f)+n*(rad*1.58f),width+.65f,h*.11f,rad*1.52f,timber());
                cut(center+Y*(h*.98f)+n*(rad*2.35f),width+.67f,.086f,rad*.24f,brass());
            }
        }
    }
    void tower(V p,float size,float a,int stages,int detail){
        float w=size;
        box(p-Y*.34f,{w+2.42f,.83f,w+2.42f},slate(),a);
        box(p+Y*.063f,{w+2.61f,.28f,w+2.61f},granite(),a);
        for(int k=0;k<stages;++k){
            float h=w*(k?.403f:.52f);
            int level=std::max(0,detail-((k>1&&detail==2)?1:0));
            hall(p,w,w,h,a,level,false);
            roof(p+Y*h,w*1.49f,w*1.49f,w*.33f,a,level);
            p+=Y*(h+w*.146f);
            w*=.872f;
        }
    }
    void palace(){
        V p={0,5.84f,-49.f};
        box(p-Y*3.48f,{41.f,6.84f,26.8f},slate()*.84f);
        box(p-Y*.62f,{41.67f,.53f,27.2f},ivoryStone()*.86f);
        box(p-Y*.32f,{41.14f,.72f,27.03f},granite());
        hall(p,29.3f,15.f,6.49f,0,2,true);
        roof(p+Y*6.54f,36.f,22.f,4.52f,0,2);
        hall(p+Y*8.15f,20.84f,9.1f,3.8f,0,2,true);
        roof(p+Y*11.87f,28.22f,16.3f,5.26f,0,2);
        // Suspended sun tablet at the central nave.
        V tablet=p+V{0,5.99f,8.48f};
        box(tablet,{5.31f,1.79f,.39f},bronze());
        box(tablet+Z*.25f,{5.08f,1.55f,.13f},tile()*.72f);
        for(int i=-1;i<=1;++i){
            V q=tablet+Z*.36f+X*(1.25f*i);
            disc(q,X,Y,.5f,.547f,brass(),24);
            for(int j=0;j<8;++j){
                V d=X*cosf(tau*j/8)+Y*sinf(tau*j/8);
                V b=cross(d,Z);
                tri(q+d*.41f,q+d*.12f+b*.087f,q+d*.12f-b*.087f,Z,brass());
            }
        }
        for(float side:{-1.f,1.f}){
            for(int j=0;j<4;++j)lamp(p+V{side*(3.74f+j*3.2f),5.95f,9.4f},1.42f,true);
            // The broad terrace meets two covered galleries.
            V wing=p+V{side*23.6f,-.89f,1.5f};
            hall(wing,13.f,8.3f,4.41f,0,1,false);
            roof(wing+Y*4.32f,17.1f,12.4f,3.68f,0,1);
        }
    }
    void balustrade(V p,V q,int count,float s,bool lampEnds=false){
        float a=atan2f(q.z-p.z,q.x-p.x);
        for(int i=0;i<=count;++i){
            V foot=mix(p,q,float(i)/count);
            Finish pale=granite()*range(.9f,1.05f);
            box(foot+Y*(.56f*s),V{.36f,1.13f,.36f}*s,pale,a);
            box(foot+Y*(.28f*s),V{.49f,.12f,.49f}*s,pale*1.18f,a);
            box(foot+Y*(1.16f*s),V{.454f,.17f,.454f}*s,ivoryStone()*.82f,a);
            drum(foot+Y*(1.24f*s),.206f*s,.071f*s,.246f*s,bronze(),6,false,a);
            if(lampEnds&&i%3==0)beacon(foot+Y*.86f,s*.67f);
            if(i<count){
                V to=mix(p,q,float(i+1)/count);
                beam(foot+Y*(.91f*s),to+Y*(.91f*s),.172f*s,.18f*s,pale*1.24f);
                beam(foot+Y*(.32f*s),to+Y*(.32f*s),.219f*s,.29f*s,pale*.84f);
                for(float f:{.32f,.5f,.68f}){
                    V bp=mix(foot,to,f)+Y*(.59f*s);
                    box(bp,V{.104f,.51f,.134f}*s,slate()*1.14f,a,false);
                }
            }
        }
    }
    void beacon(V p,float s){
        auto part=[&](float y,float R,float r,float h,Finish mat,int n=8){
            drum(p+Y*(y*s),R*s,r*s,h*s,mat,n,true,pi*.125f);
        };
        part(0,.605f,.51f,.27f,granite());
        part(.26f,.487f,.361f,.21f,iron());
        part(.46f,.33f,.247f,.69f,slate());
        part(1.09f,.285f,.41f,.112f,bronze());
        part(1.194f,.37f,.56f,.17f,granite());
        part(1.34f,.489f,.432f,.072f,timber());
        part(1.42f,.335f,.313f,.55f,ember(),6);
        for(int i=0;i<6;++i){
            V dx=pair(tau*i/6)*(.339f*s);
            spar(p+dx+Y*(1.396f*s),p+dx+Y*(2.f*s),.044f*s,.036f*s,bronze(),4);
        }
        part(1.986f,.57f,.593f,.094f,iron());
        part(2.07f,.59f,.245f,.178f,tile());
        part(2.24f,.25f,.121f,.113f,bronze());
        part(2.35f,.131f,.0f,.26f,brass());
        scene.lights.push_back({p+Y*(1.696f*s),s*.72f});
    }

    void pennon(V base,float h,V axis,bool broken){
        float r=.026f*h;
        V tip=base+Y*h;
        drum(base,r*2.7f,r*2.6f,h*.12f,slate(),8,true);
        drum(base+Y*(h*.11f),r*1.97f,r*1.64f,h*.12f,bronze(),8,true);
        spar(base,tip,r,r*.49f,timber(),9);
        for(float f:{.29f,.725f,.864f,.966f})
            drum(base+Y*(h*f),r*1.04f,r*.974f,r*.61f,brass(),9,true);
        spar(tip,tip+Y*(h*.103f),r*.911f,.0f,brass(),7);
        float w=h*.238f;
        V bar=tip-Y*(.098f*h);
        spar(bar-axis*w*.21f,bar+axis*w*1.15f,r*.54f,r*.44f,bronze(),7,true);
        scene.silk.push_back({bar+axis*w*.074f,axis,w*.971f,h*(broken?.46f:.611f),broken?1:0});
    }
    void stairs(){
        // Processional ramp flanked by side stairs; cold stone on the treads, warm inset brass.
        constexpr int count=34;
        float rise=5.84f/count,run=.5f;
        box({0,-1.69f,-27.72f},{19.8f,3.35f,18.55f},slate());
        for(int i=0;i<count;++i){
            float top=rise*(i+1),z=-19.12f-run*i;
            box({0,top*.5f-.031f,z},{19.74f,top+.06f,run+.009f},slate()*range(.78f,1.04f));
            box({0,top-.037f,z+.035f},{19.84f,.08f,run+.046f},granite()*range(.91f,1.18f));
            if(i%5==0)box({0,top-.08f,z+.313f},{19.57f,.023f,.019f},bronze()*.77f);
        }
        V low={0,.20f,-18.68f},high={0,6.09f,-35.92f};
        beam(low,high,3.32f,.269f,tile()*.79f);
        V along=unit(high-low),normal=unit(cross(X,along));
        for(int i:{1,6,10}){
            V medallion=mix(low,high,(float(i)+.51f)/12.f)+normal*.154f;
            disc(medallion,X,along,.673f,.707f,bronze(),44);
            disc(medallion,X,along,.571f,.605f,brass(),44);
            disc(medallion,X,along,0,.153f,jade(),16);
            disc(medallion,X,along,.154f,.211f,bronze(),16);
            for(int k=0;k<9;++k){
                float angle=tau*k/9;
                V d=X*cosf(angle)+along*sinf(angle),side=cross(normal,d);
                V root=medallion+d*.181f,tip=medallion+d*.537f;
                V mid=medallion+d*.316f;
                V spine=mid+normal*.072f;
                for(float s:{-1.f,1.f}){
                    V edge=mid+side*(.097f*s);
                    tri(root,edge,spine,normal,bronze());
                    tri(spine,edge,tip,normal,brass());
                }
            }
            for(float q:{-1.f,1.f}){
                V stem=medallion+X*(q*.711f);
                for(float f:{-1.f,1.f}){
                    V tip=stem+X*(q*.83f);
                    auto curl=[&](float a){
                        return cubic(stem,stem+along*(f*.52f),tip+along*(f*.83f),tip,a);
                    };
                    sweep(curl,[](float a){return .058f*(1.f-a*.81f);},normal,bronze(),13,6);
                }
            }
        }
        for(float sign:{-1.f,1.f}){
            for(float center:{1.73f,9.52f}){
                V shift=X*(sign*center);
                beam(low+shift,high+shift,.417f,.48f,granite());
                beam(low+shift+Y*.23f,high+shift+Y*.23f,.31f,.124f,ivoryStone()*.92f);
                beam(low+shift+Y*.29f,high+shift+Y*.29f,.052f,.04f,bronze());
                if(center>5)balustrade(low+shift+Y*.28f,high+shift+Y*.28f,8,1.24f,true);
            }
            for(int i=0;i<12;++i){
                if(i==1||i==6||i==10)continue;
                auto crest=[&](float f){
                    float phi=f*tau*1.147f;
                    V mid=mix(low,high,(float(i)+.51f)/12.f);
                    V left=X*sign;
                    return mid+Y*.202f+left*.81f+(left*cosf(phi)+unit(high-low)*sinf(phi))*(.69f-.61f*f);
                };
                sweep(crest,[](float s){return .064f*(1.f-s*.71f);},Y,bronze(),16,4);
            }
            for(int i=0;i<3;++i){
                float x=(11.33f+i*2.3f)*sign;
                V foot={x,-.3f,-22.81f-i*4.68f};
                box(foot+Y*(.82f+i*.79f),{4.26f,2.4f+i*1.7f,6.75f},slate());
                box(foot+Y*(1.93f+i*1.69f),{4.48f,.32f,6.97f},granite());
            }
            pennon({sign*11.41f,2.08f,-23.28f},8.64f,unit(V{sign,0,.24f}),sign<0);
            pennon({sign*17.64f,5.13f,-33.43f},8.79f,unit(V{sign,0,.24f}),false);
            pennon({sign*7.9f,5.92f,-38.67f},8.06f,unit(V{-sign,0,.14f}),false);
            V start={sign*10.4f,5.88f,-35.67f};
            balustrade(start,start+X*(sign*9.67f),5,.94f);
            balustrade(start+X*(sign*9.67f),{sign*20.07f,5.88f,-48.f},5,.94f);
        }
    }

    // Stone guardian curling around a pillar. Sparse gilding traces whiskers and antlers.
    void guardian(V foot,float mirror,float scale){
        auto object=[&](V q){return foot+V{q.x*mirror,q.y,q.z}*scale;};
        auto carved=Finish({.181f,.233f,.226f},.16f,.66f);
        for(int k=0;k<3;++k){
            float w=2.71f-.32f*k;
            box(object({0,.175f+k*.33f,0}),{w*scale,.34f*scale,w*scale},k==1?slate():granite());
        }
        drum(object({0,.98f,0}),.94f*scale,.57f*scale,.32f*scale,bronze(),10,true);
        drum(object({0,1.23f,0}),.56f*scale,.39f*scale,2.31f*scale,slate(),10,true);
        auto spine=[&](float f){
            float phi=.64f-tau*f*1.41f;
            float radius=.77f+.131f*cosf(f*5.2f);
            V q=polar(phi,radius,1.15f+3.46f*f);
            q.z+=1.02f*sstep(.84f,1.f,f);
            q.x+=.51f*sstep(.78f,1,f);
            return object(q);
        };
        auto thickness=[&](float f){
            return scale*(.073f+.326f*sstep(0,.58f,f)+.091f*sstep(.82f,1.f,f))*(1.f+.044f*sinf(f*115.f));
        };
        sweep(spine,thickness,Y,carved,62,10);
        for(int i=0;i<26;++i){
            float f=.12f+.857f*i/25;
            V p=spine(f),axis=unit(spine(f+.004f)-spine(f-.004f));
            V radial=unit(V{p.x-foot.x,0,p.z-foot.z});
            V direction=unit(radial+Y*.98f-axis*.75f);
            float r=thickness(f);
            spar(p+direction*(r*.69f),p+direction*(r*1.71f)-axis*(r*.38f),
                 r*.273f,.001f,i%4==0?bronze():carved*1.23f,5);
        }
        // Overlapping lozenges grow along the length of the coil. Sink the
        // four roots into the body so even side views show continuous stone.
        for(int i=0;i<38;++i){
            float f=.175f+.771f*i/37;
            V p=spine(f),axis=unit(spine(f+.004f)-spine(f-.004f));
            V radial=unit(V{p.x-foot.x,0,p.z-foot.z});
            V tangent=unit(cross(axis,radial));
            V out=unit(cross(tangent,axis));
            float r=thickness(f);
            for(int j=-4;j<=4;++j){
                float angle=.39f*(j+.48f*(i%2));
                V ray=out*cosf(angle)+tangent*sinf(angle);
                V mid=p+ray*(r*.917f);
                V tip=mid-axis*r*.54f+ray*r*.157f;
                V q=mid+axis*r*.16f+ray*r*.114f;
                V root=mid+axis*r*.43f;
                V edge=unit(cross(axis,ray))*(r*.288f);
                Finish scales=carved*rangeFixed(9419u+i*271u+j,.93f,1.33f);
                for(float h:{-1.f,1.f}){
                    V corner=mid+edge*h;
                    tri(corner,tip,q,ray,scales,.73f,1.19f,1.07f);
                    tri(corner,root,q,ray,scales,.82f,.7f,1.07f);
                    tri(tip,corner,tip-ray*(r*.248f),ray-axis,scales*.72f);
                }
            }
        }
        V head=spine(1);
        V forward=unit(V{-.61f*mirror,-.354f,1});
        V side=unit(cross(Y,forward));
        auto skull=[&](float x,float y,float z){return head+(side*x+Y*y+forward*z)*scale;};
        orb(skull(0,.15f,.23f),V{.68f,.57f,.68f}*scale,carved,19,10);
        orb(skull(0,.024f,.936f),V{.497f,.277f,.512f}*scale,carved*1.07f,15,9);
        orb(skull(0,-.257f,.922f),V{.51f,.139f,.51f}*scale,iron(),15,8);
        orb(skull(0,-.452f,.837f),V{.47f,.161f,.49f}*scale,carved,15,8);
        // Long, inlaid brow, bronze crest and snout overhanging a carved jaw.
        V crest=skull(0,.435f,.836f);
        V up=unit(Y+forward*.42f);
        disc(crest,side,up,0,.123f,brass(),6);
        disc(crest+forward*.013f,side,up,0,.082f,jade(),6);
        for(int k=0;k<6;++k){
            float f=k/5.f;
            V p=skull(0,.541f+.061f*sinf(pi*f),.522f-f*.68f);
            V q=p+Y*scale*(.29f+.207f*f)-forward*(scale*(.09f+.31f*f));
            spar(p,q,.172f*scale,.003f,k==0||k==5?bronze():carved*1.43f,8);
        }
        for(int k=-3;k<=3;++k){
            float f=k/3.f;
            auto strand=[&](float a){
                return cubic(skull(f*.275f,-.438f,1.08f),skull(f*.51f,-.789f,1.34f),
                             skull(f*.232f,-1.166f,.69f),skull(f*.539f,-1.83f+.68f*f*f,.561f+.27f*sinf(k*9.41f)),a);
            };
            sweep(strand,[&](float a){return .074f*scale*(1-a*a);},Z,
                  k==0?bronze():carved*(1.17f+.12f*sinf(36.f*k)),12,6);
        }
        for(float sign:{-1.f,1.f}){
            V eye=skull(.438f*sign,.292f,.81f);
            orb(eye,V{.213f,.131f,.153f}*scale,iron()*.38f,12,7);
            orb(eye+forward*(.091f*scale),V{.159f,.081f,.136f}*scale,ember()*.94f,12,7);
            V nares=skull(.176f*sign,.105f,1.374f);
            orb(nares,V{.158f,.112f,.158f}*scale,carved*1.32f,11,7);
            orb(nares+forward*(scale*.13f),V{.086f,.041f,.062f}*scale,iron()*.38f,9,6);
            auto brow=[&](float a){
                return cubic(skull(.107f*sign,.273f,.897f),skull(.618f*sign,.341f,.978f),
                             skull(.691f*sign,.671f,.398f),skull(1.02f*sign,.72f,.0f),a);
            };
            sweep(brow,[&](float a){return scale*.116f*(1.f-a*a);},Y,carved*1.48f,13,7);
            sweep([&](float f){return brow(f)+Y*(scale*.07f*(1.f-f*f))+forward*(scale*.076f*(1.f-f));},
                  [&](float f){return scale*.049f*(1.f-f*f);},Y,bronze(),13,6);
            spar(skull(.42f*sign,.38f,.06f),skull(1.05f*sign,1.32f,-.599f),
                 scale*.201f,.012f,bronze(),7);
            spar(skull(.698f*sign,.784f,-.25f),skull(.617f*sign,1.34f,-.12f),
                 scale*.082f,.003f,brass(),6);
            auto fang=[&](float f){
                return cubic(skull(.346f*sign,-.051f,1.168f),skull(.416f*sign,-.13f,1.34f),
                             skull(.413f*sign,-.386f,1.301f),skull(.262f*sign,-.504f,1.14f),f);
            };
            sweep(fang,[&](float f){return .093f*scale*(1.f-f*f);},Z,ivoryStone(),10,7);
            for(int i=0;i<4;++i){
                float pos=.091f+.071f*i;
                spar(skull(pos*sign,-.142f,1.31f-.043f*i),skull(pos*sign,-.311f,1.317f-.047f*i),
                     scale*.054f,.001f,ivoryStone()*.82f,5);
            }
            for(int k=0;k<5;++k){
                V base=skull(.493f*sign,.09f-k*.091f,.42f-k*.105f);
                V tip=skull((.94f+.061f*k)*sign,.44f-k*.198f,-.449f-k*.134f);
                spar(base,tip,scale*.155f,.001f,k%2?carved:carved*1.38f,6);
            }
            auto whisker=[&](float f){
                return cubic(skull(.31f*sign,.127f,1.32f),skull(1.4f*sign,-.04f,1.76f),
                             skull(1.675f*sign,-.98f,.127f),skull(.993f*sign,-1.51f,.7f),f);
            };
            sweep(whisker,[&](float f){return scale*.058f*(1.02f-f);},Y,bronze(),17,5);
        }
    }
    // Remains of the old lunar gate above the south ravine. Its missing keystone
    // left the ritual inlay exposed. The two sides have different fracture heights.
    void brokenGate(){
        V hub={0,3.8f,31.2f};
        constexpr float radius=10.72f;
        auto at=[&](float rad,float a,float z){
            return hub+V{cosf(a)*rad,sinf(a)*rad,z};
        };
        for(int part=0;part<2;++part){
            float start=part?1.77f:-.86f;
            float end=part?3.92f:.474f;
            int n=part?24:15;
            for(int i=0;i<n;++i){
                float a=lerp(start,end,float(i)/n),b=lerp(start,end,float(i+1)/n)-.0024f;
                float r0=radius-1.42f+range(-.054f,.054f),r1=radius+1.31f;
                Finish cut=slate()*range(.65f,.91f);
                auto wedge=[&](float r,float R,float z0,float z1,Finish mat){
                    V A=at(r,a,z0),B=at(R,a,z0),C=at(R,b,z0),D=at(r,b,z0);
                    V delta=Z*(z1-z0);
                    V out=unit(B-A),up=unit(D-A);
                    face(A,B,C,D,-Z,mat);
                    face(A+delta,B+delta,C+delta,D+delta,Z,mat);
                    face(A,B,B+delta,A+delta,-up,mat*.77f);
                    face(C,D,D+delta,C+delta,up,mat*.73f);
                    face(A,D,D+delta,A+delta,-out,mat*.85f);
                    face(B,C,C+delta,B+delta,out,mat*1.22f);
                };
                wedge(r0,r1,-1.1f,1.1f,cut);
                wedge(r0-.15f,r0+.21f,-1.19f,1.19f,bronze()*.74f);
                wedge(r1-.26f,r1+.12f,-1.19f,1.19f,granite());
                wedge(r0+.27f,r0+.59f,-1.24f,1.24f,jade()*.73f);
                if(i%3==1)wedge(r1,r1+.39f,-1.06f,1.06f,bronze());
                float mid=(a+b)*.5f;
                V p=at(radius+.21f,mid,-1.13f);
                V x={cosf(mid),sinf(mid),0},y={-sinf(mid),cosf(mid),0};
                for(float sign:{-1.f,1.f}){
                    V A=p-x*.65f+y*(.29f*sign);
                    V B=p-x*.034f+y*(.29f*sign);
                    V C=p-x*.034f+y*(.087f*sign);
                    V D=p+x*.56f+y*(.087f*sign);
                    for(auto segment:{std::pair{A,B},std::pair{B,C},std::pair{C,D}})
                        beam(segment.first,segment.second,.092f,.094f,bronze());
                }
            }
            float a=part?start:end;
            for(int j=0;j<20;++j){
                float r=range(radius-1.47f,radius+1.48f),z=range(-1.1f,1.1f);
                V p=at(r,a,z),tip=at(r+range(-.47f,.47f),a+(part?-1.f:1.f)*range(.026f,.126f),z);
                spar(p,tip,range(.12f,.36f),.021f,j%5?granite()*.62f:bronze(),5);
            }
        }
        for(float sign:{-1.f,1.f}){
            V plinth={sign*10.4f,-4.f,31.06f};
            for(int k=0;k<4;++k)
                box(plinth+Y*(1.11f*k+.56f),{8.f-k*.97f,1.12f,7.58f-k*.85f},
                    k%2?slate():granite()*.76f);
            beacon(plinth+V{0,4.52f,-2.61f},1.63f);
            pennon(plinth+V{sign*2.4f,3.37f,-.97f},8.f,X*sign,true);
            V start={sign*4.f,.12f,19.74f};
            balustrade(start,{sign*4.f,-.3f,27.7f},5,.92f);
        }
        box({0,-.813f,24.09f},{8.27f,1.65f,10.22f},slate());
        for(int i=0;i<14;++i)
            box({0,.002f-.023f*i,19.65f+i*.75f},{8.45f,.142f,.737f},granite()*range(.73f,1.04f));
        for(int j=0;j<5;++j){
            V p={1.59f*j-3.19f,-.76f,30.14f+range(0,1.24f)};
            box(p,{1.52f,.84f,4.67f},slate()*range(.74f,1.04f),range(-.08f,.08f));
            for(int k=0;k<4;++k){
                V q=p+X*range(-.37f,.37f)+Z*(1.95f+range(-.38f,.32f));
                spar(q,q-Y*range(1.f,4.39f),range(.23f,.61f),.032f,granite()*.61f,5);
            }
        }
    }

    // Distant ridges. Each row is a contour of a displaced, closed cliff face.
    // Successive ranges differ in wavelength, recession, snow line and silhouette.
    void ranges(){
        for(int layer=0;layer<3;++layer){
            int slices=layer==0?1152:928;
            int rows=layer==0?31:layer==1?26:21;
            float radius=layer==0?84.f:layer==1?143.f:224.f;
            float phase=17.36f+9.26f*layer;
            int start=int(m.v.size());
            for(int j=0;j<=rows;++j){
                float s=float(j)/rows;
                float high=1-sq(1-s);
                for(int i=0;i<slices;++i){
                    float phi=tau*i/slices;
                    V v=pair(phi);
                    float freq=3.54f-.36f*layer;
                    float ux=v.x*freq+phase,w=v.z*freq-phase;
                    float warp=.22f*(noise(ux*2,w*2)-.5f)+.21f*sinf(phi*6.f+phase+s*1.83f);
                    float patch=fBm(ux+warp,w-warp);
                    float shoulder=1.f-fabsf(noise(ux*2.83f+warp,w*2.83f)-.58f)*1.62f;
                    float crinkle=fBm(ux*5,w*5);
                    float silhouette=patch*.81f+shoulder*.09f+.10f*crinkle;
                    float notch=sstep(.57f,.97f,v.z)+.68f*sstep(.54f,.98f,-v.z);
                    float baseLevel=layer==0?.055f:layer==1?.107f:.207f;
                    float depression=.54f*powf(sat(dot(v,unit(V{-.66f,0,-.76f}))),16.f);
                    float height=radius*(baseLevel+(.45f+.097f*layer)*sq(silhouette))*(1-depression)*(1-.32f*notch);
                    height+=radius*.033f*(noise(ux*17.84f,w*17.84f)-.43f);
                    float wrinkle=fBm(ux*3.33f+s*2.4f,w*3.33f+s*.74f);
                    float fracture=(noise(ux*8.46f-s*1.6f,w*8.46f+s*2.2f)-.5f);
                    float ridged=1.f-fabsf(wrinkle-.52f)*1.77f;
                    float y=lerp(-38.f,height,high)+(wrinkle-.56f)*4.8f+s*.56f*fracture;
                    // Water has broken the distant wall into spurs and scree.
                    // Vertical fluting is interrupted by shorter cross fractures.
                    float chisel=noise(ux*39.f+3.4f*s,w*39.f+4.8f*s)-.5f;
                    float fault=sstep(.36f,.61f,noise(ux*11.f+1.5f*s,w*11.f-.8f*s))-.5f;
                    y+=radius*(.024f*chisel+.023f*fault+.026f*fracture);
                    float r=radius*(1.f-.32f*(1.f-s)+.17f*(.57f-patch)+.068f*(.53f-crinkle)
                                           -.056f*ridged+.024f*fracture+.057f*warp+.012f*chisel+.019f*fault);
                    float tone=.39f+.62f*ridged+.42f*fracture+.14f*chisel+.139f*fault;
                    V rock=mix({.057f,.069f,.104f},{.175f,.204f,.214f},wrinkle);
                    float snow=layer==0?0.f:sstep(.24f,.38f,y/radius+.085f*fracture+.041f*crinkle);
                    rock=mix(rock,V{.49f,.541f,.558f},snow);
                    m.v.push_back(point(v*r+Y*y,-v,Finish(rock,.034f,.95f),tone));
                }
            }
            auto at=[&](int i,int j){return start+std::clamp(j,0,rows)*slices+(i+slices)%slices;};
            for(int j=0;j<=rows;++j)for(int i=0;i<slices;++i){
                int k=at(i,j);
                V dx=m.v[at(i+1,j)].p-m.v[at(i-1,j)].p;
                V dy=m.v[at(i,j+1)].p-m.v[at(i,j-1)].p;
                V n=unit(cross(dx,dy));
                if(dot(n,m.v[k].n)<0)n=-n;
                m.v[k].n=unit(n+Y*.165f);
                if(j>0){
                    m.tri(at(i,j-1),at(i+1,j-1),k);
                    m.tri(k,at(i+1,j-1),at(i+1,j));
                }
            }
        }
    }

    void outcrop(V p,V size,int lod,float color=1.f){
        float offset=range(3,78);
        int count=lod==2?44:lod==1?17:8;
        int layers=lod==2?14:lod==1?6:3;
        V tilt=pair(range(0,tau))*range(.047f,.29f);
        float eroded=sstep(23.4f,29.3f,sqrtf(p.x*p.x+p.z*p.z));
        auto layer=[&](int k,int j){
            float phi=tau*(k%count)/count;
            V v=pair(phi);
            float s=float(j)/layers;
            float line=offset+v.x*3.01f;
            float chisel=noise(line,v.z*3.01f+offset*.32f);
            float flake=hashGrid(k%count+int(offset*9),j);
            float rise=(.092f*(chisel-.46f)+dot(tilt,v)*.52f)*std::min(size.x,size.z);
            float h=-s+(rise/size.y)*(1.f+2.f*s);
            float r=.79f+.46f*(chisel-.26f)+.14f*(flake-.5f);
            r*=1-.152f*float(j==0)-.13f*sq(s)+.08f*sinf(12.7f*s+offset);
            r+=.057f*float(j%3==1)-.047f*float(j%3==2);
            // Thin ledge at the top, then the darker cleaved face and flared foot.
            // Preserve the vertical clearance of the playable platform and its rim.
            float ledge=j==0?0.f:.072f+powf(std::max(0.f,(j-1.f)/(layers-1.f)),1.54f)*.928f;
            float polished=eroded*sstep(19.f,43.f,size.y);
            h+=polished*(s-ledge);
            h+=polished*std::min(size.x,size.z)/size.y*
                    ((flake-.46f)*.283f+.21f*(chisel-.46f)+dot(v,tilt)*.63f);
            r+=polished*(.246f*(flake-.5f)+.117f*s-.076f*float(j==0)+.059f*sinf(phi*3.f+offset+2.18f*j));
            V q=p+V{v.x*r+tilt.x*s,h,v.z*r+tilt.z*s}*size;
            if(p.y<0&&q.x*q.x+q.z*q.z<20.42f*20.42f)q.y=std::min(q.y,-.32f);
            return q;
        };
        V stoneTint=mix({.102f,.136f,.147f},{.252f,.243f,.224f},rand01())*color;
        for(int i=0;i<count;++i){
            V A=layer(i,0),B=layer(i+1,0);
            float wall=range(.63f,1.12f);
            V tint=mix(stoneTint,V{.104f,.147f,.069f},range(.092f,.69f));
            tri(A,B,p,Y,Finish(tint),rand01()*.35f+.72f,rand01()*.35f+.77f,1.03f);
            for(int j=1;j<=layers;++j){
                V C=layer(i+1,j),D=layer(i,j);
                float tone=wall*range(.76f,1.21f)*(j==1?1.18f:1.f);
                Finish stoneSkin(stoneTint*tone,.047f,.92f);
                V out=pair((i+.5f)*tau/count);
                if(j%2){
                    tri(A,B,C,out,stoneSkin,1.04f,1.f,.72f);
                    tri(A,C,D,out,stoneSkin*.94f,1.04f,.72f,.81f);
                } else face(A,B,C,D,out,stoneSkin,.89f,1,.75f,.6f);
                A=D;B=C;
            }
        }
    }

    void boulder(V p,V size,uint32_t seed,float tint=1){
        float angle=rnd(seed)*tau;
        V offset=pair(angle)*.33f;
        V peak=p+(offset+Y*.91f)*size;
        V lower=p+(-offset-Y*1.65f)*size;
        V center=p+Y*(size.y*.14f);
        auto edge=[&](int j,int ring){
            int k=j%7;
            V dir=pair(angle+tau*(k+.19f*ring)/7.f);
            return center+(dir*(rangeFixed(seed+7*k,.81f,1.26f)*(ring?.67f:1.f))+
                           Y*(rangeFixed(seed+9*k,-.234f,.114f)+.526f*ring)+offset*(ring*.65f))*size;
        };
        V color=mix({.104f,.116f,.141f},{.268f,.232f,.197f},rnd(seed+123))*tint;
        for(int k=0;k<7;++k){
            V a=edge(k,0),b=edge(k+1,0),c=edge(k+1,1),d=edge(k,1);
            V out=pair(angle+tau*(k+.5f)/7.f);
            V shift=V{1,0,1}*size*offset*.32f+Y*(size.y*.816f);
            V loA=a-shift,loB=b-shift;
            tri(loA,loB,lower,-Y,Finish(color*.5f),.68f,.84f,.24f);
            face(a,b,loB,loA,out,Finish(color*.78f),.89f,.75f,.41f,.59f);
            face(a,b,c,d,out,Finish(color*rangeFixed(seed+k,.69f,1.19f)),.63f,.68f,1.08f,1.12f);
            tri(d,c,peak,Y,Finish(color*rangeFixed(seed+3*k,.84f,1.23f)),.99f,.89f,1.22f);
        }
    }
    static float rangeFixed(uint32_t k,float a,float b){return lerp(a,b,rnd(k));}

    void mountains(){
        ranges();
        // The circular foundation breaks into natural pillars below the camera.
        outcrop({0,-5.34f,0},{21.6f,37.f,21.6f},2);
        for(int i=0;i<38;++i){
            float phi=tau*i/38;
            V p=polar(phi,range(16.7f,18.9f),range(-1.62f,-1.16f));
            outcrop(p,{range(2.43f,4.1f),range(27.f,54.f),range(2.77f,4.75f)},1,.86f);
        }
        // The gate, galleries and pagodas have their own load-bearing rock shelves.
        outcrop({0,-.68f,-48.f},{29.f,53.f,18.f},2);
        for(float side:{-1.f,1.f}){
            outcrop({side*24.f,4.36f,-48.f},{9.7f,50.f,8.5f},2);
            outcrop({side*12.13f,-.41f,-29.f},{7.55f,41.f,10.f},2);
            outcrop({side*10.4f,-3.04f,31.f},{7.1f,47.f,6.31f},2);
        }
        outcrop({0,-2.14f,-23.f},{11.84f,54.f,8.4f},1);
        for(int i=0;i<47;++i){
            V p=polar((i+.21f)*tau/47.f,range(55.f,83.f),range(3.f,23.f));
            p.y*=1.f-.67f*sstep(.51f,.98f,dot(unit(p),unit(V{-.63f,0,-.77f})));
            p.y-=18.f*sstep(.71f,.98f,unit(p).z);
            float half=range(3.2f,9.8f);
            outcrop(p,{half,range(41.f,81.f),half*range(.47f,1.62f)},1);
            for(int j=0;j<3;++j)outcrop(p+pair(range(0,tau))*(half*.83f)-Y*range(1.7f,12.f),
                                         {half*.48f,49.f,half*.55f},0);
        }
        for(int i=0;i<57;++i){
            V p=polar((i+.23f)*tau/57.f,range(32.f,53.f),range(-19.1f,-6.8f));
            outcrop(p,{range(2.8f,6.1f),range(27.f,59.f),range(3.1f,5.96f)},0);
        }
        // Three independent arms of the ravine keep the skyline asymmetric.
        struct Crag {V p,extent;};
        const Crag peaks[]={
            {{31,.1f,-25},{11.3f,56,11.2f}}, {{-30,4.1f,-21.6f},{9.7f,46,8.3f}},
            {{-50,9.f,-40},{12.7f,63.f,11.4f}}, {{-46,14.f,12.f},{9.43f,62.f,11.3f}},
            {{-33,1.7f,28},{11.3f,43.f,9.92f}}, {{41,7.24f,31},{12.3f,56.f,12.41f}},
            {{42.f,12.74f,-5.f},{9.37f,48.f,9.1f}}, {{-22,4.18f,65.f},{14.f,42.f,13.f}},
            {{-34,-4.f,-3.71f},{9.2f,45.f,10.f}}, {{25,-2.24f,12.f},{6.76f,33.f,9.6f}},
            {{-21.4f,-1.81f,11.5f},{5.f,34.f,7.6f}}, {{22.4f,-2.8f,-8.7f},{4.8f,38.f,7.1f}}
        };
        for(auto& q:peaks){
            outcrop(q.p,q.extent,2);
            for(int i=0;i<11;++i){
                V p=q.p+pair(range(0,tau))*q.extent*range(.69f,1.1f);
                p.y-=range(3.3f,12.1f);
                outcrop(p,q.extent*V{range(.16f,.48f),.92f,range(.18f,.54f)},1);
            }
        }
        // Flat lips are placed beyond the cliff radius. The dynamic surface curls over them.
        auto ledge=[&](V lip,V tangent,float width){
            V n=unit(cross(tangent,Y));
            cuboid(lip-n*2.9f-Y*.98f,tangent*(width*.69f),Y*.91f,n*2.92f,slate());
            for(float sign:{-1.f,1.f}){
                V p=lip+tangent*(width*.697f*sign)-n*.52f;
                outcrop(p,{width*.31f,31.f,width*.33f},1);
                for(int k=0;k<7;++k)boulder(p+pair(range(0,tau))*width*.198f,
                                               {1.02f,range(.46f,1.49f),1.25f},++seq);
            }
            scene.falls.push_back({lip,tangent,width,35.f+lip.y});
        };
        ledge({-26.32f,3.8f,-12.47f},unit(V{1,0,-.38f}),4.4f);
        ledge({-33.44f,13.07f,10.4f},-Z,5.33f);
        ledge({-35.84f,11.39f,16.3f},-Z,2.1f);
        ledge({30.78f,12.1f,-5.61f},Z,5.27f);
        ledge({31.23f,6.5f,22.58f},unit(V{-.49f,0,1}),3.8f);
        ledge({24.56f,11.92f,55.78f},-X,6.22f);
        outcrop({24.56f,11.74f,62.2f},{9.74f,58.f,6.41f},2);
    }

    void galleries(){
        tower({31,1,-25},9.1f,-.21f,5,2);
        tower({-50,9.5f,-40},8.37f,.18f,3,1);
        tower({-33,2.2f,28},9.67f,.42f,3,1);
        tower({41,7.83f,31},8.13f,.46f,4,0);
        tower({-22,4.68f,65},11.71f,.021f,5,0);
        // Long, hanging bridges descend from the side monasteries.
        auto bridge=[&](V a,V b,int amount,float width,float sag){
            V along=unit(b-a),x=unit(cross(along,Y));
            auto position=[&](float f){return mix(a,b,f)-Y*(4*f*(1.f-f)*sag);};
            for(int i=0;i<amount;++i){
                float f=float(i)/amount;
                V p=position(f),q=position(f+1.f/amount);
                beam(p,q,width,.214f,timber()*range(.77f,1.52f));
                for(float s:{-1.f,1.f}){
                    V delta=x*(s*width*.49f);
                    if(i%4==0){
                        spar(p+delta-Y*.48f,p+delta+Y*1.35f,.078f,.081f,red(),5);
                        if(i%12==0)lamp(p+delta+x*(.29f*s)+Y*1.26f,.61f,false);
                    }
                    spar(p+delta+Y*1.12f,q+delta+Y*1.12f,.053f,.053f,bronze(),4);
                }
            }
        };
        bridge({-23.1f,.84f,24.f},{-20.2f,3.84f,58.3f},37,2.03f,2.98f);
        bridge({-39.f,1.95f,24.f},{-44.8f,12.64f,8.1f},28,2.25f,1.43f);
        bridge({34.f,7.16f,25.9f},{38.14f,12.31f,-3.7f},29,1.86f,2.72f);
        bridge({28.4f,.78f,-29.f},{34.6f,10.16f,-10.07f},32,2.14f,1.62f);
        bridge({-28.f,4.087f,-25.1f},{-49.f,9.14f,-36.96f},23,1.81f,1.48f);
    }
    // A compact foliage cluster. Outer fans break up the silhouette in side lighting,
    // with an intentionally dark underside and thinner, brighter tips above.
    void needles(V p,float width,float depth,Finish leaf,int detail,bool bloom){
        int n=detail==2?10:detail==1?7:5;
        float a=range(0,tau);
        float h=width*(bloom?.494f:.251f);
        V peak=p+Y*h*range(.79f,1.52f)+pair(a+1.3f)*(width*.28f);
        V base=p-Y*h*.93f;
        int offset=int(m.v.size());
        m.v.push_back(point(peak,Y,leaf,1.24f));
        m.v.push_back(point(base,-Y,leaf,.39f));
        for(int i=0;i<n;++i){
            V dir=pair(a+tau*i/n);
            float light=range(.58f,1.15f);
            V q=p+dir*V{width,0,depth}*range(.64f,1.15f)+Y*range(-.28f*h,.56f*h);
            V normal=unit(dir+Y*range(-.17f,.46f));
            m.v.push_back(point(q,normal,leaf,light));
            int j=offset+2+i,k=offset+2+(i+1)%n;
            m.tri(offset,k,j);m.tri(offset+1,j,k);
        }
        // The outermost needles and blossoms are individual silhouettes. Seed them
        // locally so changing this density never moves a trunk or an architectural feature.
        int sprays=detail==2?42:detail?9:10;
        for(int j=0;j<sprays;++j){
            uint32_t key=seq*256u+uint32_t(j)*11u;
            float phi=tau*(j+.53f*rnd(key))/sprays;
            V dir=pair(phi),side=cross(Y,dir);
            V shoot=p+dir*V{width,0,depth}*rangeFixed(key+1,.63f,1.08f)
                   +Y*h*rangeFixed(key+2,-.37f,.85f);
            float r=width*rangeFixed(key+3,.052f,.174f)*(detail?1.f:1.55f);
            Finish tips=leaf*rangeFixed(key+4,.56f,1.54f);
            auto spray=[&](V d,float length,float widthScale){
                V back=shoot-dir*r*.77f;
                V tip=shoot+d*(r*length);
                V root=side*r*widthScale;
                V lift=Y*(r*.146f);
                tri(back-root,back+root+lift,tip,dir+Y,tips,.77f,.94f,1.18f);
            };
            V branch=dir+Y*rangeFixed(key+5,-.83f,.63f);
            spray(branch,1.48f,.76f);
            if(detail){
                spray(branch+side*.69f+Y*.29f,1.37f,.57f);
                spray(branch-side*.63f-Y*.34f,1.11f,.56f);
            }
        }
        if(!detail)return;
        int tufts=detail==1?7:18;
        for(int i=0;i<tufts;++i){
            float phi=range(0,tau);
            V dir=pair(phi),side=cross(Y,dir);
            V b=p+dir*V{width,0,depth}*range(.26f,.96f)+Y*h*range(-.22f,.78f);
            float r=range(.11f,.28f)*width;
            V tip=b+dir*r*1.52f+Y*r*range(-.49f,.87f);
            tri(b-side*r,b+side*r,tip,Y+dir,leaf*range(.87f,1.44f),.51f,.69f,1.24f);
            if(detail==2){
                V upper=b+Y*r*.77f-dir*r*.16f;
                tri(b-side*r,upper,tip,Y+dir,leaf*range(.79f,1.41f),.69f,1.08f,1.19f);
            }
        }
    }

    void tree(V p,float height,float yaw,int lod,bool bloom=false){
        float girth=height*(bloom?.031f:.039f);
        V lean=pair(yaw)*range(.24f,.45f)*height;
        V bend=pair(yaw+1.92f)*height*.153f;
        auto trunk=[&](float f){
            float sx=std::max(0.f,f);
            return p+Y*(height*f)+lean*(sx*.69f+.181f*sinf(sx*5.31f))
                   +bend*(sinf(6.78f*sx)*.41f+.301f*sinf(9.86f*sx));
        };
        Finish bark=Finish({.057f,.038f,.032f},.018f,.96f)*range(.63f,1.18f);
        Finish foliage=bloom?Finish(mix({.66f,.163f,.164f},{.93f,.471f,.348f},rand01())):
                         Finish(mix({.021f,.064f,.067f},{.087f,.164f,.088f},rand01()));
        int branches=lod==2?15:lod==1?10:5;
        if(lod>0){
            sweep(trunk,[&](float f){return girth*((1.17f-f)+.53f*expf(-19*f));},
                  X,bark,lod==2?13:8,lod==2?8:5);
            if(lod==2)for(int j=0;j<7;++j){
                V root=pair(tau*j/7.f+rand01()*.46f);
                V end=p+root*(girth*range(2.36f,5.63f))-Y*girth*.36f;
                sweep([&](float f){return cubic(trunk(.136f),p+root*girth*1.8f,
                                              p+root*girth*2.7f+Y*(girth*.53f),end,f);},
                       [&](float f){return girth*lerp(.72f,.139f,f);},Y,bark,5,4);
            }
        } else spar(p,trunk(1.f),girth*1.12f,.023f,bark,4);
        for(int i=0;i<branches;++i){
            float f=.194f+.771f*i/branches;
            float phi=yaw+i*2.38f+range(-.32f,.32f);
            V dir=pair(phi),side=cross(Y,dir);
            V knot=lod?trunk(f):mix(p,trunk(1.f),f);
            float spread=height*range(.24f,.495f)*(.23f+.77f*(1.f-f));
            float rise=bloom?.91f:.23f;
            V mid=knot+dir*(spread*.57f)+side*spread*.22f+Y*(spread*(rise-.31f));
            V end=knot+dir*spread+Y*(spread*rise);
            if(lod>0){
                spar(knot,mid,girth*(1.09f-f)*.73f,girth*(1.1f-f)*.43f,bark,5);
                spar(mid,end,girth*(1.12f-f)*.49f,.007f,bark,4);
            } else spar(knot,end,girth*.66f,.003f,bark,3);
            // Each bough has a different outline when seen from above.
            float crown=spread*range(.48f,.94f)*(lod?1.f:1.55f);
            needles(end,crown,crown*range(.62f,.96f),foliage*range(.86f,1.22f),lod,bloom);
            if(lod){
                for(int j=0;j<(lod==2?4:2);++j){
                    float shift=(j%2?1.f:-1.f)*range(.27f,.71f);
                    V branch=mid+side*(spread*shift)+dir*(spread*range(-.05f,.52f));
                    branch.y+=spread*range(.03f,.67f);
                    spar(mid,branch,girth*(1.26f-f)*.33f,.008f,bark,3);
                    float r=crown*range(.44f,.83f);
                    needles(branch,r,r*.79f,foliage*range(.74f,1.33f),lod==2?1:0,bloom);
                }
            }
        }
        needles(trunk(1),height*.137f,height*.112f,foliage*1.26f,lod,bloom);
    }

    void grass(V base,float h,V lean,bool flower=false){
        Finish tips=Finish(mix({.087f,.162f,.047f},{.291f,.38f,.152f},rand01()),0,.91f);
        for(int j=0;j<7;++j){
            V faceDir=pair(rand01()*tau);
            V p=base+faceDir*h*range(.03f,.18f);
            V side=cross(faceDir,Y)*h*range(.021f,.091f);
            V tip=p+(Y*range(.41f,1.24f)+lean*.37f+faceDir*range(.18f,.76f))*h;
            tri(p-side,p+side,tip,Y+faceDir,tips*range(.66f,1.36f),.24f,.34f,1.12f);
            if(flower&&j%3==0){
                V q=tip+Y*h*.11f;
                tri(tip-side*1.8f,tip+side*1.8f,q,Y+faceDir,Finish{.89f,.515f,.133f});
                tri(tip-faceDir*h*.083f,tip+faceDir*h*.083f,q,Y+side,Finish{.77f,.311f,.099f});
            }
        }
    }

    void rim(){
        // A low curb outlines the combat circle. All tall posts stand beyond the camera orbit.
        constexpr int count=84;
        for(int i=0;i<count;++i){
            float phi=tau*(i+.5f)/count;
            V dir=pair(phi);
            bool gap=dir.z<0?fabsf(dir.x)<.526f:fabsf(dir.x)<.249f;
            if(gap)continue;
            bool lost=dir.z>.38f&&rand01()<.22f;
            if(!lost){
                float angle=phi+pi*.5f;
                box(dir*19.39f-Y*.133f,{1.44f,.57f,1.11f},slate()*range(.68f,1.18f),angle);
                box(dir*19.41f+Y*.206f,{1.414f,.135f,1.18f},granite()*range(.83f,1.24f),angle);
                box(dir*18.793f+Y*.103f,{1.35f,.078f,.045f},bronze()*.76f,angle);
                if(i%5==1){
                    V p=dir*20.28f;
                    outcrop(p-Y*.027f,{1.73f,19.f,1.73f},1,.73f);
                    beacon(p+Y*.104f,1.04f);
                }
            }
            int amount=lost?4:2;
            for(int j=0;j<amount;++j){
                float r=range(.084f,lost?.47f:.27f);
                V p=polar(phi+range(-.045f,.045f),range(16.7f,18.86f),-.043f);
                boulder(p,{r*1.26f,r*.87f,r},++seq);
            }
            for(int j=0;j<(lost?21:10);++j){
                V p=polar(phi+range(-.045f,.045f),range(17.46f,18.81f),-.013f);
                grass(p,range(.071f,.39f),dir,j%7==0);
            }
        }
        for(int i=0;i<384;++i){
            float a=range(0,tau),r=range(14.86f,18.46f),s=range(.016f,.105f);
            V p=polar(a,r,.004f);
            tri(p+X*s,p-X*s+Z*.018f,p+Y*.01f+Z*s,Y,slate()*range(.42f,1.16f));
            if(i%7==0)grass(p-Y*.025f,s*1.59f,pair(a));
        }
        // Rubble and old fallen blossoms accumulate in leeward seams.
        for(int i=0;i<830;++i){
            float phi=range(-.6f,2.1f)+pi*(i%2);
            float r=i%6==0?range(2.7f,14.f):range(9.5f,18.35f);
            V p=polar(phi,r,.019f);
            V dir=pair(phi+range(-.82f,.83f)),side=cross(dir,Y);
            float f=range(.018f,.061f);
            Finish leaf=Finish(mix({.477f,.161f,.084f},{.96f,.441f,.28f},rand01()),.03f,.8f);
            face(p-dir*f,p-side*f*.47f+Y*.009f,p+dir*f+Y*.01f,p+side*f*.41f,Y,leaf,.64f,.9f,1.17f,.94f);
        }
    }

    void grove(){
        // A windswept pine and a flowering tree frame the stairway. The opposite shore
        // is deliberately less tended, in the shadow of the broken moon gate.
        struct TreeSpec { V foot;float height,angle;int kind; };
        const TreeSpec gallery[]={
            {{-15.29f,1.7f,-19.64f},9.52f,2.29f,0},{{16.46f,.38f,-17.29f},7.36f,-.41f,1},
            {{-13.84f,3.8f,-26.91f},5.12f,-2.36f,1},{{12.47f,3.58f,-27.1f},6.51f,1.55f,0},
            {{-21.87f,1.1f,4.59f},7.4f,1.9f,0},{{24.13f,.61f,11.61f},8.69f,2.41f,0},
            {{-18.66f,.64f,12.41f},5.9f,.46f,1},{{23.5f,-.27f,-6.61f},6.22f,.54f,0},
            {{14.19f,1.7f,20.22f},8.31f,2.07f,0},{{-16.1f,2.31f,21.14f},6.92f,.26f,0},
            {{7.42f,-.23f,28.27f},5.9f,-2.6f,1}
        };
        for(auto& spec:gallery){
            V p=spec.foot;
            outcrop(p-Y*.13f,{3.42f,25.f,3.83f},1);
            for(int i=0;i<13;++i){
                float size=range(.38f,1.49f);
                V dir=pair(range(0,tau));
                boulder(p+dir*range(1.7f,3.11f)-Y*(size*.56f),{size,size*range(.52f,1.57f),size*.87f},++seq);
                for(int j=0;j<6;++j)grass(p+dir*range(.28f,2.49f),range(.18f,.68f),dir,j==2);
            }
            tree(p,spec.height,spec.angle,2,spec.kind==1);
        }
        const V banks[]={
            {-22.4f,4.f,-21.3f},{-32.3f,3.77f,-15.f},{-43.7f,8.47f,-35.f},
            {-18.f,5.93f,-37.4f},{18.f,5.89f,-37.3f},{22.6f,1.41f,-24.3f},
            {30.2f,.34f,-18.68f},{-37.f,12.8f,6.6f},{-36.f,11.02f,19.f},
            {-25.46f,2.33f,26.f},{-30.f,1.72f,33.3f},{35.62f,7.44f,27.7f},
            {32.44f,11.7f,-8.6f},{31.46f,12.36f,-1.7f},{-9.17f,-.65f,34.4f},
            {12.67f,-.36f,32.68f},{-34.4f,-4.24f,-4.64f},{28.1f,-2.38f,9.3f}
        };
        for(auto p:banks){
            for(int i=0;i<3;++i){
                V q=p+pair(tau*i/3)*range(.6f,2.6f);
                outcrop(q-Y*.13f,{1.61f,22.f,1.38f},0,.83f);
                tree(q,range(2.65f,6.47f),range(0,tau),1,i==2&&rand01()<.3f);
            }
        }
        // Smaller pines follow the ridge and also serve as scale cues along the cliffs.
        for(int i=0;i<165;++i){
            float phi=range(0,tau);
            V p=polar(phi,range(41.f,67.f),range(-8.1f,14.f));
            p.y-=13.f*sstep(.76f,.99f,unit(p).z);
            outcrop(p-Y*.09f,{range(1.51f,3.14f),34.f,range(1.47f,3.54f)},0,.79f);
            tree(p,range(2.2f,6.6f),range(0,tau),0,false);
        }
    }
    // Nothing in the streamed environment draws into the shadow map. Cull
    // whole pieces before tessellating them, using a conservative capsule
    // around the deformed shape. Vertex order never drives the random seed.
    static bool inView(const Params& view,V a,V b,float radius){
        a=a-view.eye;b=b-view.eye;
        const float za=dot(a,view.forward),zb=dot(b,view.forward),f=view.focal;
        if(std::max(za,zb)<-radius)return false;
        auto across=[&](V axis,float span){
            float da=f*dot(a,axis),db=f*dot(b,axis);
            float allowance=radius*sqrtf(f*f+span*span);
            return std::max(span*za+da,span*zb+db)>=-allowance &&
                   std::max(span*za-da,span*zb-db)>=-allowance;
        };
        return across(view.right,view.aspect)&&across(view.up,1.f);
    }

    // Time-parametric cloth, pinned to the crossbar. The border and the medallion
    // use exactly the same deformation as the underlying silk.
    void wind(float seconds,float dusk,const Params& view){
        int index=0;
        for(auto& flag:scene.silk){
            float seed=1.69f*index++;
            const auto bar=flag.pole+flag.x*(flag.w*.5f);
            if(!inView(view,bar,bar-Y*flag.h,flag.w+flag.h*(.32f+.17f*dusk)+.55f))continue;
            V normal=unit(cross(flag.x,Y));
            if(dot(normal,-flag.pole)<0)normal=-normal;
            auto at=[&](float x,float f,float overlay=0.f){
                float phase=3.63f*seconds-f*6.28f+x*1.3f+seed;
                float tear=flag.type?.24f*noise(x*17.64f,seed):.096f*sq(1-fabsf(2*x-1));
                float ham=f-f*f*f*tear;
                float ripple=.23f*sinf(phase)+.093f*sinf(phase*1.77f+x*4.74f);
                float rise=f*f*(.055f+.049f*sinf(phase+.44f));
                V p=flag.pole+flag.x*(flag.w*x)-Y*((ham-rise)*flag.h);
                p+=normal*(flag.w*(.14f+f*.79f+dusk*.23f)*ripple*sstep(0,.35f,f)+overlay);
                p+=X*(flag.h*f*f*(.143f+.083f*sinf(phase*.42f)+dusk*.17f));
                p+=Z*(flag.h*f*f*(.049f+.063f*sinf(phase*.71f)));
                return p;
            };
            constexpr int W=14,H=23;
            int base=int(m.v.size());
            for(int j=0;j<=H;++j)for(int i=0;i<=W;++i){
                float x=float(i)/W,f=float(j)/H;
                V q=at(x,f);
                V upper={.64f,.056f,.032f},lower={.217f,.009f,.023f};
                Finish fabric(mix(upper,lower,f),.094f,.62f,.018f);
                float grain=1.f+.085f*sinf(x*31.4f+seed);
                m.v.push_back(point(q,normal,fabric,grain));
                if(i&&j){
                    int k=base+j*(W+1)+i;
                    if(!flag.type||j<H-2||hashGrid(index,i)>.18f){
                        m.tri(k-W-2,k-W-1,k);
                        m.tri(k-W-2,k-1,k);
                    }
                }
            }
            // Use the neighbouring samples to form central differences, not
            // four more evaluations of the noisy cloth path per vertex.
            for(int j=0;j<=H;++j)for(int i=0;i<=W;++i){
                int k=base+j*(W+1)+i;
                V dx=m.v[k+(i<W)].p-m.v[k-(i>0)].p;
                V dy=m.v[k+(j<H)*(W+1)].p-m.v[k-(j>0)*(W+1)].p;
                V n=unit(cross(dx,dy));
                if(dot(n,n)>.99f)m.v[k].n=dot(n,normal)<0?-n:n;
            }
            for(float edge:{.055f,.945f}){
                for(int j=0;j<H;++j){
                    float f=float(j)/H,h=float(j+1)/H;
                    face(at(edge-.018f,f,.025f),at(edge+.018f,f,.025f),at(edge+.018f,h,.025f),
                         at(edge-.018f,h,.025f),normal,brass()*.87f);
                }
            }
            auto badge=[&](float a,float r){
                return at(.5f+.334f*r*cosf(a),.31f+.334f*r*sinf(a)*flag.w/flag.h,.036f);
            };
            for(int j=0;j<20;++j){
                float a=tau*j/20,b=tau*(j+1)/20;
                face(badge(a,.89f),badge(a,1),badge(b,1),badge(b,.89f),normal,brass());
            }
            for(int j=0;j<8;++j){
                float a=tau*j/8.f;
                face(badge(a,.07f),badge(a-.32f,.39f),badge(a,.83f),badge(a+.32f,.39f),normal,brass());
            }
            if(!flag.type)for(int j=0;j<7;++j){
                float x=(j+.5f)/7;
                V p=at(x,1),q=p+unit(p-at(x,.95f))*(.29f+.12f*sinf(j*5.31f));
                spar(p,q,.021f,.037f,bronze(),4);
            }
        }
    }

    static V waterline(const Cascade& fall,float x,float f,float seconds){
        float band=fall.width*(x-.5f);
        V out=unit(cross(fall.side,Y));
        float wobble=.36f*sinf(12.f*x+2.55f*seconds-f*16.8f)+.21f*sinf(23.f*x+f*10.f);
        float falloff=sq(f);
        V q=fall.lip+fall.side*(band*(1+.29f*falloff)+wobble*falloff*.51f);
        q+=out*(f*(5.17f+1.24f*x+wobble*.89f)+.21f*sin(5.5f*x));
        return q-Y*(falloff*fall.height-.09f);
    }

    static bool waterInView(const Params& view,const Cascade& stream){
        const V out=unit(cross(stream.side,Y));
        return inView(view,stream.lip,stream.lip+out*6.f-Y*stream.height,.82f*stream.width+3.4f);
    }

    void water(float seconds,const Params& view){
        int id=0;
        for(const auto& stream:scene.falls){
            constexpr int width=21,depth=21;
            float seed=2.31f*id++;
            if(!waterInView(view,stream))continue;
            V normal=unit(cross(stream.side,Y));
            int start=int(m.v.size());
            for(int i=0;i<=depth;++i)for(int j=0;j<=width;++j){
                float x=float(j)/width,f=float(i)/depth;
                V p=waterline(stream,x,f,seconds);
                float flux=fBm(x*8.15f+seed,f*6.81f-seconds*2.52f);
                V color=mix({.048f,.195f,.234f},{.619f,.811f,.815f},sstep(.22f,.75f,flux+.092f*sinf(41.f*x)));
                color+=V{.19f,.21f,.215f}*sstep(.17f,.024f,f);
                Finish liquid(color,.072f,.38f,.285f);
                m.v.push_back(point(p,normal,liquid,1-.23f*f));
                if(i&&j){
                    int k=start+i*(width+1)+j;
                    m.tri(k-width-2,k-width-1,k);m.tri(k-width-2,k,k-1);
                }
            }
            for(int i=0;i<=depth;++i)for(int j=0;j<=width;++j){
                int k=start+i*(width+1)+j;
                const V d=m.v[k+(i<depth)*(width+1)].p-m.v[k-(i>0)*(width+1)].p;
                const V n=unit(cross(d,stream.side));
                if(dot(n,n)>.99f)m.v[k].n=dot(n,normal)<0?-n:n;
            }
            for(int j=0;j<24;++j){
                const auto k=14366+144*(id-1)+6*j;
                float x=rnd(k);
                float f=fract(rnd(k+1)+seconds*rangeFixed(k+2,.28f,.42f));
                float span=rangeFixed(k+3,.037f,.148f),gap=rangeFixed(k+4,.061f,.324f);
                V a=waterline(stream,x,f,seconds)+normal*gap;
                V b=waterline(stream,x,f+span,seconds)+normal*(gap+.093f);
                float w=rangeFixed(k+5,.058f,.102f)*sstep(0.f,.041f,f)*sstep(1,.79f,f);
                V dx=stream.side*w;
                face(a-dx,a+dx,b+dx*.17f,b-dx*.17f,normal,Finish({.65f,.91f,.92f},.074f,.24f,.27f),.68f,.83f,1,1);
            }
        }
    }
    void cranes(float seconds,float dusk,const Params& view){
        for(int flock=0;flock<1;++flock){
            int n=flock==0?11:8;
            float base=flock*2.27f-.97f+seconds*(.134f+flock*.028f);
            for(int i=0;i<n;++i){
                float a=base-.038f*i-.011f*sin(1.43f*seconds+float(i));
                V outward=pair(a),dir=pair(a+pi*.5f);
                float altitude=9.73f+flock*3.48f+2.57f*sinf(a*2.3f+i*.29f)+dusk*i*1.64f;
                V p=outward*(39.f+5.32f*flock+(i%2?.62f:-.58f)*i)+Y*altitude;
                if(!inView(view,p,p,1.8f))continue;
                V up=unit(Y+outward*(.17f*sinf(a*1.37f)+.12f*sinf(1.74f*seconds+i)));
                Finish feather({.71f,.671f,.532f},.01f,.75f);
                Finish blackWing({.022f,.027f,.032f},.13f,.52f);
                float phase=seconds*(6.55f+i*.031f)+i*2.49f;
                float flap=.69f*sinf(phase)*sstep(-.76f,.05f,sinf(seconds*.95f+float(i)));
                V beak=p+dir*.61f+up*.103f;
                spar(p+dir*.212f,beak,.038f,.025f,feather,4);
                spar(beak,beak+dir*.179f,.048f,0,blackWing,4);
                spar(p-dir*.42f,p+dir*.32f,.109f,.074f,feather,5);
                for(float h:{-1.f,1.f}){
                    V root=p+outward*(.087f*h);
                    V elbow=root+outward*(.411f*h)+up*(.131f+flap*.45f);
                    V tip=elbow+outward*(.48f*h)-dir*.214f+up*(.39f*flap-.08f*sinf(phase-.83f));
                    face(root+dir*.18f,elbow+dir*.159f,elbow-dir*.17f,root-dir*.23f,Y,feather);
                    tri(elbow+dir*.159f,tip,elbow-dir*.17f,Y,blackWing);
                    tri(elbow,tip-dir*.083f,elbow-dir*.25f,Y,blackWing*.78f);
                    spar(p-dir*.18f,p-dir*.712f+outward*.032f*h,.012f,0,blackWing,3);
                }
            }
        }
    }
    void petals(float seconds,float dusk,V eye,float pulse=0,float ash=0){
        for(int j=0;j<102;++j){
            float phase=range(0,tau);
            float cycle=fract(rand01()+seconds*range(.058f,.162f));
            float y=lerp(11.57f,.055f,cycle)+.18f*sinf(seconds*1.93f+phase);
            V center=pair(phase)*range(4.7f,25.8f)+Y*std::max(y,.05f);
            center+=X*(4.65f*cycle+1.02f*sinf(2.61f*cycle+phase)+dusk*3.72f)+Z*(1.71f*cosf(seconds*1.51f+phase));
            float radial=len(flat(center));
            center+=unit(flat(center))*(pulse*3.1f)+Y*(pulse*(.12f+.07f*radial));
            float size=range(.025f,.061f)*sstep(1.f,.92f,cycle)*sstep(.001f,.034f,cycle);
            size*=sstep(1.86f,3.8f,len(center-eye));
            if(size<.0007f)continue;
            V axis=pair(phase+seconds*1.75f)*size;
            V side=unit(cross(axis,Y)+Y*size*sinf(seconds*3.64f+phase))*size*.59f;
            V raised=Y*size*.18f;
            Finish shade=Finish(mix({.91f,.268f,.143f},{1,.67f,.54f},rnd(211*j)),.01f,.61f,.134f);
            shade.rgb=mix(shade.rgb,{.095f,.063f,.077f},ash);
            face(center-axis,center-side+raised,center+axis,center+side+raised,Y,shade,.61f,.79f,1.14f,.93f);
        }
    }
    // A bronze bell survived the collapse of the ceremonial arch. The chain links
    // are interlocked, not parallel discs. The shorter chain marks the missing span.
    void chain(V top,V foot,int count,float gauge){
        V d=foot-top;
        float step=len(d)/count;
        V axis=unit(d);
        V x=unit(cross(axis,Z)),z=cross(axis,x);
        for(int i=0;i<count;++i){
            V center=top+d*((i+.5f)/count);
            V side=i%2?x*.62f+z*.78f:x*.78f-z*.62f;
            sweep([&](float f){return center+axis*(cosf(tau*f)*step*.73f)+side*(sinf(tau*f)*step*.426f);},
                  [&](float){return gauge;},unit(cross(side,axis)),i%2?iron()*1.28f:bronze()*.77f,10,4);
        }
    }
    void bell(){
        V top={-2.78f,14.12f,31.16f};
        V anchor=top-Y*4.85f;
        chain(top,anchor,12,.066f);
        chain({9.61f,8.2f,31.1f},{9.14f,5.25f,31.24f},8,.061f);
        V low=anchor-Y*3.13f;
        auto band=[&](float y,float h,float r0,float r1,Finish mat){
            drum(low+Y*y,r0,r1,h,mat,28);
        };
        band(0,.15f,1.52f,1.52f,bronze());
        band(.15f,.31f,1.49f,1.13f,iron()*1.04f);
        band(.46f,.11f,1.175f,1.16f,brass());
        band(.57f,.37f,1.144f,1.11f,bronze()*.57f);
        band(.94f,1.26f,1.112f,1.027f,tile()*.51f);
        band(2.2f,.17f,1.083f,1.117f,bronze());
        band(2.37f,.48f,1.102f,.415f,iron());
        band(2.85f,.22f,.451f,.227f,brass());
        disc(low+Y*.573f,X,Z,0,1.119f,mortar()*.36f,26);
        for(int j=0;j<14;++j){
            float phi=tau*j/14;
            V out=pair(phi),side=cross(Y,out);
            V stamp=low+Y*1.6f+out*1.091f;
            disc(stamp,side,Y,.147f,.19f,bronze(),10);
            V heart=stamp+out*.056f;
            tri(heart+Y*.12f,heart-side*.085f,heart+side*.085f,out,brass());
            tri(heart-Y*.12f,heart-side*.085f,heart+side*.085f,out,brass());
            V edge=pair(phi+pi/14);
            V p=low+edge*1.124f+Y*.936f;
            spar(p,p+Y*1.27f-edge*.076f,.027f,.035f,bronze(),5);
            for(int i=0;i<3;++i){
                V n=pair(phi+i*tau/42.f);
                tri(low+n*1.53f+Y*.133f,low+Y*.451f+n*1.171f-side*.082f,
                    low+Y*.451f+n*1.171f+side*.082f,n,bronze());
            }
        }
        // An old offering ribbon on the surviving eave.
        scene.silk.push_back({{8.95f,5.32f,31.24f},X,.376f,2.38f,1});
    }
    void pendulum(float seconds,float dusk){
        V hinge={-2.78f,8.66f,31.16f};
        float angle=.151f*sinf(2.41f*seconds)+.071f*sinf(1.11f*seconds)+dusk*.25f;
        V bob=hinge+(X*sinf(angle)-Y*cosf(angle))*3.06f;
        spar(hinge,bob,.051f,.086f,bronze(),8);
        orb(bob,{.31f,.31f,.31f},brass(),9,5);
        for(int i=0;i<8;++i){
            V end=bob+pair(i*tau/8.f)*.108f-Y*(.78f+.069f*i);
            end.x+=.287f*sinf(seconds*3.04f+i*.21f)-angle;
            spar(bob,end,.029f,.056f,red()*1.4f,4);
        }
    }
    // Four footprints, one central bronze vessel. The fire is a deforming opaque
    // inner flame and several translucent layers added in the light pass.
    void censer(V foot){
        for(int j=0;j<4;++j){
            V d=pair(tau*(j+.5f)/4);
            spar(foot+d*.55f,foot+Y*.78f+d*.37f,.109f,.066f,bronze(),6);
            orb(foot+d*.56f+Y*.11f,{.146f,.128f,.141f},iron(),7,4);
        }
        drum(foot+Y*.39f,.48f,.64f,.35f,iron(),12);
        drum(foot+Y*.74f,.64f,.71f,.15f,bronze(),12);
        drum(foot+Y*.89f,.71f,.87f,.11f,iron(),12);
        drum(foot+Y,.87f,.87f,.091f,brass(),12,true);
        drum(foot+Y*1.093f,.716f,.703f,.033f,ember(),12,true);
        for(int i=0;i<12;++i){
            V dir=pair(i*tau/12);
            V p=foot+dir*.84f+Y*1.06f;
            V offset=cross(dir,Y)*.114f;
            tri(p-offset,p+offset,p+dir*.065f+Y*.26f,dir,bronze());
        }
    }
    void flames(V p,float seconds,float dusk){
        float phase=seconds*6.16f+p.x*.72f;
        for(int i=0;i<13;++i){
            float a=tau*i/13.f;
            V base=p+pair(a)*(.176f+.37f*rnd(i*128+1));
            float age=fract(seconds*1.62f+rnd(i*24+1));
            float size=.032f+.191f*sinf(pi*age);
            float h=.24f+.163f*i/13+.49f*age+.114f*sinf(phase*1.88f+i);
            V rise=Y*h+X*(age*.218f)+Z*(.086f*sinf(phase*1.54f+i));
            auto path=[&](float f){
                return base+rise*f+X*(.096f*f*sinf(phase+2.9f*f+i)+dusk*f*f*.31f);
            };
            Finish mat(mix({1,.32f,.048f},{1,.064f,.015f},age),.03f,.71f,2.53f+1.6f*(1.f-age));
            sweep(path,[&](float f){return size*(1.f-f);},Z,mat,4,4);
        }
        for(int i=0;i<9;++i){
            float a=tau*i/9;
            V dir=pair(a);
            float h=.71f+.43f*sinf(phase*.82f+i);
            spar(p+dir*.31f,p+Y*h+dir*.17f+X*.087f,.21f,0,ember(),5);
        }
    }

    // Water-polished shelves with a few hanging vines. Leaves stay subtle in the
    // middle distance and soften the horizontal and vertical breaks in the rock.
    void wetBanks(){
        for(const auto& stream:scene.falls){
            V out=unit(cross(stream.side,Y));
            for(float edge:{-1.f,1.f}){
                V tangent=stream.side*edge;
                V ledge=stream.lip+tangent*(stream.width*.5f);
                for(int j=0;j<24;++j){
                    float across=range(.217f,2.93f);
                    float radius=range(.26f,.89f);
                    float sink=range(-.17f,1.36f);
                    V p=ledge+tangent*across+out*range(-.68f,.44f)-Y*sink;
                    V root=p-out*1.31f-Y*range(1.84f,4.6f);
                    spar(root,p,radius*1.27f,radius*.79f,Finish(V{.114f,.129f,.115f}),5);
                    boulder(p,{radius*1.28f,radius*.73f,radius},++seq,.81f);
                    if(j%3==0)needles(p+Y*radius*.71f,radius,radius*.86f,Finish(V{.037f,.118f,.072f}),1,false);
                }
                for(int j=0;j<12;++j){
                    float f=rand01();
                    V top=ledge+tangent*(.28f+f*2.15f)+out*.36f;
                    float h=range(1.0f,5.f);
                    V base=top;
                    for(int i=0;i<9;++i){
                        V q=top-Y*(h*(i+1)/9)+out*(.246f*sinf((i+1)*.52f))+
                            tangent*(.15f*sinf(f*6.f+i*.61f));
                        V side=tangent*range(.034f,.141f);
                        Finish green({.066f,.141f,.071f},0,.93f);
                        face(base+side,base-side,q-side*.67f,q+side*.67f,out,green,.81f,.82f,1.16f,1.19f);
                        tri(base,q-side*2.23f,q,out,green*1.43f);
                        tri(base,q+side*2.66f,q,out,green*1.07f);
                        base=q;
                    }
                }
            }
        }
    }
};
