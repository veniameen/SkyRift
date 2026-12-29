// Faults in the air. Distances are world metres and the coordinates belong to
// the strike, never to the current camera or the victim after the knockback.
// The lip carries the distortion pass. The recessed cut and reflected shards
// write depth so a sleeve, weapon or projectile can actually pass in front.
// Measure x from the contact, not from either travelling tip. Sharing this
// path keeps the roots of secondary cracks welded to the main glass.
static float faultNoise(int seed,float x){
    const float h=x*16.f;
    const int n=int(floorf(h));
    return lerp(rnd(seed+n),rnd(seed+n+1),h-n)-.5f;
}
static V faultPath(V origin,V along,V back,float extent,float radius,float x,int seed){
    const float bend=.56f*sinf(6.f*x)+.85f*(faultNoise(seed,x)-faultNoise(seed,0.f));
    return origin+along*(x*extent)+cross(along,back)*(radius*bend)+back*(.097f*x*x*extent);
}
static float faultLimit(V along,int seed,float front,float time,int side){
    const float bias=(dot(along,Y)>=0?1.f:-1.f)*(.16f+.15f*rnd(seed+330));
    const float trail=bias*side<0?.56f+.44f*sstep(.01f,.148f,time):1.f;
    return front*(1.f+bias*side)*trail;
}
void faultLine(V origin,V along,V back,float extent,float aperture,float time,
               float front,float close,V dye,V core,int seed,bool main){
    if(front<=.005f||close<=.003f||extent<.03f)return;
    const V up=unit(cross(along,back));
    if(dot(up,up)<.5f)return;
    const float thickness=aperture*close;
    const float reach=extent*front;
    // The advancing edge outruns the return stroke. A hero cut and a
    // counter cut lead with opposite ends. The centre remains at x=0.
    const float lo=main?-faultLimit(along,seed,front,time,-1):-front;
    const float hi=main?faultLimit(along,seed,front,time,1):front;
    auto travel=[&](float h){return lerp(lo,hi,h);};
    const float init=expf(-time*12.7f);
    const float glow=close*(.41f+1.79f*init);
    const V reflected=mix(dye,V{.29f,.42f,1.f},.79f);
    const int count=main?32:10;
    // Sample the fixed fracture in local space. Only the two tips extend,
    // so a fork or a broken facet stays attached as the wave travels.
    auto split=[&](float x){return faultNoise(seed,x);};
    auto spine=[&](float x){
        if(main)return faultPath(origin,along,back,extent,aperture,x,seed);
        const float r=.5f+.5f*x;
        return origin+along*(x*extent)+up*(aperture*r*(.61f*sinf(11*x)+1.4f*split(x)))
                     +back*(.076f*r*r*extent);
    };
    auto gap=[&](float x){
        const float taper=sat(1.f-sq(x/(x<0?lo:hi)));
        const float rough=.82f+.78f*split(-x)+.17f*sinf(21.f*x+5*time);
        return thickness*taper*rough;
    };
    auto edge=[&](float x,float sign){
        return spine(x)+(up*sign-back*(.36f+.21f*sign))*gap(x);
    };
    // Exposed sides, from a cold black centre to a narrow hot mineral lip.
    // Low specular at the centre avoids a bright grey patch under sun.
    const V voidColor{.001f,.002f,.006f};
    for(int i=0;i<=count;++i){
        const float x=i==0?lo:i==count?hi:(2.f*i/count-1.f)*(main?1.32f:1.f);
        if(i>0&&i<count&&(x<=lo||x>=hi))continue;
        const int row=int(debris.v.size());
        const V p=spine(x);
        for(int j=-2;j<=2;++j){
            const float sign=j<0?-1.f:1.f;
            const bool outer=abs(j)==2;
            const V shade=sign>0?dye:reflected;
            const float scatter=.27f+.73f*rnd(seed+77*i+j);
            const V color=outer?shade*(.081f+.32f*scatter):voidColor;
            const V point=j?mix(p,edge(x,sign),outer?1.f:.74f):p+back*gap(x)*.69f;
            const V normal=unit(-back-up*(sign*(outer?.3f:1.04f)));
            debris.v.push_back({point,normal,color,outer?.49f:.98f,outer?.38f:.84f,
                                outer?glow*(.21f+scatter):0.f});
        }
        if(i)joinRows(debris,row-5,row,4);
    }
    if(!main){
        lightTrace(count,[&](float h){return edge(front*(2*h-1),1);},
                   aperture*.72f,core*(glow*1.72f));
        return;
    }
    for(int sign:{-1,1}){
        auto rim=[&](float h){return edge(travel(h),float(sign))-back*.006f;};
        const V hue=sign>0?dye:reflected;
        // Thin prismatic edge. Only one side carries a hot capillary to
        // separate the two faces instead of outlining an opaque ellipse.
        auto pressure=[&](float h){
            return std::max(.03f,.64f+.40f*sinf(31*h+time*8.f)+.68f*split(travel(h)));
        };
        const float edgeLight=sign>0?1.f:lerp(1.f,.48f,sstep(.035f,.138f,time));
        brushTrace(count,rim,aperture*.37f,sign>0?core*(glow*2.85f):hue*(glow*1.92f*edgeLight),
                   .05f,.07f,pressure);
        fringe(count,rim,[&](float h){
            return up*(thickness*(1.71f+1.57f*pressure(h)));
        },hue*(glow*1.51f*edgeLight));
        // Fine curls shed from the compressed edge a beat after the
        // flash. Float them off the lip rather than filling the black core.
        const float shed=close*sstep(.013f,.115f,time)*sstep(.58f,.24f,time);
        if(shed>.02f)for(int j=0;j<4;++j){
            const int k=seed+sign*181+41*j;
            const float root=(j%2?-1.f:1.f)*(.08f+.42f*rnd(k));
            const float length=(.17f+.35f*rnd(k+2))*(root<0?-1.f:1.f);
            const float head=std::clamp(root+length*(.55f+time*1.6f),lo,hi);
            if(root<lo||root>hi||fabsf(head-root)<.04f)continue;
            const float angle=tau*rnd(k+1)+time*8.f;
            const float lift=aperture*(1.9f+3.1f*rnd(k+3))*sstep(.02f,.32f,time);
            auto curl=[&](float h){
                const float a=angle+6.6f*h;
                const float v=lift*h*(1.2f+.39f*sinf(a));
                return edge(lerp(root,head,h),float(sign))+
                       (up*sign+back*(.41f*cosf(a)))*v;
            };
            const float stroke=aperture*(.038f+.061f*rnd(k+4));
            lightTrace(11,curl,stroke,mix(hue,core,.24f)*(shed*2.52f),.47f);
            if(j==0)fringe(9,curl,[&](float h){return up*(sign*lift*(.26f+.31f*h));},
                            hue*(shed*.84f),.12f);
        }
        // The soft air pass displaces scenery just outside the seam.
        // Let it blow out, then settle before the aperture closes.
        if(time<.37f){
            const float density=sstep(.37f,.14f,time);
            for(int i=0;i<=count;++i){
                const float f=float(i)/count;
                const V p=rim(f);
                const float w=sinf(pi*f)*(1.43f+1.27f*pressure(f)+2.57f*time)*thickness;
                const int row=int(airLens.v.size());
                for(int k=0;k<3;++k){
                    const float b=.5f*k;
                    const V n=unit(-back+up*(sign*(.94f+b)));
                    airLens.v.push_back({p+(up*sign+back*.27f)*(w*b),n,hue*.91f,
                                         f,b,0,density*(1.f-b)});
                }
                if(i)joinRows(airLens,row-3,row,2);
            }
        }
        // Torn glass peels off the lips and then falls back into the cut.
        // A shard has a broad mirrored plane and one broken edge, no solid
        // pyramid. A few dark fragments should survive the primary flash.
        for(int i=1;i<=13;++i){
            const int k=seed+sign*733+i*53;
            const float x=1.69f*(rnd(k)-.5f);
            const float life=sat((time-.06f*fabsf(x)-.055f*rnd(k+9))/
                                 (.31f+.38f*rnd(k+1)));
            if(x<lo||x>hi||life<=0||life>=1)continue;
            const float peel=sinf(pi*life);
            const V away=(up*sign+back*(.71f-rnd(k+2))+along*(.35f*x+.17f));
            const V mid=edge(x,float(sign))+away*((.08f+.44f*rnd(k+3))*reach*peel)
                      -Y*(.21f*life*life);
            const float size=(.016f+.079f*sq(rnd(k+6)))*reach*peel*close;
            const float spin=rnd(k+15)*tau+life*6.71f;
            const V axis=(along+away*(.56f*sinf(spin)))*size;
            const V across=(up*cosf(spin)+back*sinf(spin))*(size*.39f);
            const V n=unit(cross(axis,across));
            const float gleam=powf(sat(dot(n,unit(u.sun+unit(u.eye-mid)))),12.f);
            const V tint=reflected*(.064f+.62f*gleam);
            const int base=int(debris.v.size());
            debris.v.push_back({mid-axis,n,tint,.93f,.2f,.15f});
            debris.v.push_back({mid+across,n,core*.32f,.92f,.15f,.33f+2.7f*gleam});
            debris.v.push_back({mid+axis-across*.71f,n,tint,.91f,.18f,.18f});
            debris.tri(base,base+1,base+2);
            if(i%3==0||gleam>.31f)
                spot(mid+across,4.f*fxPixel(mid),core*(peel*(.86f+3.f*gleam)));
        }
    }
    if(time<.14f){
        // The longitudinal flash is brief. Opening the dark centre as the
        // light dies makes the space behind the strike stay visibly split.
        const float burn=sstep(.14f,.011f,time);
        lightTrace(19,[&](float f){
            return spine(travel(f))-back*(thickness+.035f);
        },aperture*(.28f+.47f*burn),core*(5.2f*burn));
    }
}

