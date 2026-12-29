void slipstream(const Duel& g,bool rival){
    const V root=rival?g.enemy:g.player;
    const V forward=rival?g.ef:g.pf;
    const float age=g.t-g.dashAt;
    const float burst=rival?0.f:sstep(0,.098f,age)*sstep(.68f,.36f,age);
    const V drift=rival?g.foeVelocity:g.velocity+g.rollDir*(8.62f*g.dash())+
        Y*(g.jumping?g.jumpVelocity:g.altitudeVelocity);
    const float air=sstep(.04f,.86f,root.y)*(rival?1.f:g.jumping?.22f:1.f);
    const float rush=sstep(1.6f,7.f,len(drift));
    const float power=std::max(burst,air*(.078f+.92f*rush))*(rival?.64f:1.f);
    if(power<.013f||dot(root+Y-u.eye,u.forward)<.55f)return;
    const size_t mist=silk.v.size(),sparks=fx.v.size();
    const V side=cross(forward,Y),tint=rival?cinnabar:sunGold;
    const V edge=mix(tint,rival?porcelain:hotPearl,.64f);
    // Reconstruct from the simulation snapshot. The dust event holds the
    // real takeoff position, even on a seek, through a turn or at a wall.
    // Integrate the same smoothed speed envelope as Duel::dash().
    auto distance=[](float sec){
        auto ramp=[](float h){h=sat(h);return h*h*h*(1.f-.5f*h);};
        return 8.62f*(.084f*ramp(sec/.084f)+std::clamp(sec-.084f,0.f,.276f)+
                       .21f*(.5f-ramp((.57f-sec)/.21f)));
    };
    V travelled=g.rollDir*distance(age);
    if(burst>0.f){
        for(const Burst& event:g.bursts)if(event.kind==FX::Dust&&event.at==g.dashAt&&
                dot(event.dir,g.rollDir)>.99f){travelled=root-event.pos;break;}
    }
    const float horizon=lerp(.18f,.43f,std::max(burst,rush));
    // 74:24.11. Two offset, tapering banks with fine threads escaping a
    // faint broad veil. The body line narrows as the leading foot rises.
    for(int s:{-1,1}){
        const float seed=s>0?1.37f:3.64f;
        const float duration=horizon*(s>0?1.f:.82f);
        const float reach=lerp(duration,std::min(duration,std::max(0.f,age)),burst);
        std::array<V,13> spine{};
        for(int i=0;i<=12;++i){
            const float h=i/12.f;
            const float delay=h*reach;
            const float portion=sat((distance(age)-distance(age-delay))/std::max(.002f,distance(age)));
            V p=root-mix(drift*delay,travelled*portion,burst);
            if(!rival&&g.jumping)p.y-=.5f*21.6f*delay*delay;
            p+=side*(s*(.16f+.28f*h+.16f*h*sinf(seed+3.1f*g.t-3.f*h)));
            p+=Y*(.22f+burst*(s>0?.77f:.32f)+h*(.081f*sinf(4.f*g.t+seed-5.f*h)-.45f*air));
            p+=-forward*(h*(.34f+.21f*(1.f-rush)));
            p.y=std::max(.055f,p.y);
            spine[i]=p;
        }
        for(int j=0;j<3;++j){
            auto at=[&](float h){
                const int k=std::min(11,int(12.f*h));
                const float f=seed+3.f*j+4.1f*g.t-h*(4.8f+1.6f*j);
                return mix(spine[k],spine[k+1],12.f*h-k)+
                       (side*cosf(f)+Y*(.72f*sinf(f)))*(j*(.014f+.053f*h));
            };
            if(!j)fringe(12,at,[&](float h){return (side+Y*(.46f*s))*(.046f+.061f*sinf(pi*h));},
                         tint*(.78f*power),.08f);
            brushTrace(12,at,j?.006f:.014f,(j?tint:edge)*(power*(j?1.78f:3.12f)),.19f,0.f,
                       [j](float h){return (1.f-.69f*h)*(.86f+.14f*cosf(13.f*h+j));});
            const float k=fmodf(.27f*j+seed+2.31f*g.t,1.f);
            mote(at(k),at(std::min(1.f,k+.03f))-at(std::max(0.f,k-.03f)),
                 (.035f+.079f*rush)*sinf(k*pi),.013f,edge*(power*2.7f*sinf(k*pi)));
        }
    }
    for(V eyes:{hero.eyes,boss.eyes}){
        clearSilhouette(mist,eyes,.05f);
        clearLight(sparks,eyes,.05f);
    }
}

// Downwash carries grains radially outwards. Keep the centre under the
// boots open and let gravity settle the grains individually.
void footWash(V at,float age,float force){
    if(age<0||age>=.52f)return;
    const V p=flat(at)+Y*.026f;
    floorGlint(p,.49f,.65f,sunGold*(.21f*force*expf(-14.f*age)));
    for(int i=1;i<=16;++i){
        const float span=.22f+.30f*rnd(i*71),h=sat(age/span);
        if(h>=1.f)continue;
        const V out=pair(2.4f*i+.46f*rnd(317*i));
        const V q=p+out*(.225f+force*(.31f+.86f*rnd(i*19))*h*(2.f-h))+
                  Y*((.15f+.73f*rnd(57*i))*h*(1.f-h));
        const float glow=force*sstep(1,.12f,h);
        if(i%3==0)spot(q,.15f*(.67f+h),V{.17f,.125f,.089f}*glow,.042f);
        mote(q,out+Y*(.55f-h),.076f*(1.f-h),.014f,porcelain*(1.12f*glow));
    }
}
