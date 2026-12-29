// Inside Stage. Translucent air is kept out of the magic mesh so that dust
// attenuates the background and receives a depth fade at the floor.
Mesh riverMist;
void mist(V p,float w,float h,V light,float amount,float seed){
    if(amount<.004f || dot(p-u.eye,u.forward)<.4f || len(p-u.eye)<1.3f ||
       !TempleArt::inView(u,p-Y*h,p+Y*h,w))return;
    const V x=u.right*w,y=Y*h;
    auto vertex=[&](float a,float b){
        return Vert{p+x*a+y*b,{a,b,seed},light};
    };
    // RefreshMesh carries opacity as the HDR scale only for the air pass.
    int first=int(riverMist.v.size());
    riverMist.quad(vertex(-1,-1),vertex(1,-1),vertex(1,1),vertex(-1,1));
    for(int k=first;k<first+4;++k)riverMist.v[k].glow=amount;
}

void displacedStone(TempleArt& art,V source,float age,float strength,int count){
    if(age<0||age>1.5f||source.y>2.7f)return;
    source.y=.025f;
    const float falloff=sstep(1.43f,.28f,age);
    const V scatter=mix({.19f,.17f,.142f},{.058f,.059f,.105f},u.twilight);
    for(int i=0;i<count;++i){
        const unsigned k=733*i+101;
        const V out=pair(tau*(i+rnd(k)*.7f)/count);
        const float reach=(.53f+rnd(k+2))*(1-expf(-age*3.7f))*strength;
        const V p=source+out*reach;
        float height=(1.74f+rnd(k+4)*3.94f)*age-4.9f*age*age;
        if(height>0){
            float r=(.023f+.067f*rnd(k+6))*falloff;
            const V chip=p+Y*height*std::min(1.f,.67f*strength);
            V a=pair(i+age*7)*r;
            V b=unit(cross(a,Y))*r*.62f;
            V c=Y*(r*.54f)+a*.17f;
            art.face(chip-a,chip+b,chip+a,chip-b,Y,TempleArt::slate());
            art.tri(chip-a,chip+c,chip+b,Y,TempleArt::granite());
            art.tri(chip-b,chip+c,chip+a,Y,TempleArt::granite()*.62f);
        }
        float swell=(.21f+age*1.25f)*std::min(strength,2.f);
        mist(p+Y*(.12f+age*.53f),swell,swell*.65f,scatter,.57f*falloff,rnd(k+5)+age*.1f);
    }
}

void cloudSea(float seconds,float blast){
    // Draw the farthest wisps first. Separate the 500m ridge, suspended
    // shrines, falls and foreground rail with banks following the gorge.
    // Their bulk is below the dais; only a rolling crest breaches the rim.
    const V silver=mix({.56f,.65f,.73f},{.138f,.165f,.241f},u.twilight);
    for(int layer=0;layer<3;++layer)for(int i=0;i<27;++i){
        const unsigned k=831*i+701*layer+24;
        const float seed=rnd(k),slow=seconds*(.001f+.00087f*layer);
        const V out=pair(tau*(i+.39f*seed)/27.f+slow+.11f*layer);
        const float distance=(layer==0?218.f:layer==1?93.f:41.f)*(.83f+.29f*seed);
        const float shift=sinf(6.5f*seed+slow*148);
        const float width=distance*(.26f+.114f*rnd(k+3));
        const float height=distance*(.102f+.069f*rnd(k+5));
        V mid=out*(distance+blast*(.74f+layer))+
              Y*(height*(-.09f-.39f*rnd(k+6)+.16f*shift)-1.26f);
        mist(mid,width,height,silver*(.63f+.14f*layer),.85f,seed+slow);
        if(layer)mist(mid+Y*(.46f*height)-out*(width*.074f),width*.71f,height*.69f,
                      silver*(.83f+.21f*rnd(k+9)),.46f,seed*2+slow);
    }
    // Drift across the angular foothills. Wind ripples stay off the
    // middle of the court, so the boss silhouette is always readable.
    for(int j=0;j<20;++j){
        const float k=rnd(616*j+19);
        const V v=pair(tau*(j+.41f*k)/20.f+.0017f*seconds);
        const float lift=2.2f+k*6.f+.92f*sinf(.19f*seconds+k*31.f);
        const V ridge=v*(31.f+13.f*k+4.2f*blast)+Y*lift;
        mist(ridge,10.2f+3.1f*k,1.44f+1.94f*k,silver*.68f,
             .34f*(1.f-.8f*blast),k+.013f*seconds);
    }
    for(int i=0;i<32;++i){
        float seed=rnd(531*i+8);
        V out=pair(tau*(i+.33f*seed)/32.f+seconds*.004f);
        V edge=out*(21.6f+seed*3.f+blast*6.7f);
        float shift=sinf(seed*14.1f+seconds*.81f);
        mist(edge+Y*(.19f+.18f*shift),5.44f,.53f+.39f*seed,
             mix({.23f,.289f,.336f},{.175f,.056f,.112f},u.twilight),
             (.23f+.16f*u.twilight)*(1-blast),seed+.018f*seconds);
    }
}

