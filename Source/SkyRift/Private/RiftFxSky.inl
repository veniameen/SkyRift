// Included in rift::Stage. All distances in the fracture model are in radii.
// The angular radius, line of cut and texture coordinates match M_FX_Cosmos.
// Tear takes place at the guardian. The blade still has 0.37 s to fly
// before it reaches the atmosphere. Keep the two shaders on the same
// clock and meet the original break, shock and satellite times exactly.
static float skyCut(float cut){
    if(cut>=.69f)return cut;
    if(cut<.37f)return cut-.37f;
    return (cut-.37f)*(.69f/.32f);
}

struct CrustPlate {
    V pole;
    std::vector<V> rim;
    float reach=0.f;
};

static std::vector<CrustPlate> fracturePattern(){
    // Clip tangent planes against the bisectors of spherical Voronoi sites.
    // A dense fault near the exit wound favours a broken eastern limb, while
    // broad, heavy plates on the other side keep the orb's silhouette.
    std::vector<V> sites;
    for(int i=0;i<48;++i){
        float y=(i+.33f+.34f*rnd(251+i))/24.f-1.f;
        sites.push_back(pair(2.399963f*i+.29f*rnd(i))*sqrtf(1-y*y)+Y*y);
    }
    for(int i=0;i<23;++i){
        float a=-.28f+i*.085f;
        V p=unit(pair(pi*.5f-a)+Y*((rnd(i+811)-.5f)*.65f));
        if(std::none_of(sites.begin(),sites.end(),[&](V q){return dot(p,q)>.989f;}))
            sites.push_back(p);
    }
    std::vector<CrustPlate> plates;
    std::vector<V> polygon,clipped;
    for(V p:sites){
        V a=unit(cross(p,Y)),b=cross(p,a);
        polygon={p-a-b,p-a+b,p+a+b,p+a-b};
        for(V q:sites){
            V axis=p-q;
            if(dot(axis,axis)<1.e-6f)continue;
            clipped.clear();
            V prev=polygon.back();
            float s=dot(prev,axis);
            for(V point:polygon){
                float e=dot(point,axis);
                if((s<0)!=(e<0))clipped.push_back(mix(prev,point,s/(s-e)));
                if(e>=0)clipped.push_back(point);
                prev=point;s=e;
            }
            clipped.swap(polygon);
        }
        CrustPlate cell{p,{}};
        cell.rim.reserve(polygon.size()*4);
        V prev=unit(polygon.back());
        for(V point:polygon){
            V next=unit(point);
            // Warp shared edges in rest space so neighbours stay watertight.
            for(int j=0;j<4;++j){
                V v=unit(mix(prev,next,.25f*j));
                V warp={sinf(19*v.y+4*v.z),cosf(17*v.x+3*v.y),sinf(21*v.y+7*v.x)};
                cell.rim.push_back(unit(v+warp*.016f));
            }
            prev=next;
        }
        for(V q:cell.rim)cell.reach=std::max(cell.reach,len(q-p));
        plates.push_back(std::move(cell));
    }
    return plates;
}

