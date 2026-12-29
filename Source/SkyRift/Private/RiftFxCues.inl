void surfaceImpact(V source,float age,V hue,bool large){
    if(source.y>1.92f||age<0||age>=1.55f)return;
    const V c=flat(source)+Y*.027f;
    const float radius=large?2.89f:2.33f;
    const float front=radius*(1-expf(-age*5.7f));
    const float release=sstep(0,.084f,age)*sstep(1.11f,.24f,age);
    if(release>.004f){
        const V ash=mix({.245f,.18f,.153f},{.119f,.112f,.135f},u.twilight);
        for(int i=1;i<=16;++i){
            float seed=rnd(49*i+223),a=tau*(i+.48f*seed)/16.f;
            V ray=pair(a),q=c+ray*((.71f+.39f*seed)*front);
            if(len(q)>14.f)continue;
            const float size=.36f+.48f*seed;
            // Break the near half of the skirt below the silhouette.
            float strength=release*(dot(u.forward,ray)<-.5f?.37f:.76f);
            mist(q+Y*(.096f+.25f*age),size*1.21f,size*(.46f+.58f*age),
                 ash+hue*(.154f*strength),strength,seed+age*.16f);
            float y=age*(1.9f+seed*3.1f-age*5.4f);
            if(y>.01f)crustChip(q+Y*y,rot({age*7,i*1.11f,age*4.28f}),
                                (.031f+.067f*seed)*release,.13f*release,i+29);
        }
    }
    floorGlint(c,radius*.67f,radius*1.27f,hue*(.83f*expf(-age*2.83f)));
    // Hot streaks contract to cold dark grooves. Seat the solid edges on
    // the stone and keep the luminous inset just above its depth buffer.
    const float cool=sstep(1.55f,.81f,age);
    for(int j=0;j<7;++j){
        V ray=pair(j*2.4f),side=cross(ray,Y),p=c;
        for(int i=1;i<=6;++i){
            float f=i/6.f;
            float advance=sstep(.37f*f-.13f,.37f*f,age);
            if(advance<.004f)break;
            V q=p+(ray*(.071f+.12f*rnd(18*j+i))+side*(.14f*(rnd(13*i+j)-.5f)))*radius;
            const float w=.036f*(1.13f-f)*cool*advance;
            const V out=side*w,ink{.013f,.009f,.019f};
            debris.quad({p-out,Y,ink},{p+out,Y,ink},{q+out*.6f,Y,ink},{q-out*.6f,Y,ink});
            const V heat=hue*(2.94f*advance*expf(-age*3.36f));
            if(age<1.09f)thread(p+Y*.006f,q+Y*.006f,w*.51f,w*.36f,heat,heat*.66f,0,1,3);
            if(i%2==0&&release>.04f)floorGlint(q,.28f,.47f,heat*.29f);
            p=q;
        }
    }
}
// 72:49.24 and 72:50.07. Light meets at the contact before the surrounding
// air is pushed out. Keep the two clocks local to the hit, even on hit stop.
void contactBrush(V c,V axis,float radius,float age,V hue,V pearl,int seed,bool low,bool heavy){
    if(age<0.f||age>=.53f)return;
    const V right=ortho(axis),up=unit(cross(axis,right));
    const float energy=heavy?1.f:.69f;
    if(age<.235f){
        const float flash=expf(-19.f*age)*energy;
        const float tilt=(rnd(seed)-.5f)*1.24f;
        spot(c,.47f*radius,hue*(flash*1.41f));
        spot(c,.127f*radius,pearl*(flash*7.7f));
        spot(c,(.77f+age)*radius,pearl*(flash*3.54f),radius*.016f,tilt);
        spot(c,.41f*radius,hue*(flash*2.7f),radius*.008f,tilt+1.23f);
    }
    // Two uneven fans, a thin white-hot edge and just a few broad folds.
    // Emit along the incoming plane. The camera can pass around the fan.
    const float travel=1.f-expf(-age*12.f);
    for(int i=0;i<(heavy?15:8);++i){
        const int k=seed+173*i;
        const float life=.122f+.28f*rnd(k+9);
        if(age>=life)continue;
        const float h=age/life;
        const float a=(rnd(seed+53)-.5f)*pi+(i%2?pi:0.f)+(rnd(k+13)-.5f)*2.5f;
        V ray=unit(right*cosf(a)+up*sinf(a)+axis*(rnd(k+31)*.92f-.32f));
        if(low)ray=unit(flat(ray)+Y*(.08f+.76f*rnd(k+3)));
        const V breadth=ortho(ray);
        const float reach=radius*(.54f+1.92f*rnd(k+8))*(.25f+travel);
        const float bend=(rnd(k+19)-.5f)*.39f;
        const float fade=sstep(1.f,.12f,h)*energy;
        const auto tip=[&](float f){
            float s=lerp(.046f+.83f*h,fminf(1.f,.71f+2.f*h),f);
            return c+(ray*s+breadth*(bend*s*s)-Y*(.09f*h*h*s))*reach;
        };
        if(i%4==0){
            fringe(7,tip,[&](float f){return breadth*(radius*(.018f+.112f*f)*fade);},
                   hue*(1.84f*fade),.09f);
        }
        lightTrace(6,tip,radius*(i%3==0?.009f:.0037f),mix(pearl,hue,h)*(fade*4.6f),.4f,0.f);
        if(i%3==1)spot(tip(.82f),radius*.041f,pearl*(3.28f*fade));
    }
    if(!low||age<.045f)return;
    // Separate the shock front into broken arcs, trailing the flash.
    const float h=(age-.045f)/.485f;
    const float swell=sstep(0,.17f,h)*sstep(1,.34f,h);
    for(int j=0;j<5;++j){
        const float start=j*1.255f+.45f*rnd(seed+j);
        const float span=.42f+.63f*rnd(seed+31*j);
        const float length=radius*(.3f+2.6f*(1.f-expf(-2.44f*h)))*(.83f+.21f*rnd(seed+9*j));
        auto front=[&](float f){
            return c+pair(start+span*f)*(length*(1.f+.043f*sinf(9.f*f+j)))
                +Y*(.07f+.19f*radius*sinf(pi*f)*h);
        };
        fringe(9,front,[&](float f){return Y*(radius*swell*(.08f+.16f*f));},hue*(swell*.93f),.08f);
        lightTrace(12,front,radius*.008f,pearl*(.82f*swell));
    }
}
void impacts(const Duel& g){
    for(const auto& hit:g.bursts){
        float age=g.t-hit.at+g.elapsed;
        V c=hit.pos;
        const bool foot=hit.kind==FX::Foot, dust=hit.kind==FX::Dust;
        const bool ground=hit.kind==FX::Ground, storm=hit.kind==FX::Storm;
        const bool deflect=hit.kind==FX::Deflect,block=hit.kind==FX::Guarded;
        const bool tired=hit.kind==FX::Exhaust;
        if(age<0||age>(foot?.32f:dust?.76f:tired?.52f:1.55f))continue;
        // A flight toggle emits an upward Ground cue. A jumping player's
        // landing faces forward. A guardian's hammer arrives with its own
        // simultaneous Dust event and must keep the full impact telegraph.
        if(ground&&hit.dir.y>-.5f&&c.y<.3f){
            const bool hammer=hit.dir.y<.5f&&std::any_of(g.bursts.begin(),g.bursts.end(),[&](const Burst& other){
                return other.kind==FX::Dust&&other.at==hit.at&&len(other.pos-c)<.001f;
            });
            if(!hammer){footWash(c,age,.92f);continue;}
        }
        if(dust&&(hit.at==g.dashAt||hit.at==g.jumpAt||
           (hit.at>=g.dashAt+.43f&&hit.at<g.dashAt+.5f&&dot(hit.dir,g.rollDir)>.99f))){
            if(c.y<.13f)footWash(c,age,.66f);
            continue;
        }
        const bool heavyContact=hit.kind==FX::Arc;
        const bool slice=hit.kind==FX::Slice;
        const bool wound=hit.kind==FX::Bloodless;
        const bool swing=hit.kind==FX::WaveCast;
        const bool muzzle=hit.kind==FX::Muzzle;
        bool enemy=wound||swing||(ground&&hit.dir.y<.5f)
            || (storm&&g.phase2&&fabsf(hit.at-g.ascentTime)<.001f&&len(c-g.lotus)>.04f)
            || (block&&len(c-g.enemy)<len(c-g.player));
        const bool bloom=storm&&!enemy&&g.ult()<0&&len(c-g.lotus)<.04f;
        // The reveal already showed the hit. Avoid replaying overlapping
        // zero-age flashes on the boss while hit-stop is still held.
        // The red ascent shock and the floor/cloth response remain live.
        if(g.phase2 && hit.at<=g.ascentTime && !enemy && (bloom||muzzle||heavyContact||slice))continue;
        float emphasis=bloom?lotusPriority(g):1.f;
        if(bloom&&emphasis<.26f)continue;
        const V hue=(enemy?cinnabar:deflect?jade:sunGold)*emphasis;
        const V light=(enemy?porcelain:deflect?frost:hotPearl)*emphasis;
        const float radius=foot?.12f:dust?.45f:tired?.26f:ground?1.31f:storm?1.51f:deflect?1.06f:block?.41f:.63f;
        const V dir=unit(hit.dir),side=ortho(dir);
        const int seed=int(hit.at*457.f)+173;
        // Empty swings disturb the air. Only a hit, block or parry gets
        // the fracture, floor shock and shards on the contact plane.
        if(swing){
            const bool contact=std::any_of(g.bursts.begin(),g.bursts.end(),[&](const Burst& other){
                return other.at==hit.at && (other.kind==FX::Deflect||other.kind==FX::Guarded||
                                             other.kind==FX::Bloodless);
            });
            if(!contact&&age<.17f){
                const V axis=unit(cross(dir,Y)-Y*.33f);
                const V wind=c+dir*(1.12f+age*2.7f);
                lightTrace(11,[&](float h){
                    return wind+axis*((h-.41f)*1.69f)-dir*(.53f*sq(2*h-1));
                },.016f,hue*(1.44f*sstep(.17f,.01f,age)));
            }
            continue;
        }
        // The narrow pressure cone exists even on misses. Do not spend the
        // impact flash, shock ring and dust at the muzzle of every attack.
        if(muzzle){
            if(age<.23f){
                const float flick=sstep(.23f,.016f,age);
                spot(c,.183f,hue*(1.71f*flick));
                for(int j:{-1,1}){
                    const V slope=(side*j+Y*.31f)*(.14f+.74f*age);
                    lightTrace(11,[&](float h){
                        return c+dir*(.91f*h+.67f*age)+slope*(.13f+sinf(pi*h));
                    },.019f,light*(1.96f*flick));
                }
            }
            continue;
        }
        const bool cut=heavyContact||slice||wound||deflect||block;
        if(cut){
            float heat=expf(-age*4.72f)*sstep(2.84f,1.3f,c.y);
            // Reflect the impulse on both sides of the break. The opening
            // stays behind the actor, the contact flash on the near side.
            const bool strong=deflect||heavyContact||wound;
            const float size=block?.48f:slice?.69f:deflect?.96f:wound?.89f:1.18f;
            if(heat>.02f)floorGlint(c,1.64f*size,2.1f*size,hue*heat*.73f);
            rendAir(c,dir,age,hue,light,size,seed,enemy,strong);
        }
        if(storm&&g.ult()>=1.23f&&hit.at>g.ultAt){
            // A final blow tears the air at the guardian *first*. The scar
            // is still in the courtyard when the camera drops to the shock.
            rendAir(c,dir,age,hue,light,1.54f,seed,false,true);
        }
        if(ground||dust||storm){
            if(!dust||age<.67f)particles(Mist::Ash,c+Y*.093f,age);
        }
        if(!foot&&!dust&&!tired){
            if(age<.87f)particles(enemy?Mist::Red:Mist::Jade,c,age);
            contactBrush(c,len(dir)>.1f?dir:Y,radius,age,hue,light,seed,ground||storm,
                         heavyContact||deflect||ground||storm);
            if(ground||storm)surfaceImpact(c,age,hue,storm);
        }
        for(int i=1;i<=(foot?6:dust?12:cut?11:21);i++){
            float life=.21f+.62f*rnd(27*i);
            if(age>life)continue;
            V ray=unit({rnd(13*i)-.5f,rnd(23*i)-(foot||ground||dust?0.f:.32f),rnd(17*i)-.5f});
            float h=age/life,scale=radius*(1-h);
            V q=c+ray*((1-expf(-age*4))*(.45f+2.28f*rnd(i))*radius)-Y*(age*age*2.67f);
            if(q.y<0)continue;
            if((foot||dust||ground||storm)&&i%2){
                crustChip(q,rot({age*4,i+age*6.f,i*1.76f}),scale*(.024f+.056f*rnd(i)),0,i*17);
            }else{
                V color=foot||dust?V{.31f,.19f,.095f}:tired?V{.08f,.23f,.22f}:hue*3.8f;
                mote(q,ray-Y*(h*.68f),scale*(.083f+.19f*rnd(i)),.027f*scale,color*(1-h));
            }
        }
    }
}
void gateOfClouds(float age){
    const float appear=sstep(.56f,1.01f,age),fade=sstep(1.46f,1.34f,age);
    if(appear*fade<.005f)return;
    V pos=u.eye+u.planet*30.f;
    // The opening follows the limb, leaving the sky itself in the centre.
    // Wind tears the cloud bed into flame-tipped streamers. Keep the
    // left side open around the dragon rather than framing the orb in spokes.
    const float power=.79f*appear*fade;
    if(power<.022f)return;
    V tint=mix(sunGold,hotPearl,.41f*sstep(1.02f,1.23f,age));
    V x=ortho(u.planet),y=cross(u.planet,x);
    const float radius=(10.88f+.84f*appear)*(1.f-.24f*squeeze(1.23f-age));
    seal(pos,u.planet,radius,tint,power*.71f,age*.73f,19,true);
    for(int i=0;i<14;i++){
        float a=tau*(i+rnd(131+i)*.76f)/14+age*.117f;
        V ray=x*cosf(a)+y*sinf(a),side=cross(u.planet,ray);
        if(dot(ray,u.right)<-.54f)continue;
        float r=radius+.51f*rnd(i);
        V root=pos+ray*r-u.planet*(rnd(i*51)*1.25f);
        V cap=root+(ray*(1.47f+2.96f*rnd(i+7))-u.planet*1.35f+side*(1.18f+2.74f*rnd(i+137)))*appear;
        if(i%3==0)lightning(root,cap,.047f,tint*(power*2.35f),age*8.f,i);
        else stream(root,cap,tint,.27f,3,power*.64f,.83f*sinf(i+age*2));
        for(int j=0;j<5;j++){
            float f=fmodf(age*.51f+rnd(i*19+j),1.f);
            V p=mix(cap,root,f)+side*((rnd(i+j*73)-.5f)*2.1f);
            mote(p,-ray,.44f,.083f,tint*power*2.87f);
        }
    }
}
void skyBlade(const Duel& g,V hand,float age){
    if(age<1.10f||age>=2.77f)return;
    const V enemy=g.enemy+Y*.93f;
    const V east=ortho(u.planet),up=cross(east,u.planet);
    const V along=unit(east+up*.37f),normal=cross(along,u.planet);
    if(age<1.66f){
        const bool released=age>=1.23f;
        const float h=sat(released?(age-1.23f)/.37f:(age-1.10f)/.13f);
        const V destination=u.eye+(u.planet-along*(u.size*.68f))*37.6f;
        auto path=[&](float f){
            if(!released)return mix(hand,enemy,f)+Y*(.37f*sinf(pi*f));
            // A bowed trajectory creates parallax during the camera push.
            return mix(enemy,destination,f)-along*(4.12f*sinf(pi*f))-normal*(2.37f*sinf(pi*f));
        };
        const V tip=path(h);
        const float width=fxPixel(tip),fade=sstep(1.66f,1.59f,age);
        const float tail=sat(h-(released?.46f:1.f));
        auto arc=[&](float f){return path(lerp(tail,h,f));};
        const V across=unit(cross(u.forward,tip-arc(0)));
        const V tint=mix(gold,hotPearl,.31f+.64f*h);
        fringe(14,arc,[&](float f){return across*(width*(8+29*sinf(pi*f)));},tint*2.42f*fade);
        stroke(15,arc,[&](float f){return width*(.36f+1.49f*f);},
            [&](float f){return ivory*(fade*(.47f+6.32f*f));},4);
        spot(tip,width*33.f,ivory*1.52f*fade);
        for(int i=0;i<17;++i){
            float s=rnd(i+605)*h;
            V ray=unit(tip-arc(0));
            float spread=width*(.5f-s)*64.f*(1-h);
            mote(arc(s)+across*spread,ray,width*15,width*1.68f,tint*(3.28f*s*fade));
        }
    }
    // A single asymmetric gold incision connects the leading edge and
    // the two surfaces of the parting crust. Work in the planet basis,
    // 35 m in front of the orbit camera, so the trace survives the cut
    // without intersecting the planet or drawing across the ground.
    if(age>=1.23f && cameraShot!=Shot::Shock){
        const float build=sstep(1.23f,1.44f,age);
        const float flare=build*sstep(2.77f,1.99f,age);
        const float flash=sstep(1.23f,1.37f,age)*sstep(1.91f,1.33f,age);
        const float side=lerp(-1.63f,1.93f,build);
        const V field=u.eye+u.planet*35.f;
        auto strokeAt=[&](float h){
            const float dx=lerp(-1.63f,side,h);
            return field+along*(35.f*dx)+normal*(.42f*dx*dx-.05f);
        };
        // A quick thin entry broadens to a hot heel near the planet,
        // then breaks up into bristles. Keep the principal angle readable.
        auto load=[&](float h){
            const float dx=lerp(-1.63f,side,h);
            const float heel=expf(-sq((dx-.16f)/.46f));
            return .48f+.46f*sstep(-.89f,.33f,dx)+(.74f+.22f*sinf(14.f*dx-7*t)
                   +.13f*sinf(33.f*dx+5*t))*heel;
        };
        fringe(84,strokeAt,[&](float h){
            return normal*(load(h)*(.93f+.47f*sinf(47.f*h+12.f*t)+1.35f*flash));
        },sunGold*(flare*2.85f));
        brushTrace(109,strokeAt,.172f+.125f*flash,hotPearl*(flare*4.86f),.31f,.42f,load);
        for(int j:{-1,1}){
            auto curl=[&](float h){
                const float sinuous=.41f*sinf(h*26.f+t*5.f+j)+.21f*sinf(h*43.f-7.f*t);
                return strokeAt(h)+normal*(j*(.37f+sinuous+1.6f*flash)*load(h));
            };
            brushTrace(87,curl,.063f,sunGold*(flare*2.38f),.15f,.23f,load);
            const float lead=age-1.28f-.074f*j;
            const float amps=sstep(.023f,.14f,lead)*sstep(.43f,.27f,lead);
            if(amps>.02f){
                V fork=field+along*(j*6.37f);
                V end=fork+(along*(j*12.f)+normal*(j*6.1f))*sstep(.0f,.19f,lead);
                lightning(fork,end,.061f,hotPearl*(3.28f*amps),age*18.f,311+j);
            }
        }
        // Breaks of light roll along the slash above and behind the heads.
        // Lock each cinder to one azimuth so the streaks do not sparkle at rest.
        for(int i=1;i<=86;++i){
            const float dx=1.92f*(rnd(341*i)-.41f);
            if(dx>side)continue;
            const float h=sat((dx+1.63f)/(side+1.63f));
            const float spin=fmodf(rnd(i*71)+age*(1.16f+.64f*rnd(i)),1.f);
            V start=strokeAt(h)+normal*((i%2?-1.f:1.f)*(.43f+4.14f*spin)*load(h));
            V p=start+along*(spin*(1.f+4.97f*rnd(i+347)));
            V tint=mix(sunGold,hotPearl,rnd(i*13))*(3.27f*flare*sinf(spin*pi));
            const float unitPx=fxPixel(p);
            spot(p,unitPx*(1.84f+3.1f*sq(rnd(i*97))),tint);
            if(i%5==1){
                lightTrace(3,[&](float k){return p-along*(k*(.36f+1.74f*spin));},
                           unitPx*2.12f,tint,.83f);
            }
        }
        if(age<1.46f)spot(strokeAt(1.f),2.17f,hotPearl*(flash*3.4f));
    }
    if(age<1.46f||age>2.16f)return;
    const float falloff=sstep(2.16f,1.88f,age);
    const float open=sstep(1.58f,1.74f,age);
    // The parted vapour follows the direction of the actual planetary scar.
    // Leave the central opening clear, then unpick it with a fine hot seam.
    for(int sign:{-1,1}){
        const V field=u.eye+u.planet*35.f;
        for(int i=0;i<16;++i){
            float seed=rnd(i+336+sign*31),height=1.3f+seed*2.39f;
            V p=field-along*(7.95f+i*1.3f)-u.planet*(.59f+seed*2.37f);
            p+=normal*((height*.68f+open*(.41f+1.16f*seed))*sign);
            float ebb=falloff*sstep(1.46f,1.58f,age);
            mist(p,2.52f,height,{.112f,.118f,.169f},.59f*ebb,seed+t*.03f);
            mist(p+normal*(sign*(.72f+1.93f*seed)),4.36f,3.8f*seed,
                 {.054f,.062f,.113f},.43f*ebb,seed*.39f+t*.07f);
            if(open<=.04f)continue;
            auto at=[&](int k){
                V q=field-along*(7.64f+k*1.3f)-u.planet*3.1f;
                return q+normal*((.1f+.67f*rnd(k+196))*open*sign);
            };
            const float heat=falloff*sstep(.0f,.19f,open-.031f*i);
            thread(at(i),at(i+1),.027f,.036f,V{1.7f,.41f,.15f}*heat,ivory*(.51f*heat),0,1,3);
        }
    }
}
// Follow the exact 84 contour points in scorchedCourt. The impulse
// crosses the flagstones from the far rim towards the camera. The two
// ragged banks cool at different rates, exposing the charred mesh below.
void courtDischarge(const Duel& g,float age){
    if(cameraShot!=Shot::Shock||age<0.f)return;
    V along=unit(flat(g.finalDir));
    if(len(along)<.9f)along=g.pf;
    const V side=cross(along,Y),origin=side*dot(side,g.player);
    const float half=sqrtf(std::max(1.f,sq(18.14f)-dot(origin,origin)));
    V last{};
    for(int i=0;i<84;++i){
        const int seed=i*38+5;
        const float local=age+.037f-.0034f*i;
        if(local<0)break;
        const float x=lerp(half,-half,i/83.f);
        const V p=origin+along*x+side*(.35f*(rnd(seed+1)-.5f)+.087f*sinf(1.16f*x))+Y*.058f;
        const float fire=sstep(0,.026f,local)*expf(-9.8f*local);
        if(i>0&&dot(p-u.eye,u.forward)>1.65f){
            lightTrace(3,[&](float t0){return mix(last,p,t0);},.032f,hotPearl*(fire*11.f),1.f,1.f);
            if(!(i%2))floorGlint(p,.44f,1.52f,sunGold*(fire*2.9f));
            const float sign=i%2?-1.f:1.f;
            V ray=side*sign*(.39f+.86f*rnd(seed+9))+Y*(.37f+1.93f*rnd(seed+28));
            const float travel=1.f-expf(-local*14.f);
            const auto plume=[&](float h){
                return p+(ray*h+along*(h*h*(rnd(seed+3)-.7f)))*travel;
            };
            if(i%3==1){
                fringe(6,plume,[&](float h){return along*(.34f-.21f*h);},sunGold*(5.2f*fire),.1f);
                mist(plume(.52f),.49f,.65f,{.48f,.24f,.105f},.41f*fire,rnd(seed+13)+local);
            }
            lightTrace(5,plume,.009f,hotPearl*(6.1f*fire),.72f,.0f);
            mote(plume(1.f),ray,.155f,.023f,sunGold*(7.f*fire));
        }
        last=p;
    }
}
void finale(const Duel& g,V d){
    const float age=g.ult();
    courtDischarge(g,age-presentation::Court);
    const V hand=(hero.L+hero.R)*.5f,side=cross(d,Y);
    if(age<presentation::HandShot){
        // The motes catch the same gold as the irises in the extreme
        // close-up. A margin either side keeps the pupils and brows clear.
        const float glow=sstep(.045f,.24f,age);
        const float depth=dot(hero.eyes-u.eye,u.forward);
        const float frame=depth/u.focal;
        if(glow>0 && frame>.001f){
            for(int j:{-1,1}){
                const V rim=hero.eyes+u.right*(j*frame*1.41f)-u.forward*.026f;
                spot(rim,frame*.71f,sunGold*(.21f*glow),frame*.42f,.29f*j);
                for(int i=1;i<=34;++i){
                    const float seed=rnd(79*i+11+j);
                    const float h=fmodf(rnd(367*i+j)+age*(.91f+.91f*seed),1.f);
                    const float breadth=(.97f+.63f*seed+.24f*h)*frame;
                    const float altitude=(.82f*(rnd(411*i+j)-.5f)+.51f*h*h)*frame;
                    V p=hero.eyes+u.right*(breadth*j)+u.up*altitude-u.forward*(.018f+.044f*seed);
                    const float gain=glow*sinf(h*pi)*(.52f+.48f*seed);
                    spot(p,fxPixel(p)*(1.36f+4.58f*sq(rnd(161*i))),hotPearl*(gain*2.45f));
                }
            }
        }
        return;
    }
    if(age<presentation::Energy)return;
    const bool insert=age<presentation::Wide;
    const float spark=sstep(presentation::Energy,.565f,age);
    const float handHeat=insert ? .54f*spark : sstep(1.49f,1.22f,age);
    for(int j:{0,1})ignite(j,j?hero.L:hero.R,d,handHeat,age,insert);
    if(insert){
        const V left=hands[1].valid?hands[1].middlePad:hero.L;
        const V right=hands[0].valid?hands[0].middlePad:hero.R;
        const V lift=u.forward*(-.021f);
        stream(left+lift,right+lift,sunGold,.004f,3,handHeat,.004f);
        // The bright seed stays attached to the contacting pads, in
        // the notch under the index fingers. Keep its size on the lens.
        const V focus=mix(left,right,.5f)+lift+u.up*.004f;
        const float pixel=fxPixel(focus);
        spot(focus,pixel*63.f,sunGold*(.89f*spark));
        spot(focus,pixel*38.f,hotPearl*(1.72f*spark),pixel*3.1f,.19f);
        spot(focus,pixel*13.4f,hotPearl*(8.1f*spark));
        return;
    }
    gateOfClouds(age);
    skyBlade(g,hand,age);
    if(age<1.53f){
        float open=sstep(presentation::Wide,1.02f,age),fire=sstep(1.05f,1.24f,age),fade=sstep(1.53f,1.23f,age);
        const float pinch=squeeze(1.23f-age);
        open*=1.f-.29f*pinch;
        float theta=1.48f-2.55f*sstep(1.11f,1.35f,age);
        V direction=d*cosf(theta)+Y*sinf(theta),tip=hand+direction*(.47f+6.6f*open);
        V tint=mix(sunGold,gold,fire)*(1.f+.35f*pinch);
        V normal=unit(cross(side,direction));
        V edge=unit(side+normal*.38f);
        auto spine=[&](float h){return mix(hand,tip,h);};
        auto blade=[&](float h){return edge*(.345f*open*powf(std::max(0.f,sinf(h*pi)),.47f));};
        fringe(34,spine,blade,sunGold*(2.77f*fade));
        lightTrace(34,spine,.061f,hotPearl*(4.21f*fade),.6f);
        if(fire>.01f)lightning(hand,tip,.016f,tint*(fire*fade*2.39f),age*22.f,32);
        for(int sign:{-1,1}){
            auto trim=[&](float h){return spine(h)+blade(h)*(sign*(.64f+.12f*sinf(h*39+t)))+normal*.07f;};
            stroke(48,trim,[&](float h){return .027f*sinf(h*pi);},[&](float){return ivory*(2.9f*fire*fade)+sunGold*fade;},4);
            stream(hand+side*(sign*.11f),tip,tint,.24f,7,fade*(.37f+.49f*open),.24f);
        }
        seal(g.player+Y*.103f,Y,2.53f*open,tint,.64f*fade,-t,20);
        for(int i=0;i<76;i++){
            float f=fmodf(age*1.14f+rnd(i*37),1.f);
            V line=unit({rnd(i*13)-.5f,rnd(i*23)-.5f,rnd(i*17)-.5f});
            mote(hand+line*(.31f+3.74f*(1-f)),-line,.33f,.027f,tint*(3.13f*fade*sinf(f*pi)));
        }
    }
}
void choreography(const Duel& g,V d){
    if(g.state==State::Title)return;
    if(g.revealing()){
        float beat=g.cutaway(),intensity=sstep(.02f,.47f,beat);
        for(int j:{-1,1}){
            V start=boss.eyes+u.forward*.25f+u.right*(j*.26f)-Y*.33f;
            particles(Mist::Kiln,start,beat);
            stream(start,start+Y*.89f+u.right*(j*.093f),cinnabar,.069f,6,intensity*.63f);
        }
        return;
    }
    const float age=g.ult(),parry=g.t-g.parryAt;
    if(age>=0){fractureSky(g,d);finale(g,d);}
    else {
        const size_t startSilk=silk.v.size(),startArc=fx.v.size();
        adversary(g);
        clearSilhouette(startSilk,boss.eyes,.36f);
        clearLight(startArc,boss.eyes,.31f);
        casting(g,d);
        clearLight(startArc,hero.eyes,.34f);
    }
    if(age<0||(age>=1.23f&&age<2.74f)){
        const size_t contact=silk.v.size(),sparks=fx.v.size();
        impacts(g);
        // The impact clock freezes during the reveal. On returning to the
        // fight the fresh burst must not paint over the entire opponent.
        if(age<0){
            clearSilhouette(contact,boss.eyes,g.phase2?.13f:.36f);
            clearLight(sparks,boss.eyes,g.phase2?.12f:.33f);
            clearLight(sparks,hero.eyes,.32f);
        }
    }
    float power=age>=0?sstep(.68f,.95f,age)*sstep(1.85f,1.33f,age):
        sstep(0,.25f,parry)*sstep(1.76f,.91f,parry);
    if(age<0&&g.castTime>=g.parryAt)power*=sstep(.39f,0,g.t-g.castTime);
    const size_t guardian=silk.v.size(),aura=fx.v.size();
    dragon(g.player+Y,d,t,power);
    clearSilhouette(guardian,age>=0?hero.eyes:boss.eyes,.18f);
    clearLight(aura,hero.eyes,.13f);
    clearLight(aura,boss.eyes,.17f);
}