void basaltShelf(TempleArt& art,V lip,V across,V out){
    // At the west cataract the near rock bed has been undercut. Three
    // staggered shelves break the long straight edge over the parapet.
    const TempleArt::Finish moss(.052f,.097f,.064f);
    for(int i=0;i<5;++i){
        const unsigned k=67+27*i;
        const float h=.85f+1.23f*rnd(k);
        V base=lip+across*(1.62f+i*1.14f)+out*(.29f+.99f*rnd(k+1))-Y*(1.13f+.21f*i);
        art.boulder(base,{1.44f,h,1.27f},k+4,.91f);
        const V rim=base+out*1.13f+Y*(.37f*h);
        art.boulder(rim-Y*.32f,{.88f,.58f,.91f},k+5,.67f);
        for(int j=0;j<4;++j){
            V a=rim+across*(j*.28f-.36f)+out*.61f;
            V w=across*(.065f+.16f*rnd(k+j+12));
            const V b=a+out*.27f-Y*(.26f+.33f*rnd(k+j+14));
            V tip=b-Y*(.56f+1.47f*rnd(k+j+16))+across*.13f;
            art.face(a-w,a+w,b+w*.72f,b-w*.73f,out,moss,.94f,.81f,.71f,.62f);
            art.tri(b+w*.72f,b-w*.73f,tip,out,moss,.76f,.83f,.44f);
        }
    }
}

void spray(TempleArt& art,float seconds){
    const V foam=mix({.58f,.78f,.81f},{.147f,.22f,.33f},u.twilight);
    int number=0;
    for(const auto& stream:art.scene.falls){
        ++number;
        if(!TempleArt::waterInView(u,stream)) continue;
        V out=unit(cross(stream.side,Y));
        for(float sign:{-1.f,1.f}){
            const auto key=1973*number+(sign>0?77:14);
            const V across=stream.side*sign;
            const V lip=stream.lip+across*(stream.width*.49f);
            if(number==1&&sign<0&&TempleArt::inView(u,lip,lip+across*6.f,4.7f))
                basaltShelf(art,lip,across,out);
            for(int j=0;j<6;++j){
                // Wet ledges break up the contact between the water ribbon
                // and the old, straight projecting stone lip.
                const int k=key+53*j;
                const V centre=lip+across*(rnd(k)*1.48f-.17f)+out*.38f-Y*(.23f+rnd(k+1)*1.41f);
                const float size=.36f+.61f*rnd(k+2);
                const V a=centre-across*(size*.57f),b=centre+across*(size*.75f);
                const V end=centre+out*size+Y*(size*.37f);
                const V top=centre+Y*size;
                const V foot=centre-Y*(2.25f*size)+out*.21f;
                TempleArt::Finish wet({.089f,.124f,.138f},.081f,.34f);
                art.tri(a,b,top,Y,wet);
                art.tri(a,top,end,Y,wet,.81f,1.31f,.8f);
                art.tri(end,b,top,Y,wet,.69f,.97f,1.55f);
                art.tri(end,b,foot,out,wet,.61f,.83f,.44f);
                art.tri(a,end,foot,out,wet,.52f,.7f,.28f);
                float phase=TempleArt::fract(.38f*seconds+rnd(k+3));
                const V p=lip+out*(.64f+1.17f*phase)+across*(.13f+.96f*phase*(rnd(k+6)-.2f))
                        +Y*(.19f-.74f*phase-2.91f*phase*phase);
                mist(p,.36f+.94f*phase,.49f+phase,foam,.27f*sinf(pi*phase),rnd(k+4)+phase*.17f);
            }
            for(int j=0;j<18;++j){
                const auto k=key+37*j;
                const float age=TempleArt::fract(seconds*(.65f+.22f*rnd(k))+rnd(k+2));
                const V v=out*(1.14f+1.29f*rnd(k+3))+across*(rnd(k+6)*1.63f-.35f);
                const float rise=.23f+2.29f*rnd(k+4);
                const V p=lip+v*age+Y*(age*(rise-age*5.8f));
                const V tail=(v+Y*(rise-11.6f*age))*.041f;
                const V w=u.right*((.015f+.048f*rnd(k+7))*sinf(pi*age));
                art.tri(p-w,p+w,p-tail,-out,TempleArt::Finish(foam,.06f,.23f,.27f));
            }
        }
    }
}