// Two delayed billows on the impact plane. A low shock skirt travels on
// the tiles only if the moving front actually touches the court.
void rendWake(V c,V along,V back,float age,float strength,V dye,int seed){
    if(age<.036f||age>1.47f)return;
    const float puff=sstep(.038f,.22f,age)*sstep(1.47f,.29f,age)*strength;
    const float advance=1.f-expf(-age*4.05f);
    const V ash=mix({.26f,.19f,.15f},{.093f,.092f,.15f},u.twilight);
    for(int j:{-1,1})for(int i=0;i<5;++i){
        const int k=seed+17*i+347*j;
        const float r=rnd(k);
        const float dist=.27f+.27f*i+.24f*r;
        V mid=c+along*(dist*j*advance*strength)+back*(.51f+advance*.61f)
             +Y*((age+.16f)*(.36f+.69f*r)-.21f);
        if(mid.y<.03f)continue;
        const float size=(.14f+.29f*r+.33f*age)*strength;
        const V light=ash*.64f+dye*(.37f*expf(-age*4.9f));
        mist(mid,1.42f*size,size,light,puff*(.66f+.48f*r),r+age*.061f);
        if(i%2==0){
            V cap=mid+Y*(.41f*size)+along*(j*.16f*size);
            mist(cap,.81f*size,.84f*size,light*1.57f,puff*.79f,r-age*.09f);
        }
    }
    if(c.y>2.08f||len(flat(c))>13.8f)return;
    const float dt=age-c.y*.056f;
    if(dt<0)return;
    const V root=flat(c)+Y*.037f;
    const V side=cross(back,Y);
    const float skirt=strength*sstep(.0f,.135f,dt)*sstep(1.29f,.37f,dt);
    if(skirt<.007f)return;
    // The wider dust skirt belongs to courtAir. Keep this tight row next
    // to the fracture and let the fourth lifting rock set off a second puff.
    for(int j:{-1,1})for(int i=0;i<4;++i){
        const int k=seed+173*j+31*i;
        const float r=rnd(k);
        const V sweep=side*(j*(.63f+.86f*r))+back*(rnd(k+1)*1.62f-.41f);
        const V mid=root+sweep*((1.f-expf(-4.81f*dt))*.74f*strength);
        if(len(mid)>14.f)continue;
        const float s=(.23f+.41f*r+.29f*dt)*strength;
        mist(mid+Y*(.081f+dt*.23f),s*1.39f,s*(.42f+.43f*dt),
             ash+dye*(.18f*skirt),skirt*(.42f+.38f*r),r+.15f*dt);
        // Ballistic arc, then one smaller bounce and a dust catch.
        const float speed=(1.34f+2.35f*rnd(k+2))*strength;
        const float rest=dt-speed/4.9f;
        const float y=rest<=0?dt*(speed-4.9f*dt):rest*(.31f*speed-4.9f*rest);
        if(y>0)crustChip(mid+Y*y,rot({dt*(5+i),r*tau,dt*11.f}),
                            (.019f+.039f*r)*skirt,.19f*expf(-dt*5.f),k);
        if(i==3&&rest>0&&rest<.31f)
            mist(mid,.23f,.18f,ash,.68f*skirt*sstep(.31f,0,rest),r-.13f*rest);
    }
}

