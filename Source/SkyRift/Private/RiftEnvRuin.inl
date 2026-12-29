// Inside Stage, distances in metres. Only duel time drives the rupture.
void hangingPines(float age){
    // At 135 metres, between the hall and the distant mountains. Each half
    // has its own cap, cut face and pine, sharing a broken edge until impact.
    const V out=front(.105f),side=cross(out,Y),shelf=out*135.f+Y*66.f;
    if(!TempleArt::inView(u,shelf+Y*8.f,shelf-Y*22.f,21.f))return;
    TempleArt rock(body,templeWorld);
    const float apart=sstep(0,.72f,age);
    const float heat=apart*(1.f-.88f*sstep(.43f,2.52f,age));
    for(float sign:{-1.f,1.f}){
        const float turn=sign*apart*(sign<0?.29f:.49f);
        const V across=side*cosf(turn)-Y*sinf(turn),up=Y*cosf(turn)+side*sinf(turn);
        const V root=shelf+side*(4.73f*apart*sign)+Y*((sign<0?1.95f:-5.72f)*apart);
        const float extent=sign<0?13.2f:10.72f;
        const auto place=[&](float x,float y,float z){return root+across*x+up*y+out*z;};
        const TempleArt::Finish raw({.112f,.138f,.17f},.11f,.86f,.29f*apart);
        const TempleArt::Finish moss({.071f,.126f,.087f},.07f,.79f,.24f*apart);
        const TempleArt::Finish breakage({.47f,.186f,.067f},.15f,.67f,heat+.24f*apart);
        constexpr int edges=13;
        constexpr float depth[]={0,1.37f,3.54f,5.63f,10.32f,14.f};
        constexpr float mass[]={.86f,1.f,.72f,.81f,.46f,.09f};
        constexpr float joint[]={0,.33f,-.41f,-.16f,-.81f,.57f};
        V ring[2][edges+1];
        for(int j=0;j<6;++j){
            auto& upper=ring[1-j%2];
            auto& lower=ring[j%2];
            for(int i=0;i<=edges;++i){
                const int key=i*57+(sign<0?8:33);
                const float a=pi*(float(i)/edges-.5f);
                const float size=(i==0||i==edges)?1.f:.77f+.31f*rnd(key)+.12f*rnd(key+j);
                const float width=mass[j]*size;
                lower[i]=place(joint[j]+sign*width*extent*cosf(a),
                               -depth[j]+.94f*(size-1),7.42f*width*sinf(a));
                if(!i)continue;
                if(j==0){
                    rock.tri(root,lower[i-1],lower[i],up,moss,.79f,.91f,1.15f);
                    if(i<=edges/2&&apart>0){
                        TempleArt::Finish rim({.2f,.34f,.49f},.13f,.64f,.59f*apart);
                        rock.spar(lower[i-1],lower[i],.091f,.135f,rim,3);
                    }
                }
                else {
                    V normal=across*(sign*cosf(a))+out*sinf(a)-up*.31f;
                    rock.face(upper[i-1],upper[i],lower[i],lower[i-1],normal,
                              raw*(.64f+.41f*rnd(key+9)),1.18f,.91f,.64f,.7f);
                    if(j==5)rock.tri(lower[i-1],lower[i],root-up*14.19f,-up,raw*.47f);
                }
            }
            if(j){
                rock.face(upper[0],upper[edges],lower[edges],lower[0],across*(-sign),raw*.61f);
                if(apart>0)rock.spar(upper[0],lower[0],.21f,.113f,breakage,4);
            }
        }
        // The undercut strata shed thin slivers on the windward edge.
        for(int j=0;j<9;++j){
            const float size=1.f+.29f*rnd(j);
            const V p=place(sign*extent*(.16f+.64f*rnd(j+1)),-3.74f,-3.52f*rnd(j+2));
            rock.spar(p,p-up*(size*(3.f+4.72f*rnd(j+3)))-across*sign,
                      size,.04f,raw*(.73f+.39f*rnd(j+4)),4);
        }
        const auto base=place(sign*extent*.36f,-.41f,0);
        const auto tip=base+up*(sign<0?6.41f:4.59f)-across*1.72f;
        rock.spar(base,tip,.45f,.13f,TempleArt::timber(),5);
        for(int j=0;j<5;++j){
            const auto fork=mix(base,tip,.29f+.155f*j);
            const auto end=fork+up*.86f+across*(j==4?0:(j%2?1.f:-1.f)*(3.32f-.41f*j));
            rock.spar(fork,end,.16f,.083f,TempleArt::timber(),4);
            rock.needles(end,2.46f-.18f*j,1.53f,moss*.58f,0,false);
        }
    }
    if(apart>0)for(int j=0;j<24;++j){
        const float fall=std::max(0.f,age+.13f-.69f*rnd(j+81));
        if(fall>2.42f)continue;
        const V p=shelf-Y*(2.62f+5.33f*rnd(j+111)+fall*fall*4.9f)
                 +side*(apart*(rnd(j+15)-.45f)*8.f)-out*fall;
        const float size=apart*(.11f+.6f*rnd(j+5))*sstep(2.42f,1.81f,fall);
        rock.spar(p,p+(side*sinf(j+fall*4)+Y)*size*1.68f,size,0,TempleArt::slate(),4);
    }
}