// A cut plate has a smooth mapped face, a ragged bevel, molten walls and
// a darkening inner cap. Edge and back depth drive the same heat ramp.
void crustLayer(const CrustPlate& cell,int seed,V center,Basis local,float radius,float spin){
    float age=std::max(0.f,u.cut-.69f);
    float lag=.031f*rnd(seed+201)+.158f*fabsf(cell.pole.y);
    float elapsed=std::max(0.f,age-lag);
    float spread=.83f*(1-expf(-elapsed*2.7f))+.126f*elapsed;
    V p=cell.pole;
    float exitSide=sstep(-.4f,.72f,p.x)*sstep(.94f,.03f,fabsf(p.y));
    float impulse=spread*(.59f+.69f*rnd(seed+65));
    float eject=impulse*exitSide;
    V projected=unit({p.x,p.y,.41f*p.z});
    V motion=projected*(.096f*impulse+.21f*eject)+
        V{1.13f+.54f*elapsed,.61f*(rnd(seed+128)-.57f)-.061f*elapsed,.67f*(rnd(seed+77)-.48f)}*eject;
    motion+=Y*((p.y<0?-.12f:.08f)*impulse-.021f*elapsed*spread);
    V twist{rnd(seed+36)-.5f,rnd(seed+21)-.5f,rnd(seed+43)-.5f};
    Basis tumble=rot(twist*(.57f*impulse+eject*(1.71f+.43f*elapsed)));
    // Thin splinters detach near the exit. Broader plates carry more mantle.
    float thickness=(.19f+.18f*rnd(seed+979))*(1.f-.35f*exitSide);
    V pivot=p*(1.f-.5f*thickness);
    Basis orient=local*tumble;
    V origin=center+local*((pivot+motion-tumble*pivot)*radius);
    auto place=[&](V v){return origin+orient*(v*radius);};
    // The bound follows both translation and tumble. The tapered interior
    // falls within .05 + 1.15 * thickness of a convex combination of the
    // rim and pole. Leave room for the jet while a plate can still vent.
    const bool vent=u.cut>=.46f&&u.cut<1.32f;
    const float allowance=std::max(.05f+1.15f*thickness,vent?1.48f:0.f);
    if(!TempleArt::inView(u,place(p),place(p),radius*(cell.reach+allowance)))return;
    // Let the exposed rock cool faster than the remaining two moons.
    const float thermalTime=skyCut(u.cut)+1.85f*sstep(.65f,1.97f,age);
    auto add=[&](V v,V chart,V normal,float edge){
        // M_FX_Mantle is opaque. Alpha carries the backing planet's angular extent.
        mantle.v.push_back({place(v),orient*normal,chart*.5f+V{.5f,.5f,.5f},edge,thermalTime,spin,u.size});
    };
    // The intact sphere is closed at the shared warped edges. Keep this
    // face exactly as tessellated, but submit the interior only for loose
    // pieces and the individual fragments in the hand insert.
    const bool sealed=u.cut<.69f&&cameraShot!=Shot::Seal;
    const int first=int(mantle.v.size());
    add(p,p,p,0.f);
    if(!sealed)add(p*(.95f-thickness),p,-p,-1.1f);
    const int count=int(cell.rim.size());
    for(int j=0;j<count;++j){
        V q=cell.rim[j],next=cell.rim[(j+1)%count];
        // Increase the tessellation only where spherical projection changes
        // rapidly. The rim samples double as the guides for pressure jets.
        V a=unit(mix(p,q,.49f)),b=unit(mix(p,q,.81f));
        int k=int(mantle.v.size());
        add(a,a,a,.49f);
        add(b,b,b,.81f);
        add(q,q,q,1.f);
        const int l=(j==count-1)?first+(sealed?1:2):k+(sealed?3:7);
        mantle.tri(first,k,l);
        for(int offset=0;offset<2;++offset){
            int m=k+offset,n=l+offset;
            mantle.tri(m,n,n+1);
            mantle.tri(m,n+1,m+1);
        }
        if(sealed)continue;
        V outward=unit(cross(q,next));
        if(dot(outward,p)>0)outward=-outward;
        float bevel=1.f-thickness*(.17f+.34f*rnd(seed*51+j));
        float inner=1.f-thickness*(.78f+.37f*rnd(seed*89+j));
        V base=mix(q,p,.17f+.38f*rnd(seed*79+j))*inner;
        V ledge=mix(q,p,.12f*rnd(seed*53+j))*bevel;
        add(q,q,outward,-.1f);
        add(ledge,unit(ledge),outward,-.43f);
        add(base,unit(base),outward,-1.f);
        add(base,unit(base),-q,-1.1f);
        for(int offset:{3,4}){
            int m=k+offset,n=l+offset;
            mantle.tri(m,n,n+1);
            mantle.tri(m,n+1,m+1);
        }
        mantle.tri(first+1,k+6,l+6);
    }
    // Sun shafts begin in isolated fissures just before the shell lifts.
    V r=cell.rim[seed%count];
    if(r.z<.03f||fabsf(r.y)>.69f)return;
    float launch=u.cut-.46f-.15f*rnd(seed+3);
    float strength=sstep(0,.17f,launch)*sstep(.71f,.22f,launch);
    if(strength<.004f)return;
    V base=place(r),axis=unit(orient*r+local.x*(.23f+.31f*rnd(seed+7)));
    float lenRay=radius*(.21f+1.23f*sq(rnd(seed+936)))*sstep(.0f,.39f,launch);
    V color=V{1.f,.53f,.17f}*strength;
    thread(base,base+axis*lenRay,.026f*radius,.003f*radius,color*1.71f,color*.013f);
    thread(base,base+axis*(lenRay*.66f),.007f*radius,.0005f*radius,V{2.8f,1.9f,.81f}*strength,color*.03f);
}