// A narrow flash travels down the hot lip. The two sides of the wake
// fold in opposite directions and trail the advancing tip. Keep the
// middle dark as the flash recedes and the planes of the rift separate.
void faultPlume(V centre,V along,V back,float extent,float width,float age,float open,
                V dye,V core,int seed,bool wide){
    if(age<.005f||age>.58f)return;
    const V up=unit(cross(along,back));
    const float flash=sstep(.24f,.046f,age);
    if(flash>.01f){
        const float a=-faultLimit(along,seed,open,age,-1);
        const float b=faultLimit(along,seed,open,age,1);
        auto hot=[&](float h){
            const float x=lerp(a,b,h);
            return faultPath(centre,along,back,extent,width,x,seed)
                 +(up-back*.65f)*(width*.92f*sinf(pi*h));
        };
        fringe(28,hot,[&](float h){return up*(width*(4.2f+.83f*sinf(h*26+age*18)));},
               dye*(flash*4.8f));
        lightTrace(32,hot,width*.27f,core*(flash*5.2f),.11f,.07f);
    }
    for(int j:{-1,1})for(int i=0;i<5;i++){
        const int k=seed+273*j+137*i;
        const float x=(i-2.f)*.31f+.22f*(rnd(k)-.5f);
        const float dt=age-.086f*fabsf(x)-.042f*rnd(k+9);
        if(dt<=0||fabsf(x)>faultLimit(along,seed,open,age,x<0?-1:1))continue;
        const float pulse=sstep(0,.071f,dt)*sstep(.46f,.106f,dt);
        if(pulse<.018f)continue;
        const V p=faultPath(centre,along,back,extent,width,x,seed)+up*(width*j);
        if(p.y<.03f)continue;
        const float lift=(wide?1.29f:.97f)*(.52f+.83f*rnd(k+1))*(1-expf(-dt*9.f));
        const float curl=(x<0?-1.f:1.f)*(.49f+.92f*rnd(k+3));
        const float phase=tau*rnd(k+11)-7.2f*dt;
        auto veil=[&](float h){
            const float spin=h*8.6f+phase;
            const float w=sinf(spin)+.36f*sinf(2.42f*spin+1.f);
            return p+(up*(j*(.77f+.21f*w))+along*(curl*(.74f-h)+.18f*cosf(spin))
                       +back*(.42f+.18f*w))*(h*lift);
        };
        const float heat=pulse*(.66f+.48f*rnd(k+4));
        fringe(15,veil,[&](float h){
            return (along+up*(.36f*sinf(9*h+phase)))*(.23f*lift*(1.3f-h));
        },dye*(heat*2.7f),.03f);
        lightTrace(15,veil,.008f,mix(dye,core,.19f)*(heat*1.85f),.66f);
        const V smoke=veil(.62f)+back*.38f;
        mist(smoke,.59f*lift,.74f*lift,dye*(.81f*heat)+V{.091f,.055f,.069f},
             heat*.76f,rnd(k+2)+dt*.22f);
    }
}