void scorchedCourt(TempleArt& art,const Duel& g,float seconds,float age){
    // Intersect the actual strike axis with the courtyard. The dark torn
    // shoulders survive after the separate Rainstone emissive has cooled.
    V along=unit(flat(g.finalDir));
    if(len(along)<.9f)along=g.pf;
    const V side=cross(along,Y);
    const V centre=side*dot(side,g.player);
    const float half=sqrtf(std::max(1.f,sq(18.14f)-dot(centre,centre)));
    if(!TempleArt::inView(u,centre-along*half,centre+along*half,4.2f))return;
    const float heat=sstep(0,.17f,age)*(1.f-.94f*sstep(.23f,2.72f,age));
    const TempleArt::Finish carbon({.013f,.017f,.028f},.12f,.88f);
    const TempleArt::Finish core(mix({.129f,.046f,.031f},{.81f,.199f,.031f},heat),.06f,.46f,heat*1.3f);
    const TempleArt::Finish slate({.103f,.116f,.134f},.054f,.66f);
    V last{},lastWidth{};
    for(int i=0;i<=83;++i){
        const int seed=i*38+5;
        const float width=.036f+.167f*rnd(seed);
        const float advance=sstep(0,.15f,age-.0018f*i);
        if(advance<=0)break;
        const float x=lerp(half,-half,i/83.f);
        const V p=centre+along*x+side*(.35f*(rnd(seed+1)-.5f)+.087f*sinf(1.16f*x))+Y*.011f;
        const V w=side*(width*advance);
        if(i>0){
            art.face(last-lastWidth,last+lastWidth,p+w,p-w,Y,carbon);
            if(rnd(seed+5)<heat+.31f)art.face(last-lastWidth*.14f+Y*.006f,last+lastWidth*.21f+Y*.006f,
                                             p+w*.13f+Y*.006f,p-w*.22f+Y*.006f,Y,core);
            const float sign=rnd(seed+3)>.5f?1.f:-1.f;
            const V lip=p+w*sign+Y*(.156f*advance*rnd(seed+2));
            const V anchor=last+lastWidth*sign;
            const V foot=p+side*(sign*width*(1.82f+1.56f*rnd(seed+4)))-along*(.19f*rnd(seed+12));
            art.tri(lip,foot,anchor,Y,slate,1.44f,.67f,.96f);
            art.tri(lip,p,anchor,Y,carbon);
            if(rnd(seed+14)>.46f){
                const V fault=foot+along*(.42f+.18f*rnd(seed+9));
                art.tri(anchor,fault,foot,Y,slate,.93f,1.02f,.63f);
                art.tri(lip,foot,p,Y,slate,.78f,.42f,.17f);
            }
            if(i%4==2&&fabsf(x)<half-2.8f){
                V from=p;
                for(int j=0;j<5;++j){
                    const V branch=side*(i%8==2?1.f:-1.f);
                    const V to=from+(branch*(.14f+.61f*rnd(seed+j+5))
                                   +along*(.67f*rnd(seed+j+11)-.45f))*advance;
                    const V rim=along*((5-j)*.009f);
                    art.face(from-rim,from+rim,to+rim*.6f,to-rim*.6f,Y,carbon);
                    from=to;
                }
            }
        }
        last=p;lastWidth=w;
    }
    if(age<1.38f)return;
    const float density=sstep(1.38f,2.17f,age);
    for(int i=0;i<206;++i){
        // Fine, curled flakes travel off the fissure and cross the hovering
        // player. Keep them out of the near plane and the portrait cuts.
        const int k=i*131+42;
        const float f=TempleArt::fract(rnd(k)+seconds*(.053f+.11f*rnd(k+2)));
        const float a=seconds*(.69f+.59f*rnd(k+3))+i;
        const V p=centre+along*((2*rnd(k+4)-1)*half)+Y*(f*12.f)
                 +side*(f*(14.f*rnd(k+5)-5.8f)+1.2f*sinf(a));
        if(!TempleArt::inView(u,p,p,.1f))continue;
        float size=(.017f+.044f*rnd(k+6))*density*sstep(0,.17f,f)*sstep(1,.76f,f)
                  *sstep(3.f,6.f,len(p-u.eye));
        const auto tint=i%7?TempleArt::Finish({.36f,.42f,.51f},0,.81f,.17f+.82f*rnd(k+7))
                           :TempleArt::Finish({.83f,.285f,.081f},0,.55f,1.34f);
        const auto x=pair(a)*size,y=(Y+pair(a+1.4f)*.38f)*(size*1.69f);
        const V curl=cross(unit(x),Y)*(.41f*size);
        art.face(p-x,p-y*.53f+curl,p+x*.67f,p+y,-u.forward,tint,.4f,.91f,1.f,.67f);
    }
}