// Jagged chips sit in front of the bright shock, with a warm bounce on
// inward-facing facets. Their solids use the ordinary lit stone pass.
void crustChip(V center,Basis axes,float size,float heat,int seed){
    V top=center+(axes.y+axes.x*.21f)*size;
    V bottom=center-(axes.y*.54f+axes.z*.31f)*size;
    V prev=center+axes.x*size;
    for(int j=1;j<=4;++j){
        V next=center+axes*V{cosf(j*pi*.5f),rnd(seed+j)*.31f,sinf(j*pi*.5f)*.74f}*size;
        if(j==4)next=center+axes.x*size;
        for(V tip:{top,bottom}){
            V n=unit(cross(prev-tip,next-tip));
            if(dot(n,prev-center)<0)n=-n;
            V rock={.026f,.031f,.058f};
            V c=rock*(.5f+1.14f*rnd(seed+j*3))+V{.31f,.133f,.043f}*(sat(dot(n,u.planet))*heat);
            int start=int(debris.v.size());
            debris.v.insert(debris.v.end(),{{tip,n,c,.13f,.54f},{prev,n,c,.13f,.54f},{next,n,c,.13f,.54f}});
            debris.tri(start,start+1,start+2);
        }
        prev=next;
    }
}

void airFracture(V origin,Basis local,float radius,float age){
    // Two tilted pressure lenses. A few lightning leaders precede the
    // ragged front and fork in a different plane from the main cut.
    for(int k=0;k<2;++k){
        float pulse=age-k*.163f;
        float power=sstep(0,.16f,pulse)*sstep(1.43f,.54f,pulse);
        if(power<.005f)continue;
        float r=radius*(.31f+pulse*(k?2.16f:2.86f));
        V normal=unit(local.z*(k?-.21f:.34f)+local.y+local.x*.19f);
        wave(origin+local.z*(radius*pulse*.92f),normal,r,.021f*radius,
             (k?V{.32f,.92f,.86f}:V{1.04f,.59f,.27f})*power,pulse);
    }
    if(age<.21f||age>1.82f)return;
    for(int bolt=0;bolt<13;++bolt){
        float pulse=age-.21f-rnd(9+bolt)*.89f;
        float fade=sstep(0,.12f,pulse)*sstep(.59f,.21f,pulse);
        if(fade<.005f)continue;
        float theta=tau*(bolt+.44f*rnd(143+bolt))/13;
        V ray=local.x*cosf(theta)+local.y*sinf(theta);
        V side=cross(local.z,ray);
        V base=origin+ray*radius*(.94f+.42f*rnd(123+bolt));
        V color=V{.47f,.71f,1.f}*fade;
        V prev=base;
        for(int i=1;i<=21;++i){
            float h=i/21.f;
            float weight=fade*sstep(h-.086f,h+.01f,pulse*4.6f);
            if(weight<.003f)break;
            int seed=bolt*79+i;
            V next=base+(ray*(1.78f*h+.15f*rnd(seed))+
                   side*(.31f*sinf(6*h+bolt)*h+.174f*(rnd(seed+67)-.5f))+local.z*(.54f*h))*radius;
            float w=radius*(.001f+.0053f*(1-h))*weight;
            thread(prev,next,w,w*.64f,color*1.31f,color,0,1,3);
            if(i%5==1){
                V elbow=next+(ray*.12f+side*(.21f*rnd(seed+27)))*radius;
                thread(next,elbow,w*.52f,w*.31f,color,color*.7f,0,1,3);
                thread(elbow,elbow+(ray*.12f+side*.053f)*radius,w*.31f,w*.02f,color*.7f,color*.03f,0,1,3);
            }
            prev=next;
        }
    }
}