#include "RiftEnvRuin.inl"

// Low, wind-driven banks. The moving fog is cut by the fighter's wake.
// Put the pressure front in world space so the camera can fly through it.
void courtAir(TempleArt& art,const Duel& g,float seconds){
    if(cameraShot==Shot::Orbit||cameraShot==Shot::Split||cameraShot==Shot::Gaze)return;
    const V breeze=unit(X*.93f-Z*.34f);
    const V ash=mix({.378f,.361f,.332f},{.175f,.159f,.274f},u.twilight);
    const V silver=mix({.53f,.589f,.63f},{.27f,.314f,.435f},u.twilight);
    const float wake=sstep(.9f,5.3f,g.speed)*sstep(2.f,.03f,g.player.y);
    for(unsigned j=0;j<21;j++){
        const unsigned k=1681*j+42;
        const float ph=seconds*(.085f+.09f*rnd(k))+tau*rnd(k+9);
        V shelf=pair((j+.48f*rnd(k+3))*tau/21.f)*(9.f+7.f*rnd(k+2))
                +breeze*(sinf(ph)*2.4f)+Y*(.22f+.18f*cosf(.77f*ph));
        if(!TempleArt::inView(u,shelf,shelf+Y*1.1f,4.7f))continue;
        const V out=flat(shelf-g.player);
        const float surge=wake*sstep(5.2f,1.3f,len(out));
        shelf+=unit(out)*(1.6f*surge)+Y*(.38f*surge);
        const float w=2.2f+1.5f*rnd(k+4);
        mist(shelf,w,.39f+.17f*cosf(ph)+surge*.29f,silver,
             (.17f+.075f*sinf(ph))*(1-.48f*surge),rnd(k+8)+.052f*seconds);
    }
    // Kick a pale wisp off the loaded heel, roll it away at ankle height
    // and let the dust follow the wind after the boot has left the floor.
    for(const Burst& event:g.bursts){
        const float a=g.t-event.at;
        if(a<0||a>1.46f)continue;
        if(event.kind==FX::Foot){
            if(a>.73f||event.pos.y>.09f)continue;
            const float p=a/.73f;
            const V pos=event.pos+breeze*(.42f*a)-event.dir*(.43f*p)+Y*(.051f+p*.24f);
            mist(pos,.16f+.57f*p,.09f+.29f*p,ash,.39f*sstep(.98f,.15f,p),event.at+.17f*p);
            continue;
        }
        const bool parried=event.kind==FX::Deflect;
        const bool blow=event.kind==FX::Arc||event.kind==FX::Bloodless||parried;
        if(!blow&&event.kind!=FX::Ground)continue;
        const V source=event.pos;
        if(source.y>3.1f)continue;
        const float radius=parried?3.7f:blow?2.36f:1.75f;
        const float travel=1-expf(-3.2f*a);
        const float swell=sstep(.003f,.13f,a)*sstep(1.43f,.24f,a);
        const V scatter=parried?V{.18f,.76f,.83f}:event.kind==FX::Bloodless?V{.76f,.145f,.071f}:V{.93f,.564f,.237f};
        for(unsigned j=0;j<9;j++){
            const unsigned k=439*j+unsigned(event.at*317);
            const float r=rnd(k+5);
            const V dir=pair(tau*(j+.65f*rnd(k))/9.f);
            const float fall=1.6f+1.9f*r;
            const V center=flat(source)+dir*(radius*(.54f+.54f*r)*travel)+breeze*(a*a*.45f);
            const V fog=center+Y*(.07f+.41f*a+.19f*travel*r);
            const float width=.19f+.75f*travel+.25f*r;
            mist(fog,width,width*(.29f+.34f*r+.21f*a),mix(ash,scatter,.76f*expf(-4.1f*a)),
                 (.38f+.25f*r)*swell,r+.23f*a);
            const float lift=a*(fall-4.9f*a);
            if(lift<.01f)continue;
            const V fleck=center+Y*lift;
            const V x=dir*(.016f+.024f*r)*sinf(a*pi*4.9f/fall),y=cross(x,Y)*.61f;
            art.tri(fleck-x,fleck+y,fleck+x+Y*.018f,Y,TempleArt::slate());
        }
    }
}

