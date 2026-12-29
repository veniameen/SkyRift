// Socket-fed action layers. Animate each effect analytically from its own duel event.
// The short clocks here are independent of frame rate and never change hit volumes.
// Pull existing geometry in over four frames at 30 Hz, then snap open.
// Use time remaining to the release, independent of flight and hit tests.
static float squeeze(float left){
    return sstep(.21f,.077f,left)*sstep(.006f,.065f,left);
}
void ignite(int index,V p,V aim,float power,float age,bool intimate=false){
    if(power<.025f)return;
    const bool enemy=index>=2;
    const V tint=enemy?cinnabar:sunGold,core=enemy?porcelain:hotPearl;
    const V side=ortho(aim);
    const auto& hand=hands[index];
    const float scale=intimate?.49f:1.f;
    if(power>.27f&&!intimate)particles(enemy?Mist::Kiln:Mist::Breath,p,age);
    for(int k=0;k<5;k++){
        V q=hand.valid?hand.tips[k]:p+side*((k-2)*.018f)+aim*.06f;
        // Lift the foreground threads off the knuckles on the portrait lens.
        if(intimate)q=q-u.forward*.026f;
        V base=p-aim*(.073f*scale),knuckle=mix(p,q,.5f)+Y*.018f;
        const V out=unit(aim*.48f+unit(q-p)*.51f+Y*.53f);
        const float reach=(.128f+rnd(k+index)*.245f)*scale*power;
        for(int j=0;j<(intimate?3:2);j++){
            float phase=t*8.f+k*3.1f+j*1.93f;
            auto at=[&](float h){
                float s=sat(h*2),f=sat(h*2-1);
                V pos=mix(mix(base,knuckle,s),mix(knuckle,q,s),s)+out*(f*reach);
                return pos+(side*cosf(phase+h*5)+Y*sinf(phase+h*7))*(.006f+.094f*reach*f);
            };
            // Fine warm strands flicker under the brighter crests. Keep the
            // fingertips legible even as all five move across each other.
            brushTrace(intimate?14:9,at,scale*(j?.0031f:.007f),
                       mix(tint,core,j?.12f:.46f)*(power*(j?1.56f:2.2f)),0.f,0.f,
                       [&](float h){return .67f+.33f*sinf(phase*.55f-h*10.f);});
            if(j==0&&intimate){
                fringe(16,at,[&](float h){return u.right*(.016f+.012f*sinf(pi*h));},sunGold*(1.2f*power),.14f);
                mote(q,out,.033f,.009f,core*(2.3f*power));
            }
            float dust=fmodf(.67f*t+rnd(k*11+j),1.f);
            mote(q+out*(dust*reach)+side*(.04f*sinf(phase)*dust)+Y*(dust*dust*.086f*scale),
                 out+Y*dust,.031f*scale,.007f*scale,mix(core,tint,dust)*(power*2.7f*sinf(pi*dust)));
        }
    }
}
float lotusPriority(const Duel& g)const{
    float gain=1.f;
    if(g.ai==Intent::Crush||g.ai==Intent::Horizon){
        const float imminent=sstep(.63f,.31f,g.untill())*sstep(-.58f,-.21f,g.untill());
        gain=.57f-.46f*imminent;
    }
    // Let a new strike through the petals read even during hit stop.
    for(const auto& hit:g.bursts){
        if(hit.kind!=FX::Slice&&hit.kind!=FX::Arc)continue;
        const float age=g.t-hit.at+g.elapsed;
        if(age<0.f||age>.33f)continue;
        const float nearBloom=sstep(2.f,.66f,len(hit.pos-g.lotus));
        gain=std::min(gain,1.f-.61f*nearBloom*sstep(0,.046f,age)*sstep(.33f,.115f,age));
    }
    return gain;
}
void lotusCast(const Duel& g,float age,float gain){
    if(age<0||age>1.92f)return;
    const float pinch=squeeze(.47f-age);
    const float arrival=sstep(.04f,.30f,age),open=sstep(.16f,.72f,age)*(1.f-.42f*pinch);
    const float fade=sstep(1.92f,.63f,age)*gain*(1.f+.29f*pinch);
    const V base=g.lotus-Y*.881f;
    if(age<.64f)for(int j:{0,1}){
        V hand=j?hero.L:hero.R;
        float hold=sstep(.64f,.38f,age);
        ignite(j,hand,g.pf,hold,age);
        stream(hand,mix(hand,g.lotus,arrival),j?sunGold:hotPearl,.074f,6,hold*gain,j?.375f:-.19f);
    }
    seal(base,Y,2.38f*arrival*(1.f-.39f*pinch),sunGold,fade*.46f,age);
    if(open<.002f)return;
    // Two staggered whorls. Inner petals stay cupped while the outer lip curls down.
    for(int i=0;i<13;i++){
        bool inside=i>=8;
        const float theta=(inside?(i-8)*tau/5+.31f:i*tau/8)+age*(inside?-.26f:.19f);
        const V out=pair(theta),side=cross(Y,out);
        float unfold=sstep(.21f+.14f*rnd(i*79),inside?.78f:.64f,age);
        float length=(inside?1.37f:2.55f)*(.93f+.13f*rnd(i*47+3));
        float lift=(inside?2.07f:1.52f)+.34f*rnd(i*11);
        const float clarity=fade*(dot(out,u.forward)<-.12f?.47f:1.f);
        if(dot(out,u.forward)<-.12f)lift*=.73f;
        auto at=[&](float h){
            float spread=length*h*(.26f+.74f*unfold);
            return base+(out*(spread+.38f*sinf(h*tau*.68f))+Y*(lift*(.29f*h+.83f*h*h)+.24f*sinf(h*tau))
                +side*(.18f*h*h))*open;
        };
        auto across=[&](float h){return (side+Y*(.25f*h))*(open*(inside?.41f:.535f)*sq(sinf(pi*h)));};
        // A petal is a translucent wash framed by two strokes. The
        // rising vein doubles back across the rim before trailing away.
        const V hue=mix(sunGold,hotPearl,inside?.48f:.11f);
        fringe(17,at,across,hue*(1.21f*clarity),.45f);
        for(int k:{-1,1}){
            auto rim=[&](float h){
                return at(h)+across(h)*(k*(.84f+.09f*sinf(9*h+t*4+i)));
            };
            brushTrace(19,rim,k<0?.017f:.008f,(k<0?hue:hotPearl)*(2.51f*clarity),.04f,0.f,
                       [&](float h){return .57f+.43f*sinf(14*h+theta*4.f-k-age*6.f);});
        }
        lightTrace(14,at,.008f,hotPearl*(1.52f*clarity));
        float drift=sat((age-.45f-rnd(i)*.27f)*1.12f);
        V tip=at(1.f);
        mote(tip+(out+Y*1.5f)*drift,Y+out*.4f,.22f,.033f,sunGold*fade*2.8f);
        if(i%3==0&&gain>.4f)stream(tip,tip+(out*.34f+Y*(1.9f+1.6f*rnd(i)))*unfold,sunGold,.062f,3,fade*.61f);
    }
}
void weapon(V hand,V d,float phase,float force,bool rival,bool stab=false,bool vertical=false,float pinch=0,bool left=false){
    if(force<.012f)return;
    V side=cross(Y,d),ink=rival?cinnabar:sunGold,hot=rival?porcelain:hotPearl;
    const float turn=(phase-.47f)*(stab?1.23f:5.7f);
    const V plane=vertical?Y:unit((left?-side:side)+Y*(rival?-.41f:.33f));
    auto ray=[&](float h){return d*cosf(h)-plane*sinf(h);};
    const size_t first=silk.v.size(),high=fx.v.size();
    const float strike=sstep(.13f,.46f,phase)*sstep(.91f,.52f,phase);
    const float scale=(.39f+.61f*strike)*(1.f-.32f*pinch);
    const V tip=hand+ray(turn)*((stab?1.95f:1.51f)*scale);
    force*=1.f+.42f*pinch;
    const V normal=unit(cross(plane,d));
    auto edge=[&](float h){
        return mix(hand,tip,h)+plane*(.079f*sinf(pi*h));
    };
    fringe(13,edge,[&](float h){return normal*(.068f*sinf(pi*h));},ink*force*1.87f);
    lightTrace(13,edge,.017f,hot*force*2.86f,.08f);
    const float sweep=.41f+1.36f*sstep(.19f,.6f,phase);
    // A refractive shear follows the true tip in its own sweep plane.
    // It turns with the actor and remains hollow along the cutting edge.
    if(!stab&&force>.29f){
        const float peel=sstep(.29f,.82f,force);
        for(int i=0;i<=22;++i){
            const int row=int(airLens.v.size());
            const float h=i/22.f;
            const V blade=ray(turn-h*sweep);
            const float arc=std::max(0.f,sinf(pi*h));
            const float w=(rival?.102f:.079f)*arc*peel;
            const V centre=hand+blade*(1.51f*scale+.073f*arc);
            for(int j=-1;j<=1;++j){
                const V n=unit(blade*.79f+normal*(.42f+j));
                const V p=centre+normal*(w*j)+blade*(w*(j*j*.39f));
                airLens.v.push_back({p,n,ink*.86f,h,.5f*(1.f+j),0,
                                     peel*arc*(j?.09f:1.f)});
            }
            if(i)joinRows(airLens,row-3,row,2);
        }
    }
    // The wrist leads a curved slash. A few calligraphic streaks lag at
    // different speeds and converge on the hot edge as the strike lands.
    for(int i=0;i<5;i++){
        const float seed=rnd(13+57*i),flutter=phase*8.f+seed*6.f;
        const float reach=(1.51f-(.042f+.059f*seed)*i)*scale;
        auto at=[&](float h){
            const float fold=sinf(pi*h);
            const float r=lerp(1.51f*scale,reach,sstep(0,.32f,h))
                *(1.f-h*h*(.16f+.34f*seed)+.048f*fold*sinf(flutter-9.f*h));
            V q=hand+ray(turn-h*sweep*(1.13f-.075f*i))*r;
            if(stab)q=mix(tip,hand-d*.3f,h)+side*(.041f*i*fold);
            return q+normal*((.028f+.145f*seed)*sinf(6*h+flutter)*fold);
        };
        if(!i)fringe(20,at,[&](float h){
            return unit(at(h)-hand)*(.156f*(1.f-h));
        },ink*(force*2.17f),.05f);
        brushTrace(20,at,i?.009f:.024f,(i?ink:hot)*(force*(i?2.16f:3.12f)),.68f,0.f,
                   [&](float h){return .71f+.28f*sinf(flutter-h*13.f);});
        // The embers leave along the sweep tangent. Use attack phase for
        // both travel and fade so a held hit has no crawling particles.
        for(int j=0;j<3;j++){
            float k=rnd(531+i*43+j*7),h=sat((phase-.18f-.25f*k)*2.12f);
            if(h<=0||h>=1)continue;
            const V q=at(h),tangent=unit(q-at(std::max(0.f,h-.05f)));
            const V drift=tangent*(.45f+.55f*k)+normal*(.8f*seed-.34f);
            mote(q+drift*(h*h*.57f)+Y*(h*(.27f-.4f*h)),drift,
                 .04f+.126f*k,.013f+.008f*k,mix(hot,ink,h)*(3.f*force*sinf(pi*h)));
        }
    }
    spot(tip,.073f,ink*(force*2.72f));
    const V target=rival?hero.eyes:boss.eyes;
    clearSilhouette(first,target,.32f);
    clearLight(high,target,.48f);
}
void casting(const Duel& g,V d){
    const float ward=g.guard(),charge=g.drawStrength(),s=g.swing();
    const V side=cross(d,Y);
    if(ward>.025f){
        // A reactive ward may be tapped too late for a full anticipation.
        const float pinch=g.dangerous() && (g.ai==Intent::Thrust || g.ai==Intent::Slash)
            ? squeeze(g.untill()) : 0.f;
        const size_t shield=silk.v.size(),aegis=fx.v.size();
        V center=mix(g.player+Y*1.18f+d*.91f,(hero.R+hero.L)*.5f+d*.29f,.42f);
        const float age=g.t-g.wardAt;
        ignite(0,hero.R,d,ward,age);
        float retreat=sstep(.0f,.19f,g.t-g.parryAt)*sstep(.68f,.24f,g.t-g.parryAt);
        seal(center,unit(d+side*(.185f*sinf(age*2.f))),.91f*ward*(1.f-.31f*pinch),jade,(.62f+.27f*pinch)*ward*(1-retreat),t*1.35f);
        if(g.player.y<1.17f)floorGlint(center,1.31f,1.84f,jade*(.38f*ward));
        if(age<.24f)wave(center,d,.92f*ward,.082f,jade*sstep(.24f,.11f,age),t);
        clearLight(aegis,boss.eyes,.11f);
        clearSilhouette(shield,boss.eyes,.16f);
    }
    if(charge>.002f){
        float age=g.t-g.holdAt;
        V q=hero.R+d*.19f;
        ignite(0,hero.R,d,sqrtf(charge),age);
        // Converging strands wrap the palm, tightening toward the release
        // instead of drawing another fixed ring on the fighter.
        spot(q,.044f+.057f*charge,hotPearl*(2.14f*charge));
        for(float sign:{-1.f,1.f}){
            auto radial=[&](float f){
                float a=f*(5.6f+sign*.8f)+t*3.43f;
                return (Y*cosf(a)+side*sinf(a))*sign;};
            auto turn=[&](float f){
                return q+radial(f)*((.63f-.6f*f)*(.81f+.25f*charge+.1f*sinf(9*f-t*5)))
                    -d*(.43f*(1.f-f));};
            fringe(24,turn,[&](float f){return radial(f)*(.075f*sinf(f*pi));},sunGold*charge*1.97f);
            lightTrace(24,turn,sign>0?.011f:.006f,hotPearl*(2.31f*charge));
        }
        for(int j=0;j<19;j++){
            float h=fmodf(age*1.32f+rnd(j*17),1.f),a=t*2.f+j*2.4f;
            V ray=side*cosf(a)+Y*sinf(a)-d*(.43f+.41f*rnd(j));
            V p=q+ray*(sq(1-h)*.9f+.08f);
            mote(p,-ray,.187f*sinf(pi*h),.021f,sunGold*(3.25f*charge));
        }
    }
    if(s>=0&&s<.93f){
        const float pinch=g.heavy?squeeze((.47f-s)*g.strikeTime):0.f;
        float force=sstep(.0f,g.heavy?.21f:.39f,s)*sstep(.93f,.54f,s);
        const bool left=!g.heavy&&g.combo==1;
        const V hand=left?hero.L:hero.R;
        ignite(left?1:0,hand,d,force,g.t-g.slashAt);
        weapon(hand,d,s,force,false,false,g.heavy,pinch,left);
    }
    float gain=lotusPriority(g);
    if(g.phase2)gain*=.21f+.79f*sstep(.24f,.81f,g.t-g.ascentTime);
    const size_t petals=silk.v.size(),flower=fx.v.size();
    lotusCast(g,g.t-g.castTime,gain);
    clearLight(flower,boss.eyes,.16f);
    clearSilhouette(petals,boss.eyes,.23f);
    const size_t bolts=silk.v.size();
    for(const auto& shot:g.darts){
        float flight=g.t-shot.at;
        V dir=shot.dir,p=shot.point;
        // The socket-to-projectile bridge fades as the dart leaves the fingers.
        float reach=std::min(len(p-shot.origin),shot.empowered?3.16f:2.31f);
        V tail=mix(hero.R,p-dir*reach,sstep(.027f,.103f,flight));
        float w=shot.empowered?.216f:.124f;
        stream(tail,p,sunGold,w,shot.empowered?11:7,1.26f);
        lightTrace(6,[&](float h){return p+dir*(.82f*h-.54f);},.045f,hotPearl*5.7f);
        spot(p,.143f,sunGold*3.48f);
        spot(p,.326f,hotPearl*2.3f,.014f,.19f);
        if(shot.empowered)wave(p-dir*.49f,dir,.244f,.046f,sunGold*2.35f,t*5);
    }
    clearSilhouette(bolts,boss.eyes,.31f);
    slipstream(g,false);
    slipstream(g,true);
}
void adversary(const Duel& g){
    const V p=g.enemy,d=g.ef,x=cross(Y,d),center=p+Y*1.25f;
    const float left=g.untill(),wind=g.t-g.aiAt;
    const float warn=g.dangerous()?sstep(0,.36f,wind)*sstep(-.31f,.066f,left):0;
    float wings=std::max(.71f*sstep(0,3.55f,g.rivalHeight),warn);
    if(g.ready())wings*=.34f;
    if(wings>.01f){
        // Ink backs stay outside the face silhouette. Fringes stream away from the torso.
        float breath=.9f+.1f*sinf(4.12f*t);
        for(int j:{-1,1}){
            V root=center+x*(.31f*j)-d*.26f+Y*.17f;
            for(int i=0;i<6;i++){
                float h=i/5.f,seed=rnd(i*13+11+j);
                V span=x*(j*(1.56f+.42f*seed-.89f*h)) -d*.86f+Y*(1.16f-2.f*h+.27f*seed);
                auto at=[&](float f){
                    return root+(span*f+Y*(.31f*sinf(pi*f)+.17f*f*sinf(5.f*f+2.f*t+i*.35f)))*(wings*breath);};
                // Torn flame vanes grow out from the shoulders. The
                // curling barb trails the rising heat, with no solid plate.
                auto wick=[&](float f){
                    const float bend=.5f*sinf(t*5.f+i*.51f-6.f*f)+.5f*sinf(t*2.3f-2*f);
                    return at(f)+(x*(j*.192f*bend)+Y*(.37f+.23f*bend))*(wings*f*f);
                };
                const float flicker=t*4.6f+seed*9.f;
                auto heat=[&](float f){return .67f+.33f*sinf(flicker-11.f*f);};
                fringe(16,wick,[&](float f){return (Y-d*.45f)*((.09f+.23f*heat(f))*wings*sinf(pi*f));},
                       cinnabar*(wings*1.69f),.18f);
                brushTrace(16,wick,(.014f+.009f*seed)*wings,mix(cinnabar,porcelain,.17f)*(3.1f*wings),.12f,0.f,heat);
                lightTrace(16,at,.009f*wings,cinnabar*(1.74f*wings),.13f);
                const float ember=fmodf(.97f*t+seed,1.f);
                const V gust=span*.19f+Y*.49f;
                mote(wick(.92f)+gust*ember, gust,.113f,.018f,
                     mix(porcelain,cinnabar,ember)*(3.24f*wings*sinf(pi*ember)));
            }
        }
        ignite(2,boss.R,d,warn,wind);
        ignite(3,boss.L,d,warn*.77f,wind);
    }
    const float pinch=squeeze(left-(g.ai==Intent::Horizon?.28f:0.f));
    if(g.ai==Intent::Horizon&&left>-.43f){
        const V dir=g.waveFacing,side=cross(Y,dir),source=g.waveOrigin;
        const float life=sstep(1.25f,.82f,left)*sstep(-.43f,-.04f,left);
        const float launch=sstep(.315f,.19f,left);
        V head=source+dir*std::max(0.f,g.wavePosition());
        // Pierce at the locked origin and leave a rent there while the
        // dangerous edge crosses the arena. The wave can pass over or
        // under the player, with reflected light and spray at its height.
        if(left<=.28f){
            const float age=.28f-left;
            rendAir(source+dir*.53f,dir,age,cinnabar,porcelain,1.04f,
                    int(g.aiHit*457.f),true,true,true);
        }
        float size=life*(5.72f+launch*10.4f)*(1.f-.39f*pinch);
        if(left>.28f){
            seal(source-dir*.41f,dir,.71f*life*(1.f-.47f*pinch),cinnabar,(.72f+.30f*pinch)*life,-t,12);
            stream(boss.R,source,cinnabar,.091f,6,life);
            // Separate tips mark the far reach at the actual swept height.
            // Curl up at the sides instead of boxing in the avatar.
            const float warning=life*sstep(.28f,.42f,left);
            for(int j:{-1,1})for(int l=0;l<3;l++){
                const float extent=.65f+1.26f*l;
                lightTrace(8,[&](float h){
                    const float r=extent+h*(1.09f-.074f*l);
                    return source+dir*(g.waveDepth-.048f*r*r)+side*(j*r)
                        +Y*(.036f*r*sinf(h*3.1f+t*6.f+1.6f*l));
                },.023f,cinnabar*(2.62f*warning),.37f);
            }
        }
        if(size>.04f){
            auto frontEdge=[&](float h){
                float f=2*h-1;
                return head+side*(size*f)-dir*(f*f*size*.21f)+Y*(.057f*sinf(25*h+7*t));};
            // The guiding line is the actual swept height. Thin curls
            // detach on its trailing side so a jump can still be timed.
            float pressure=life*(.61f+.64f*launch);
            fringe(86,frontEdge,[&](float h){return Y*(.41f+.16f*sinf(h*29+6*t));},cinnabar*pressure*3.44f);
            lightTrace(96,frontEdge,.055f,porcelain*(pressure*4.12f),.31f,.31f);
            for(int j:{-1,1}){
                lightTrace(77,[&](float h){
                    const float arc=.39f+.19f*sinf(h*31.f+5.f*t+j);
                    return frontEdge(h)+(Y*(j*arc)-dir*.75f)*(sinf(h*pi)*launch);
                },.022f,cinnabar*(pressure*3.41f));
            }
            stroke(58,frontEdge,[&](float h){return .21f*sinf(pi*h);},[&](float){return cinnabar*life;},6,&airLens);
            for(int i=0;i<25;i++){
                const int knot=i/5;
                const float h=.091f+.203f*knot+.083f*(rnd(171*i+5)-.5f);
                V q=frontEdge(h);
                const float beat=8.f*t+2.6f*knot;
                const float lift=(knot%2?-1.f:1.f)*(.25f+.54f*rnd(i+481));
                const float run=(.46f+launch*2.38f)*(.48f+.49f*rnd(317+i)+.20f*sinf(beat));
                auto tail=[&](float f){
                    const float bend=sinf(f*7.f-beat+i*.47f);
                    return q-dir*(f*run)+Y*(f*lift*(.82f+.39f*bend))
                           +side*((h-.5f)*f*run*(.73f+.29f*bend));
                };
                lightTrace(9,tail,.019f,cinnabar*(life*1.88f),.84f);
                if(i%5==0)fringe(11,tail,[&](float f){return Y*(.51f-.31f*f);},
                                      cinnabar*(life*2.36f),.16f);
                mote(q+Y*(.17f*cosf(i*15+t)),dir,.19f+.27f*rnd(59*i),.024f,porcelain*life*2.f);
            }
        }
    }else if(g.ai==Intent::Spears&&left>0){
        seal(center-d*.61f,d,1.71f*warn*(1.f-.36f*pinch),cinnabar,(.39f+.31f*pinch)*warn,-t*.86f);
        const V ort=cross(unit(flat(g.player-p)),Y);
        for(int i=-2;i<=2;++i){
            V q=p+Y*(2.68f-.16f*abs(i))+ort*(.79f*i*(1.f-.39f*pinch));
            V target=g.aim+ort*(1.06f*i)+Y*.08f;
            V dir=unit(target-q);
            float k=sstep(.061f*abs(i),.51f+.07f*abs(i),wind);
            V root=q-dir*(k*1.09f)+ort*(i*.27f*k)+Y*(.37f*k);
            V tip=q+dir*.34f;
            spearFlame(root,tip+dir*.34f,ort,.153f*k,.46f*i,k);
            thread(tip-dir*.22f,tip+dir*.34f,.041f*k,.001f,porcelain*3.7f*k,porcelain*k);
            fringe(12,[&](float h){return mix(root,tip,h);},[&](float){return ort*.21f;},cinnabar*3.13f*k);
            stream(i<0?boss.L:boss.R,q,cinnabar,.073f,3,warn*.64f);
            wave(q,dir,.196f*k,.037f,cinnabar*2.4f*k,t*2.f+i);
            if(left<.44f)thread(q,target,.009f,.003f,cinnabar*1.67f,cinnabar*.19f);
        }
    }else if(g.dangerous()&&g.ai!=Intent::Spears){
        if(g.ai==Intent::Crush&&warn>.01f){
            V c=p+d*1.08f+Y*.053f;
            if(c.y<1.17f)floorGlint(c,2.1f,2.8f,cinnabar*(.83f*warn));
            seal(c,Y,1.94f*(1.f-.41f*pinch),cinnabar,(1.31f+.48f*pinch)*warn,t*.55f,20);
            wave(c,Y,2.06f,.087f,cinnabar*warn*3.1f,t*.7f);
            wave(c,Y,2.06f*sat(1-left)*(1.f-.51f*pinch),.092f,cinnabar*warn*1.62f,-t);
            stream(boss.R,boss.R+Y*2.17f,cinnabar,.102f,7,warn*1.38f);
        }else if(g.ai==Intent::Thrust&&warn>.01f){
            for(int j:{-1,1}){
                V q=p+Y*.058f+x*(.49f*j);
                thread(q,q+g.blowDir*6,.044f,.017f,cinnabar*2.94f*warn,cinnabar*warn);
                for(int i=0;i<6;i++){
                    V tip=q+g.blowDir*(.57f+.74f*i);
                    thread(tip-x*(.21f*j)-g.blowDir*.29f,tip,.004f,.035f,coal,cinnabar*warn*2.1f);
                }
            }
        }
        float action=g.enemyAction(),k=sstep(.07f,.45f,action)*sstep(.91f,.51f,action);
        if(k>.01f)weapon(boss.R,d,action,k,true,g.ai==Intent::Thrust,g.ai==Intent::Crush,pinch);
    }
    for(const auto& bolt:g.bolts)if(!bolt.resolved){
        // The five logical endpoints are staggered by .062 s. Reconstruct the actual launch time.
        float duration=g.ai==Intent::Spears?std::max(.58f,bolt.at-g.aiHit):.58f;
        float travel=sat(1.f-(bolt.at-g.t)/duration);
        V q=mix(bolt.start,bolt.end,sq(travel))+Y*(sinf(travel*pi)*.63f);
        V dir=unit(bolt.end-bolt.start);
        V tail=q-dir*(.94f+travel*1.64f);
        spearFlame(q-dir*1.36f,q+dir*.28f,ortho(dir),.13f,travel*3.6f,1.f);
        stream(tail,q,cinnabar,.157f,6,1.37f);
        spot(q,.27f,cinnabar*2.9f);
        fringe(9,[&](float h){return mix(tail,q,h);},[&](float){return ortho(dir)*.18f;},cinnabar*2.7f);
        wave(bolt.end+Y*.04f,Y,.83f,.063f,cinnabar*2.79f,t*2.f);
    }
    if(g.ready())seal(p+Y*.032f,Y,1.48f,sunGold,.78f,-t*.51f);
}
