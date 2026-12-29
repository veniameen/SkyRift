// Included in Stage. The guardian has no simulation history. Its spine, scale
// crests, jaw hinge and the wake of torn filaments all sample the same pose.
void dragon(V origin, V facing, float phase, float power) {
    if(power<.012f || u.cinematic>1.5f)return;
    const bool finalCast=u.cinematic>.5f;
    const float age=finalCast?u.cut+1.23f:u.timing.x;
    const float rise=sstep(finalCast?.52f:0.f,finalCast?.91f:.34f,age);
    const float pounce=sstep(finalCast?1.08f:.78f,finalCast?1.40f:1.13f,age);
    const float shed=sstep(finalCast?1.30f:.98f,finalCast?1.85f:1.76f,age);
    const float heat=sstep(.01f,.51f,power)*sstep(0,.35f,rise);
    const float crestHeat=finalCast?sstep(.96f,1.17f,age)*sstep(1.48f,1.23f,age):0.f;
    // Keep an amber shadow below the scales and a separate luminous
    // rim on the crest, gradually whitening as the dragon takes flight.
    const V ink{.045f,.007f,.003f},lagoon{.37f,.096f,.009f},ice{1.f,.79f,.38f};
    const V flame{1.f,.456f,.027f},pearl=mix(ice,V{1.f,.93f,.74f},crestHeat);
    const V deep=unit(flat(u.forward)*.83f+flat(facing)*.17f);
    const V across=unit(cross(deep,Y));
    const float depth=dot(origin-u.eye,u.forward);
    const float room=depth*u.aspect/std::max(.8f,u.focal)+dot(origin-u.eye,u.right);
    const float frame=finalCast?1.09f:std::clamp(room*.265f,.43f,.706f);
    const float scale=frame*(.14f+.86f*rise);
    const float drift=.12f*sinf(phase*4.3f);
    const float beat=phase*6.4f;
    const V source=finalCast?mix(hero.L,hero.R,.5f):hero.R;
    const V base=mix(source,origin,rise);
    auto place=[&](float x,float y,float z) {
        return base+(across*x+Y*y+deep*z)*scale;
    };
    // Birth fans out of the palm. The narrow counter curls in the empty
    // shoulder of the gameplay camera. The sky-cast launches into the cut.
    const V leap=finalCast?V{.20f,1.14f,1.65f}:V{.47f,.46f,1.75f};
    const V skull={-1.62f+.08f*sinf(beat*.41f), (finalCast?2.36f:1.21f)+drift, .37f};
    const V nodes[]={
        skull,{-1.97f,skull.y-.04f,.52f},{-2.11f,skull.y+.56f,1.11f},
        {-1.62f,skull.y+1.61f,1.08f},{-.39f,skull.y+2.06f,.89f},
        {.86f,skull.y+1.28f,1.02f},{.83f,skull.y-.08f,1.09f},
        {-.68f,.39f,.66f},{-1.47f,.08f,.19f},{-1.54f,-.41f,-.47f},
        {-.77f,-.66f,-.94f},{.32f,-.71f,-.72f},{.91f,-.48f,.05f},
        {.57f,-.24f,.89f},{-.55f,-.39f,1.23f},{-1.73f,-.73f,1.16f},
        {-2.6f,-.27f,.93f},{-2.94f,.18f,.18f}
    };
    constexpr int steps=5, rings=(std::size(nodes)-1)*steps;
    struct Rib {
        V p,along,up,side;
        float radius,light,alpha,solid;
        V ray(float a)const{return up*cosf(a)+side*sinf(a);}
    };
    std::array<Rib,rings+1> spine{};
    auto curve=[](V a,V b,V c,V d,float h){
        return b+((c-a)+((a*2.f-b*5.f+c*4.f-d)+(-a+b*3.f-c*3.f+d)*h)*h)*(.5f*h);
    };
    for(int i=0;i<=rings;++i){
        const int j=std::min(i/steps,rings/steps-1);
        const float h=float(i)/rings;
        const float wave=beat*.76f-h*15.3f;
        const float ripple=h*(.51f+.64f*shed);
        V p=curve(nodes[std::max(0,j-1)],nodes[j],nodes[j+1],nodes[std::min(rings/steps,j+2)],float(i)/steps-j);
        p+=V{.46f*sinf(wave),.26f*cosf(wave),.81f*sinf(wave-1.42f)}*ripple;
        p+=leap*(sq(1-h)*pounce);
        // Keep the crossing below the robe and above the court.
        p.y=std::max(p.y,-.89f);
        Rib& r=spine[i];
        r.p=place(p.x,p.y,p.z);
        const float reveal=sstep(h-.14f,h+.17f,1.19f*rise);
        const float erode=sstep(h-.43f,h+.22f,1.62f*shed-.43f);
        r.alpha=heat*reveal*(1.f-erode)*(1.f-.7f*sstep(.51f,.81f,h));
        r.radius=scale*(.208f+.014f*sinf(wave))*(1.f-.46f*h-.515f*sq(sq(h)))*(.22f+.78f*reveal);
        r.light=.17f+.83f*sq(sq(.5f+.5f*cosf(beat*1.38f-h*18.f)));
        r.solid=sstep(.061f,.51f,r.alpha)*sstep(35,21,float(i));
    }
    auto vertex=[&](V p,V n,V c,float x,float y,float alpha){
        silk.v.push_back({p,n,c,x,y,0.f,alpha});
    };
    auto bridge=[&](int a,int b,int sides){
        for(int k=0;k<sides;++k){
            silk.tri(a+k,a+k+1,b+k);
            silk.tri(b+k,a+k+1,b+k+1);
        }
    };
    // Parallel transport keeps the belly seam continuous through both bends.
    V back=Y;
    constexpr int facets=12;
    for(int i=0;i<=rings;++i){
        Rib& r=spine[i];
        r.along=unit(spine[std::min(i+1,rings)].p-spine[std::max(0,i-1)].p);
        r.side=unit(cross(r.along,back));
        back=r.up=cross(r.side,r.along);
        // The upper coil has a solid core. Its gradual taper leaves the
        // lower loops as ether around the hero's body and feet.
        const int row=int(silk.v.size()),core=int(debris.v.size());
        const V view=unit(u.eye-r.p);
        for(int k=0;k<=facets;++k){
            const float s=float(k)/facets;
            const V n=r.ray(s*tau);
            const float grazing=sq(1.f-std::abs(dot(n,view)));
            if(i<=35)debris.v.push_back({r.p+n*(r.radius*r.solid),n,
                mix(ink,lagoon,.22f+r.light*.31f)+flame*(.41f*grazing),.39f,.32f,.39f+r.light*.42f});
            vertex(r.p+n*r.radius,n,mix(ink,lagoon,.13f+r.light*.11f)+flame*(.26f*grazing),
                   i*.028f,s,r.alpha*(.84f-.64f*r.solid));
        }
        if(i)bridge(row-facets-1,row,facets);
        if(i&&i<=35)joinRows(debris,core-facets-1,core,facets);
    }
    // Alternate offset rows of scallops along the existing ribs. The opaque
    // neck uses raised metal inlay, so depth fade cannot dissolve its rims.
    // Only the tapered, translucent tail still uses the silk shader.
    int scaleRow=0;
    for(int i=2;i<rings-2;i+=i<35?1:2){
        const Rib& r=spine[i];
        const int slices=finalCast&&i>=10&&i<35?2:1;
        const int count=i<35?8:6;
        const float width=tau/count;
        const V view=unit(u.eye-r.p);
        const V axis=(spine[i+1].p-r.p)*(1.f/slices);
        const float reach=std::min(len(axis)*(i<35?.44f:.75f),r.radius*.52f);
        const float lip=std::min(fxPixel(r.p)*(1.12f+.47f*sq(dot(view,r.along))),r.radius*.13f);
        const bool metal=i<30;
        Mesh& skin=metal?debris:silk;
        for(int row=0;row<slices;++row,++scaleRow){
            if(r.alpha<.013f)continue;
            const V mid=r.p+axis*(row+.5f);
            for(int k=0;k<count;++k){
                const float center=(k+(scaleRow%2?.5f:0.f))*width;
                const float front=sstep(-.25f,.31f,dot(r.ray(center),view));
                if(front<.01f)continue;
                const float glint=.55f+.45f*rnd(scaleRow*11+k);
                const float wave=sq(sq(.5f+.5f*cosf(beat*1.38f-i*.21f+center*.51f)));
                // Gold travels from chest to muzzle as the dragon inhales.
                const float ember=sq(.5f+.5f*cosf(.26f*i+beat*1.52f+.51f*center));
                const V dye=mix(flame,pearl,.19f+.35f*wave+.33f*ember);
                const float edge=front*glint*(.83f+1.21f*wave+.49f*ember);
                for(int j=0;j<=4;++j){
                    const float f=j*.25f,crest=sinf(pi*f);
                    const V n=r.ray(center+(f-.5f)*width);
                    const float relief=(1.03f+.06f*crest)*r.radius*(metal?r.solid:1.f);
                    const V p=mid+n*relief+r.along*((crest-.42f)*reach);
                    const int start=int(skin.v.size());
                    if(metal){
                        const V bevel=unit(n+r.along*.44f);
                        skin.v.push_back({p-r.along*lip,n,lagoon*(.68f+.56f*ember),.53f,.37f,.43f});
                        skin.v.push_back({p+r.along*lip,bevel,dye*edge,.43f,.27f,1.46f+.58f*ember});
                    }else{
                        const V c=dye*(edge*2.35f);
                        const float st=scaleRow*.061f;
                        vertex(p-r.along*lip,n,c*.34f,st,f,r.alpha);
                        vertex(p+r.along*lip,n,c,st+.026f,f,r.alpha);
                    }
                    if(j)joinRows(skin,start-2,start,1);
                }
            }
        }
    }
    // Dorsal fire combs into individual pennants. Each has a dark root, a
    // white-gold edge and a lean that lags the wave in the spine.
    for(int i=2;i<rings-4;i+=4){
        const Rib& r=spine[i];
        if(r.alpha<.01f)continue;
        const float f=beat-i*.32f;
        const float extent=(1.17f+.63f*rnd(i)+.26f*sinf(f))*r.radius;
        const int row=int(silk.v.size());
        for(int k=0;k<=5;++k){
            const float h=k*.2f;
            const V n=r.ray(.32f*sinf(f-2.f*h));
            const V p=r.p+n*(.85f*r.radius+extent*h*(1.f-.59f*h))
                        +r.along*(h*(h+.74f)*extent);
            const V w=(n-r.along*.53f)*(r.radius*.41f*(1.f-h*h));
            vertex(p-w,r.side,lagoon*.5f,h,0.f,r.alpha*.36f);
            vertex(p+w,r.side,mix(flame,pearl,h)*(.64f+r.light),h,1.f,r.alpha*(1.f-.81f*h*h));
            if(k)bridge(row+(k-1)*2,row+k*2,1);
        }
    }
    // A continuous ventral filament rides just above the scales. Face its
    // narrow cross section to the lens even as the belly rolls edge-on.
    for(int line=0;line<2;++line){
        const int start=int(silk.v.size());
        for(int i=0;i<=rings;++i){
            const Rib& r=spine[i];
            const float h=float(i)/rings;
            const float a=line==0?pi:line*2.35f+4.4f*h+.39f*sinf(beat*.56f-h*13.f);
            const V n=r.ray(a);
            const V p=r.p+n*(1.08f*r.radius+(line?scale*(.03f+.16f*h):.036f*r.solid));
            const V side=line?cross(r.along,n)*(scale*.008f*(1.f-.77f*h)):
                unit(cross(r.along,u.forward))*std::min(fxPixel(p)*1.48f,r.radius*.115f);
            const V c=line?flame*(.84f+1.61f*r.light):pearl*(2.54f+2.07f*r.light);
            vertex(p-side,n,c,i*.03f,.42f,r.alpha);
            vertex(p+side,n,c,i*.03f,.58f,r.alpha);
            if(i)bridge(start+2*(i-1),start+2*i,1);
        }
    }
    for(int j=1;j<=68;++j){
        const int i=int(rnd(19*j)*rings);
        const Rib& r=spine[i];
        const float h=fmodf(rnd(j*43)+phase*(.78f+.52f*rnd(j*11)),1.f);
        const V n=r.ray(tau*rnd(j*31));
        const V curl=n*(.19f+.62f*shed)+r.along*.47f+Y*(.27f+.41f*h);
        const V p=r.p+n*r.radius+curl*(scale*h*h);
        const float opacity=std::max(r.alpha,shed*heat)*sinf(pi*h);
        if(opacity>.025f)
            mote(p,unit(curl),(.041f+.18f*sq(rnd(j)))*scale,.012f*scale,
                 mix(flame,ice,rnd(j*15))*(opacity*2.9f));
    }

    const float show=spine[0].alpha;
    if(show<.012f)return;
    const V crown=spine[0].p;
    if(finalCast){
        // A soft corona interleaves with the curved neck. All sparks live
        // above the actors, on the windward half of the same rib sequence.
        for(int i=1;i<34;i+=3){
            const auto& rib=spine[i];
            const V n=unit(cross(rib.along,u.forward));
            for(int j:{-1,1}){
                const V p=rib.p+n*(rib.radius*.97f*j);
                spot(p,rib.radius*1.75f,flame*((.34f+.27f*rib.light)*rib.alpha));
            }
        }
        for(int j=0;j<94;++j){
            int index=1+int(31.f*rnd(317+j*61));
            const auto& r=spine[index];
            float driftAge=fmodf(rnd(371+j*53)+phase*(.76f+.55f*rnd(j*311)),1.f);
            V normal=r.ray(rnd(83*j)*tau);
            const float burst=(.54f+1.14f*rnd(j*73+1))*driftAge;
            V p=r.p+normal*(r.radius+.57f*burst)+r.along*(.64f*burst)
                   +Y*(.63f*burst+.11f*driftAge*driftAge);
            const float size=fxPixel(p)*(1.77f+3.99f*sq(rnd(j*27)));
            const float gain=r.alpha*sinf(pi*driftAge);
            V glow=mix(flame,pearl,rnd(j*39))*(3.28f*gain);
            spot(p,size,glow,size*.76f,j*.74f);
            if(j%8==0){
                const float flutter=.49f+.44f*sinf(9.f*beat+j);
                for(float sign:{-1.f,1.f})
                    spot(p+u.right*(sign*size*flutter),size*.69f,flame*(2.72f*gain),size*1.62f,sign*flutter);
            }
        }
    }
    const float pitch=(finalCast?.015f:-.11f)+.065f*cosf(beat*.71f)+pounce*(finalCast?.36f:.25f);
    const V gaze=unit(across-deep*(.49f-.19f*pounce)+Y*pitch);
    const float bank=.095f*sinf(beat*.6f)-.15f*pounce;
    const V cheek=unit(cross(Y,gaze));
    const V right=cheek*cosf(bank)+cross(gaze,cheek)*sinf(bank);
    const V high=cross(gaze,right);
    // Enlarge and lengthen the silhouette independently of the trailing mane.
    const float faceScale=scale*(finalCast?1.84f:1.23f);
    auto head=[&](float x,float y,float z){return crown+(right*x+high*y+gaze*(1.12f*z))*faceScale;};
    const float gape=.28f+.09f*sq(.5f+.5f*sinf(beat))+.18f*pounce;
    auto jaw=[&](float x,float y,float z){
        return head(x,-.11f+y*cosf(gape)-z*sinf(gape),.075f+z*cosf(gape)+y*sinf(gape));
    };
    // Cubic lofts with independent widths and heights for the skull, muzzle,
    // gums and brow. Transport the wide axis to avoid flipping a curved tip.
    struct Knot {V p;float w,h=0;};
    auto loft=[&](std::initializer_list<Knot> knots,V vertical,V root,V tip,int sides=7,int sub=2,bool solid=false,bool plated=false){
        Mesh& mesh=solid?debris:silk;
        const Knot* q=knots.begin();
        const int last=int(knots.size())-1;
        V wide{};
        for(int j=0;j<=last*sub;++j){
            const float f=float(j)/(last*sub);
            const int k=std::min(last-1,j/sub);
            const float h=float(j)/sub-k;
            const V a=q[std::max(k-1,0)].p,b=q[k].p,c=q[k+1].p,d=q[std::min(last,k+2)].p;
            const V p=curve(a,b,c,d,h);
            const V along=unit(curve(a,b,c,d,h+.02f)-curve(a,b,c,d,h-.02f));
            if(!j||std::abs(dot(wide,along))>.98f){
                wide=unit(cross(std::abs(dot(vertical,along))<.96f?vertical:
                                 std::abs(along.x)<.8f?X:Z,along));
            }
            const V up=unit(cross(along,wide));
            wide=cross(up,along);
            const float x=lerp(q[k].w,q[k+1].w,h);
            auto height=[](const Knot& v){return v.h>0?v.h:v.w;};
            const float y=lerp(height(q[k]),height(q[k+1]),h);
            const int row=int(mesh.v.size());
            for(int m=0;m<=sides;++m){
                const float s=float(m)/sides;
                const float co=cosf(s*tau),si=sinf(s*tau);
                const V n=unit(wide*(co*y)+up*(si*x));
                const float rim=sq(1.f-std::abs(dot(n,unit(u.eye-p))));
                const V radial=(wide*(co*x)+up*(si*y))*faceScale;
                V dye=mix(root,tip,f)*(.68f+rim*.38f);
                if(solid){
                    // Occlude the far eye, lower fangs and opposing whisker.
                    // Trace the near profile with one thin line of reflected light.
                    // Offset the cheek plates on adjacent rows. Tie the relief
                    // and gilding to the loft so both stay fixed during a turn.
                    float relief=1.f;
                    if(plated){
                        const float edge=sq(sq(.5f+.5f*cosf(2.31f*j+1.54f*si+1.12f*cosf(4.f*s*tau))));
                        const float gilding=edge*sstep(.11f,.43f,f)*sstep(1.f,.84f,f);
                        relief+=.085f*gilding;
                        dye=dye*(.68f+.24f*std::abs(co))+flame*(gilding*(finalCast?.73f:.42f));
                    }
                    V at=p+radial*(relief*sstep(.01f,.55f,show));
                    mesh.v.push_back({at,n,dye+flame*(.52f*rim*rim),.46f,.21f,.51f+.64f*rim});
                }else vertex(p+radial,n,dye+flame*(.055f*rim),f,s,show);
            }
            if(j)joinRows(mesh,row-sides-1,row,sides);
        }
    };
    // Six ink-dark tufts on each side, each splitting into two luminous
    // strands. Their delayed tips carry the motion out past the horns.
    for(float side:{1.f,-1.f}){
        for(int j=0;j<12;j+=2){
            const float theta=-1.42f+.29f*j;
            const V out=right*(side*cosf(theta))+high*sinf(theta);
            const float delay=beat*1.22f-j*.57f+side;
            const float reach=(finalCast?1.39f:.92f)+.72f*rnd(317*j+19);
            const V seed=crown+out*(scale*.19f)+gaze*(scale*(.065f-.012f*j));
            auto lock=[&](float h){
                const float f=delay-5.8f*h;
                const V v=out*(.48f*sinf(h*pi*.76f)+.27f*h+.13f*h*cosf(f))
                          +high*(.32f*h*h+.22f*h*sinf(f)) - gaze*(reach*h);
                return seed+v*scale;
            };
            // Break the silhouette with a curling brush tip. A second,
            // delayed fibre lifts into the wind separately from its root.
            fringe(11,lock,[&](float h){
                return out*(scale*(.122f+.076f*sinf(delay-5.f*h))*sinf(pi*h));
            },flame*(2.19f*show),.21f);
            lightTrace(19,lock,.028f*scale,mix(ice,flame,rnd(697*j+5))*(3.2f*show),.16f);
            const V tip=lock(.84f);
            spot(tip,scale*.156f,flame*(.87f*show));
            for(int fork:{-1,1}){
                const float split=fork*side;
                const V dye=mix(flame,pearl,.46f+.29f*split);
                V previous=seed;
                for(int k=0;k<=14;++k){
                    const float h=float(k)/14.f;
                    const float curl=sinf(delay+fork*.84f-h*5.2f);
                    const V p=lock(.12f+h*(1.02f+.13f*split))+
                        (out*(.042f+.095f*h*h+fork*.052f*curl)+high*(.13f*split*h))*scale;
                    const float width=std::min(.015f*scale,fxPixel(p)*1.71f);
                    const V w=unit(cross(p-previous,u.forward))*(width*(1.f-h*h));
                    const float strength=(1.34f+1.48f*sq(curl))*(.36f+.64f*sinf(pi*h));
                    const int start=int(silk.v.size());
                    vertex(p-w,out,dye*strength,h,.33f,show);
                    vertex(p+w,out,dye*(strength*1.62f),h,.47f,show);
                    if(k)bridge(start-2,start,1);
                    previous=p;
                }
            }
        }
    }
    loft({{head(0,0,-.52f),.082f},{head(0,.01f,-.27f),.235f,.216f},
          {head(0,.039f,-.025f),.316f,.255f},{head(0,.047f,.136f),.295f,.208f},
          {head(0,.016f,.285f),.221f,.148f},{head(0,.015f,.47f),.159f,.088f},
          {head(0,.044f,.664f),.181f,.112f},{head(0,.056f,.766f),.119f,.058f},
          {head(0,.056f,.79f),.008f}},high,ink,lagoon*.86f,14,3,true,true);
    loft({{head(0,.16f,-.34f),.031f},{head(0,.286f,-.105f),.105f,.042f},
          {head(0,.254f,.11f),.092f,.052f},{head(0,.142f,.361f),.039f,.028f},
          {head(0,.125f,.48f),.021f},{head(0,.18f,.666f),.005f}},high,lagoon,pearl*1.63f);
    loft({{jaw(0,.01f,-.17f),.135f,.093f},{jaw(0,-.018f,.05f),.202f,.071f},
          {jaw(0,-.041f,.32f),.153f,.051f},{jaw(0,-.032f,.53f),.131f,.045f},
          {jaw(0,.006f,.637f),.102f,.035f},{jaw(0,.036f,.671f),.008f}},high,ink,lagoon*.87f,11,2,true,true);
    loft({{jaw(0,.02f,-.02f),.088f},{jaw(0,.035f,.138f),.153f,.052f},
          {jaw(0,.017f,.313f),.132f,.032f},{jaw(0,.016f,.534f),.073f,.018f},
          {jaw(0,.031f,.603f),.01f}},high,ink,ink,8);

    for(float side:{1.f,-1.f}){
        auto half=[&](float x,float y,float z){return head(x*side,y,z);};
        const V glint=half(.326f,.106f,.233f);
        spot(glint,.114f*faceScale,flame*(show*2.5f));
        spot(glint,.17f*faceScale,pearl*(show*3.7f),.008f*faceScale,.145f);
        // Slanted almond socket, a concentrated white glint and curling brow.
        loft({{half(.166f,.046f,.332f),.01f},{half(.24f,.078f,.239f),.063f,.052f},
              {half(.29f,.126f,.13f),.058f,.067f},{half(.335f,.19f,.032f),.01f}},
             high,ink,ink,8,2,true);
        loft({{half(.198f,.063f,.32f),.004f},{half(.265f,.091f,.246f),.059f,.043f},
              {half(.316f,.126f,.158f),.028f,.021f},{half(.348f,.168f,.072f),.001f}},
             high,ivory*6.37f,ice*3.1f,8);
        loft({{half(.314f,.056f,.236f),.004f},{half(.323f,.091f,.246f),.011f,.013f},
              {half(.314f,.127f,.247f),.003f}},gaze,ink,ink,6,2,true);
        loft({{half(.128f,.142f,.349f),.009f},{half(.231f,.156f,.24f),.061f,.05f},
              {half(.324f,.202f,.07f),.064f,.044f},{half(.402f,.22f,-.121f),.039f},
              {half(.434f,.348f,-.34f),.002f}},high,lagoon,pearl*.95f);
        loft({{half(.145f,.078f,.38f),.005f},{half(.242f,.023f,.234f),.026f},
              {half(.339f,.027f,.134f),.046f,.023f},{half(.448f,.098f,-.069f),.004f}},
             high,ink,ice*1.27f);
        // Curling upper lip, nose flare and recurved canine teeth.
        loft({{half(.421f,.07f,-.205f),.003f},{half(.307f,-.05f,.06f),.071f,.054f},
              {half(.207f,-.084f,.273f),.048f,.029f},{half(.161f,-.041f,.438f),.029f},
              {half(.186f,-.027f,.607f),.042f,.037f},{half(.105f,-.01f,.749f),.034f},
              {half(0,.012f,.787f),.016f}},high,lagoon,flame*1.21f);
        loft({{half(.07f,.13f,.749f),.005f},{half(.139f,.15f,.701f),.036f,.047f},
              {half(.193f,.128f,.625f),.015f}},high,ink,ink,7,2,true);
        loft({{half(.028f,.122f,.777f),.003f},{half(.118f,.185f,.725f),.012f},
              {half(.195f,.157f,.662f),.021f},{half(.214f,.089f,.587f),.004f}},
             high,flame,pearl*1.38f,5);
        // A scissor bite. Recess the small teeth behind the longer canines.
        struct Tooth {float x,y,z,length,width;};
        for(const Tooth tooth: {Tooth{.204f,-.088f,.247f,.077f,.021f},
                            Tooth{.173f,-.081f,.335f,.058f,.016f},
                            Tooth{.151f,-.066f,.411f,.101f,.022f},
                            Tooth{.145f,-.052f,.479f,.067f,.016f},
                            Tooth{.161f,-.039f,.591f,.193f,.034f},
                            Tooth{.133f,-.024f,.692f,.085f,.018f}}){
            loft({{half(tooth.x,tooth.y+.017f,tooth.z),tooth.width},
                  {half(tooth.x,tooth.y-.4f*tooth.length,tooth.z+.06f*tooth.length),tooth.width*.64f},
                  {half(tooth.x-.013f,tooth.y-tooth.length,tooth.z-.35f*tooth.length),.001f}},
                 right,flame*.63f,pearl*2.1f,4,1);
        }
        for(const Tooth tooth:{Tooth{.139f,-.009f,.262f,.062f,.017f},
                           Tooth{.124f,-.014f,.398f,.087f,.022f},
                           Tooth{.114f,-.01f,.534f,.055f,.014f},
                           Tooth{.092f,.008f,.608f,.122f,.024f}}){
            loft({{jaw(side*tooth.x,tooth.y,tooth.z),tooth.width},
                  {jaw(side*tooth.x,tooth.y+.42f*tooth.length,tooth.z+.006f),tooth.width*.68f},
                  {jaw(side*tooth.x,tooth.y+tooth.length,tooth.z-.28f*tooth.length),.001f}},
                 right,lagoon,pearl*1.76f,4,1);
        }
        // Split crown. Three outer tines grow from a single long swept horn.
        const V root=half(.18f,.183f,-.113f);
        const V fork=half(.28f,.444f,-.438f);
        const V tip=half(.36f,.81f,-1.03f);
        loft({{root,.092f},{half(.227f,.336f,-.265f),.073f},{fork,.057f},
              {half(.363f,.5f,-.692f),.04f},{half(.391f,.62f,-.876f),.021f},{tip,.002f}},
             high,lagoon,pearl*1.1f,8,2,true);
        loft({{half(.247f,.37f,-.314f),.052f},{half(.174f,.543f,-.371f),.03f},
              {half(.143f,.68f,-.48f),.014f},{half(.164f,.747f,-.563f),.001f}},
             high,flame*.54f,ice*1.64f,5);
        loft({{fork,.05f},{half(.44f,.415f,-.516f),.032f},{half(.538f,.47f,-.651f),.013f},
              {half(.567f,.566f,-.789f),.001f}},high,flame*.63f,pearl*1.44f,5);
        loft({{half(.357f,.5f,-.668f),.026f},{half(.327f,.602f,-.689f),.017f},
              {half(.281f,.705f,-.807f),.001f}},high,flame,ice,5);
        // Barbels start on the muzzle and trace two asymmetric, trailing waves.
        auto whisker=[&](float h){
            const float wave=8.91f*h-1.11f*sinf(beat*.68f+side);
            const float stretch=finalCast?1.34f:1.f;
            const float x=.185f+1.17f*h+.27f*h*sinf(wave*1.16f);
            const float y=.051f+.23f*sinf(pi*h)+.49f*h*cosf(wave+side);
            const float z=.626f+.26f*sinf(h*5.7f)-1.75f*h*stretch;
            return half(x,y,z);
        };
        lightTrace(42,whisker,scale*(finalCast?.024f:.015f),mix(flame,ice,.32f)*(3.45f*show),.95f);
        lightTrace(34,[&](float h){
            return whisker(h)+high*(.097f*scale*h*sinf(beat*.63f+side-6.93f*h));
        },scale*.011f,flame*((finalCast?2.45f:1.68f)*show),.7f);
        for(int i=0;i<4;i+=2){
            const float flutter=.103f*sinf(beat-i*.7f+side);
            const float z=.536f-i*.061f;
            loft({{jaw(.041f*side,-.068f,z),.022f},{jaw(.098f*side,-.167f,z-.096f),.038f},
                  {jaw(.133f*side,-.237f+flutter,z-.291f),.023f},
                  {jaw(.18f*side,-.282f+flutter,z-.607f),.013f},
                  {jaw((.25f+flutter)*side,-.406f,z-.89f),.001f}},
                 right,ink,ice*.72f,5);
        }
    }
    // A matched pair of small grasping foreclaws. They pitch towards the
    // release, trailing below the shoulder rather than obscuring the jaw.
    for(float side:{1.f,-1.f}){
        const V root=spine[4].p;
        const V spread=right*side;
        const V elbow=root+(spread*.39f-gaze*.22f-Y*.38f)*scale;
        const V wrist=elbow+(spread*.093f+gaze*.32f-Y*(.26f-.19f*pounce))*scale;
        const V pad=wrist+(gaze*.168f-Y*.042f)*scale;
        loft({{root,.106f},{mix(root,elbow,.43f),.123f},{elbow,.073f},
              {mix(elbow,wrist,.32f),.088f},{wrist,.051f},{pad,.093f,.053f}},spread,
             lagoon,flame*.74f,8);
        for(int j=-1;j<=1;++j){
            const V knuckle=pad+(gaze*.116f+spread*(.074f*j)+Y*.037f)*scale;
            const V toe=knuckle+(gaze*.095f+spread*(.042f*j)-Y*.051f)*scale;
            const V hook=toe+(gaze*.03f-Y*.117f)*scale;
            loft({{pad,.038f},{knuckle,.035f},{toe,.023f},{mix(toe,hook,.57f)+gaze*(.024f*scale),.016f},
                  {hook,.001f}},spread,lagoon,pearl*1.66f,5);
        }
    }
}