void weather(TempleArt& art,float seconds,const Duel& g,float blast){
    riverMist.clear();
    float age=g.ult()-presentation::Court;
    cloudSea(seconds,blast);
    spray(art,seconds);
    hangingPines(age);
    courtAir(art,g,seconds);
    // The spell pass supplies its own Ground and Storm skirts. Here the
    // shallow puffs kicked up by the feet remain on the duel clock.
    for(const Burst& event:g.bursts){
        if(event.kind==FX::Dust)displacedStone(art,event.pos,g.t-event.at,.93f,5);
    }
    // A passing warrior entrains petals in the pressure wake. Reconstruct
    // the spiral from the start of the dodge, even through hit stop.
    const float sweep=g.t-g.dashAt;
    if(sweep>=0 && sweep<1.17f && g.ult()<0){
        const V off=cross(g.rollDir,Y);
        const V start=g.player-g.rollDir*(std::min(.425f,std::max(0.f,sweep-.04f))*8.62f);
        for(int j=0;j<29;++j){
            const float p=rnd(j*61+5);
            const float f=sat((sweep-p*.3f)/.86f);
            if(f<=0||f>=1)continue;
            const float a=4.8f*f+tau*rnd(j*431);
            const V pos=start+g.rollDir*(p*2.7f+1.7f*f)+off*((.42f+.66f*f)*cosf(a))
                 +Y*(.17f+f*(1.9f-1.6f*f)+.48f*(1+sinf(a)));
            const float size=(.022f+.027f*p)*sinf(f*pi);
            const V tip=(off*cosf(a*2)+Y*sinf(a*2))*size;
            const V rim=g.rollDir*size*.48f;
            art.face(pos-tip,pos-rim,pos+tip,pos+rim+Y*size*.27f,Y,
                TempleArt::Finish(mix({1.f,.43f,.28f},{1.f,.82f,.43f},p),.02f,.56f,.31f));
        }
    }
    if(age>=0&&age<.93f){
        for(int i=0;i<34;++i){
            const auto dir=pair(tau*i/34.f);
            V rim=dir*(16.8f+age*19.f);
            float lift=.42f+.61f*rnd(i*62);
            mist(rim+Y*(lift+age*1.3f),1.81f+age*2.7f,lift*2.31f,{.315f,.235f,.179f},
                 sstep(0,.12f,age)*sstep(.93f,.27f,age)*.74f,rnd(732*i)+.23f*age);
        }
    }
    if(age>0)scorchedCourt(art,g,seconds,age);
}