void rendAir(V c,V headingDir,float age,V hue,V light,float weight,int seed,
             bool enemy,bool crossCut,bool wide=false){
    if(age<0||age>1.47f||weight<.03f)return;
    V back=unit(flat(headingDir))*(enemy?-1.f:1.f);
    if(len(back)<.5f)back=-Z;
    const V side=cross(back,Y);
    // The upper end of a charged cut rakes diagonally into the distance.
    const float tilt=wide?.024f:(enemy?-.43f:crossCut?.83f:(seed%2?.54f:-.38f));
    const V along=unit(side+Y*tilt);
    const V normal=unit(cross(along,back));
    // Once the last millimetres are sub-pixel, let the existing wisps carry
    // the decay. This also keeps an offscreen strike away from the split lens.
    if(!TempleArt::inView(u,c,c,(wide?6.7f:4.08f)*weight+1.f))return;
    const float duration=wide?.71f:crossCut?.92f:.53f;
    const float f=age/duration;
    const float open=.075f+.925f*sstep(0,.18f,f);
    const float close=sstep(1.f,.26f,f);
    const float extent=(wide?5.1f:2.08f)*weight;
    const float aperture=(wide?.119f:.093f)*weight;
    // At 72:49 the impulse starts at the hands. The broad part of the
    // fracture then recedes behind the silhouettes over three frames.
    const V centre=c+back*(wide?.044f:.47f*sstep(.0f,.109f,age));
    const float load=sstep(-.037f,.13f,f)*close;
    rendWake(c,along,back,age,weight,hue,seed);
    if(aperture*load*close<fxPixel(centre)*.36f)return;
    if(wide){
        const float trailing=lerp(1.f,.27f,sstep(.053f,.18f,age));
        hue=hue*trailing;
        light=light*trailing;
    }
    faultLine(centre,along,back,extent,aperture*load,age,open,close,hue,light,seed,true);
    if(crossCut||wide)faultPlume(centre,along,back,extent,aperture*load,age,open,hue,light,seed,wide);
    // Fissures do not grow as radial spokes. Follow the moving tip and
    // split first on the compressed side, then at two staggered bends.
    if(crossCut||wide)for(int j=0;j<5;++j){
        const int key=seed+63*j;
        const int sideSign=j%2?-1:1;
        const float x=sideSign*faultLimit(along,seed,1.f,.15f,sideSign)*(.15f+.61f*rnd(key));
        const float phase=f-.163f*fabsf(x)-.027f*j;
        if(phase<=0||fabsf(x)>faultLimit(along,seed,open,age,sideSign)||phase>.51f)continue;
        const float lift=j%2==0?1.f:-1.f;
        const V root=faultPath(centre,along,back,extent,aperture*load,x,seed);
        const V tangent=unit(along*((x<0?-1.f:1.f)*(.53f+rnd(key+5)))+
                             normal*(lift*(.51f+.64f*rnd(key+6))));
        const float reach=extent*(.27f+.28f*rnd(key+1));
        // Grow one way from the branch point; preserve the root.
        const float advance=reach*sstep(.0f,.168f,phase);
        const V mid=root+tangent*(.5f*advance);
        faultLine(mid,tangent,back,advance*.5f,aperture*.31f,age,1.f,
                  sstep(.51f,.18f,phase),hue,light,key,false);
    }
    const float impulse=expf(-age*10.f);
    if(impulse<.018f)return;
    for(int i=0;i<(crossCut?17:8);++i){
        const int k=seed+101*i;
        const float a=rnd(k)*tau;
        const V ray=along*cosf(a)+normal*(.68f*sinf(a))+back*(rnd(k+2)-.43f);
        const float reach=(.49f+1.51f*rnd(k+1))*weight;
        const V start=c+ray*(age*reach*4.f);
        const V end=start+ray*(reach*(.32f+age*2.93f));
        const V tint=mix(hue,light,rnd(k+4));
        auto streak=[&](float h){return mix(start,end,h);};
        if(i%3==1){
            fringe(5,streak,[&](float h){return unit(cross(ray,back))*(weight*(.156f+.23f*h));},
                   hue*(impulse*3.94f),.031f);
        }
        lightTrace(3,streak,weight*(.011f+.017f*rnd(k+3)),tint*(impulse*3.57f),.93f);
    }
}