void fractureSky(const Duel& g,V d){
    // Let the first splinters rise in the margins of the hand shot. This
    // draws the actual crust material before the wide shot. A globe outside
    // the portrait frustum doesn't prepare the first visible pass on Metal.
    static const std::vector<CrustPlate> plates=fracturePattern();
    if(g.ult()<presentation::Wide){
        if(g.ult()<presentation::Energy)return; // No atmosphere over the eye insert.
        const Basis frame{u.right,u.up,-u.forward};
        for(int i=1;i<=5;++i){
            float h=(g.ult()-presentation::Energy)*2.49f+.171f*i;
            float z=.27f+.058f*rnd(i);
            float x=(i%2?1.f:-1.f)*(.83f+.087f*sinf(h*4+i));
            const auto& cell=plates[i*8];
            V ray=u.right*(x*u.aspect)+u.up*(h-1.42f);
            V at=u.eye+u.forward*z+ray*(z/u.focal);
            Basis axes=frame*rot({h*3.f,i*1.7f,h*4.6f});
            float size=.024f*z/u.focal;
            crustLayer(cell,i,at-axes*cell.pole*size,axes,size,g.t*.024f/tau);
        }
        return;
    }
    const V east=cross(u.planet,Y);
    const V right=dot(east,east)>.00001f?unit(east):X;
    const V along=unit(right+cross(right,u.planet)*.37f);
    const Basis local{along,cross(along,u.planet),-u.planet};
    constexpr float distance=49.f;
    const float radius=distance*u.size;
    const V center=u.eye+u.planet*distance;
    const float age=u.cut-.69f;
    // Freeze the map at Break. Tumbling plates carry the projection with
    // them, without world-time sliding when the simulation is paused.
    float turns=(g.t-std::max(0.f,age))*.024f/tau;
    int seed=0;
    for(const auto& cell:plates)crustLayer(cell,++seed,center,local,radius,turns);
    if(age<0)return;
    if(age<2.f)particles(Mist::Sunfall,center+local.z*(radius*1.034f),age);
    airFracture(center,local,radius,age);
    for(int i=1;i<=121;++i){
        float dt=age-.02f-.54f*sq(rnd(19*i));
        if(dt<=0)continue;
        const bool eject=i>37;
        float a=eject?.46f*(rnd(i*17)-.6f):tau*rnd(13*i);
        float spread=1-expf(-dt*(1.15f+1.41f*rnd(i*5)));
        float r=.61f*rnd(23*i)+(.61f+1.31f*rnd(41*i))*spread+dt*.142f;
        float z=.48f+.83f*rnd(97*i)+spread*(.51f+.49f*rnd(27*i));
        const float reach=eject?dt*1.35f*sq(rnd(31*i)):0.f;
        V p=center+local*V{(r+reach)*cosf(a)+.21f,r*sinf(a)-.019f*dt*dt-.093f*reach,z}*radius;
        float size=radius*(.008f+.023f*rnd(i)+.123f*powf(rnd(i*3),12))*sstep(.0f,.21f,dt);
        float light=expf(-1.9f*dt);
        crustChip(p,local*rot({a+dt*(.3f+2.17f*rnd(i)),dt*.93f+i,dt*.81f}),size,light,i);
        if(dt<1.78f&&i%3!=0){
            V trail=unit(center-p);
            mote(p+trail*size,trail,size*3.47f,size*.18f,V{1.98f,1.18f,.61f}*light);
        }
    }

    // The front hits the court between the main break and the first moon.
    // Cross both the paving and the player's altitude in the shock shot.
    V side=unit(cross(Y,d));
    float wind=age-.27f;
    if(wind<=0||wind>.44f)return;
    float power=sstep(.0f,.105f,wind)*sstep(.43f,.28f,wind);
    V frontPos=g.player+d*(12.8f-48.f*wind);
    wave(frontPos+Y*.29f,unit(d+Y*.47f),3.14f+7.84f*wind,.091f,
         V{1.27f,.72f,.35f}*power,wind);
    for(int layer=0;layer<=int(g.player.y>1.2f);++layer){
        const V foot=layer?flat(frontPos):frontPos;
        for(int i=-8;i<=8;++i){
            float jitter=rnd(13*i+313);
            float offset=i*.93f+.55f*jitter;
            V point=foot+side*offset+d*(.06f*offset*offset+1.5f*jitter);
            if(len(flat(point))>14.f)continue;
            float height=(.44f+.52f*jitter)*(layer?1.31f:.66f);
            float density=power*(fabsf(offset)<1.1f?.19f:.57f);
            mist(point+Y*height,1.48f,height*1.32f,{.39f,.29f,.19f},density,jitter+.39f*wind);
            if(layer||g.player.y<1.2f)floorGlint(point,.82f,.9f,V{.39f,.21f,.11f}*power);
        }
    }
    for(int i=1;i<=89;++i){
        float offset=(i%2?-1.f:1.f)*(.47f+7.61f*rnd(i+452));
        V p=frontPos+side*offset+d*(13.6f*rnd(i+119)-4.21f)
              +Y*(.22f+3.1f*sq(rnd(i+82))+.23f*sinf(4*wind+.51f*i));
        if(dot(p-u.eye,u.forward)<.71f)continue;
        V tail=d*(.37f+1.91f*rnd(i))+side*.06f-Y*(.11f*wind);
        V dust=V{.46f,.29f,.19f}*power*(.12f+.71f*rnd(i+517));
        if(i%3==0)crustChip(p,rot({4*wind,i*.76f,wind*7}),.061f*rnd(i)*power,.13f,i);
        else thread(p,p+tail,.012f*power,.067f*power,dust*1.77f,dust*.087f,0,1,4);
        mote(p,unit(-tail),.17f,.012f,dust*1.53f);
    }
}
