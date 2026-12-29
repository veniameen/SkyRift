// Inside rift::Stage. Distances are in metres. The view offset is separate
// from Duel's aiming ray and the cut flag never drives the ability clock.
enum class Shot { Gameplay, TitleHero, TitleBoss, Reveal, Seal, Gaze, Strike, Split, Shock, Orbit, Return };
Shot cameraShot=Shot::Gameplay;
float focusMetres=0, cameraClock=-1, cameraTime=0, lockWeight=0;
bool cameraCut=false;

static Shot selectShot(const Duel& g){
    if(g.state==State::Title)return fmodf(g.clock,14.f)>=7.f?Shot::TitleBoss:Shot::TitleHero;
    if(g.revealing())return Shot::Reveal;
    const float age=g.ult();
    if(age<0)return Shot::Gameplay;
    if(age<presentation::HandShot)return Shot::Gaze;
    if(age<presentation::Wide)return Shot::Seal;
    if(age<1.46f)return Shot::Strike;
    if(age<presentation::Court)return Shot::Split;
    if(age<presentation::Orbit)return Shot::Shock;
    if(age<4.24f)return Shot::Orbit;
    return Shot::Return;
}

static V clearCourt(V p){
    const float radius=len(flat(p));
    if(radius>17.72f)p=flat(p)*(17.72f/radius)+Y*p.y;
    p.y=std::max(.32f,p.y);
    return p;
}

void frameCamera(const Duel& g,float aspect,const FighterSockets* playerBones,
                 const FighterSockets* enemyBones,float shake){
    const Shot next=selectShot(g);
    cameraCut=cameraClock<0||g.clock<cameraClock||next!=cameraShot;
    cameraShot=next;
    cameraClock=g.clock;
    const float dt=std::max(0.f,g.t-cameraTime);
    cameraTime=g.t;
    focusMetres=0;
    const float age=g.ult();
    // The initial shot bearing defines a fixed point in the sky. A pan
    // must not drag the planet (and its two satellites) with the lens.
    const V d=len(flat(g.finalDir))>.001f?unit(flat(g.finalDir)):g.pf;
    const V side=cross(d,Y);
    u.planet=age<0?unit(V{.47f,.37f,-1}):unit(d+Y*.72f+side*.06f);
    u.size=age<0?.154f:.216f-.103f*sstep(3.55f,4.46f,age);

    V eye,aim;
    float lens=2.3f,roll=0;
    // Bounded 6-10 Hz recoil in screen space, predominantly translation.
    const float dx=.63f*sinf(t*43)+.37f*sinf(t*59+.7f);
    const float dy=.66f*cosf(t*51)+.34f*cosf(t*39-.4f);
    switch(cameraShot){
    case Shot::Gameplay:{
        // Sprint and lock have similar boom lengths but different lenses.
        lockWeight=lerp(lockWeight,g.locked?1.f:0.f,cameraCut?1.f:damp(4.f,dt));
        const float close=g.nearby(),air=g.jumping?0.f:g.flying();
        // Shoulder camera compresses with the leading leg, not with the
        // entire jump arc. Rapid steering must not move the reticle.
        const float load=sstep(.0f,.043f,t-g.jumpAt)*sstep(.16f,.053f,t-g.jumpAt);
        const float settle=sstep(.0f,.071f,t-g.landAt)*sstep(.36f,.084f,t-g.landAt);
        const float open=std::max(close,air);
        const float punch=std::max(sstep(.15f,.03f,t-g.parryAt),g.heavy?sstep(.14f,.02f,t-g.hitAt):0.f);
        const float counter=sstep(.0f,.09f,t-g.evadeAt)*sstep(.62f,.22f,t-g.evadeAt);
        const float reach=sstep(.7f,4.1f,g.speed);
        const float degrees=lerp(66.3f,64.9f,lockWeight)+3.5f*close-1.6f*air
                            +4.1f*g.dash()+1.6f*reach-3*g.drawStrength()-3*punch-1.9f*counter;
        lens=(16.f/9)/tanf(degrees*pi/360);
        // Keep the actual projectile target on the reticle, even at the
        // parapet and when pulling out to separate overlapping silhouettes.
        aim=g.reticle();
        const V right=cross(front(g.yaw),Y);
        const float kick=g.charging?0.f:shake*(.72f+.19f*air);
        // Clear the near shoulder in flight. If a close attacker crosses
        // behind the player's head in free aim, rise above the obstruction
        // rather than swapping shoulders or dragging the aim to the enemy.
        const float crossOver=sstep(4.65f,2.4f,g.distance())*sstep(.55f,1.3f,g.targetError());
        const float ascent=air*sstep(2.85f,1.52f,g.t-g.ascentTime);
        const float boom=1.09f+.1f*lockWeight-.17f*ascent-.16f*close-.21f*counter;
        const float shoulder=1.08f+.25f*open+.23f*ascent*(1-close)+.36f*crossOver;
        eye=g.camera()-g.ray()*boom+right*shoulder-Y*(1.02f+.29f*close-.25f*air-1.37f*crossOver);
        eye=eye-Y*(.036f*load+.086f*settle);
        eye=clearCourt(eye+(right*dx+cross(right,g.ray())*dy)*(kick*2.35f));
        // Compose around an off-axis reticle. Turn the lens, leaving the
        // actual world-space aim untouched. Ease to centre near the poles.
        const V sight=unit(aim-eye);
        const float span=len(flat(sight));
        const float shift=.19f*std::min(aspect,1.9f)/lens*sstep(.24f,.72f,span);
        const float sn=shift/sqrtf(1+shift*shift);
        const V lateral=unit(cross(sight,Y));
        const float yawSin=sn/std::max(.01f,span);
        const V screenRight=lateral*sqrtf(1-yawSin*yawSin)+unit(flat(sight))*yawSin;
        aim=eye+sight-screenRight*sn;
        roll=std::clamp(g.lean*(.004f+.009f*air)+g.dashSign*g.dash()*.011f+dy*kick*.077f,-.009f,.009f);
        break;
    }
    case Shot::TitleHero:
    case Shot::TitleBoss:{
        const bool rival=cameraShot==Shot::TitleBoss;
        const auto* live=rival?enemyBones:playerBones;
        const V face=rival?g.ef:g.pf;
        const V eyes=live&&live->valid?live->eyes:(rival?g.enemy+Y*1.93f:g.player+Y*1.75f);
        const float drift=sstep(0,7,fmodf(g.clock,7.f)),angle=.58f-.38f*drift;
        const float pull=2.03f-.36f*drift;
        lens=5.06f;
        eye=eyes+(face*cosf(angle)+cross(face,Y)*sinf(angle))*pull-Y*.095f;
        // Hold the eyes on the right third, clear of the menu.
        aim=eyes-Y*.046f-unit(cross(eyes-eye,Y))*(.36f*aspect*pull/lens);
        focusMetres=dot(eyes-eye,unit(aim-eye))-.012f;
        break;
    }
    case Shot::Reveal:{
        const float drive=sstep(.04f,.93f,g.cutaway());
        const V eyes=enemyBones&&enemyBones->valid?enemyBones->eyes:g.enemy+Y*1.93f;
        const float chin=enemyBones&&enemyBones->valid?std::clamp(-enemyBones->axes.z.y*.55f,.08f,.36f):.14f;
        const float angle=.76f-.73f*drive;
        eye=eyes+(g.ef*cosf(angle)+cross(g.ef,Y)*sinf(angle))*(1.89f-.76f*drive)
            -Y*lerp(.60f,chin,drive);
        aim=eyes-Y*(.042f-.048f*drive)-cross(g.ef,Y)*(.063f*(1-drive));
        lens=5.34f+1.14f*drive;
        focusMetres=dot(eyes-eye,unit(aim-eye))-.012f;
        break;
    }
    case Shot::Seal:
    case Shot::Gaze:{
        auto pose=bodyPose(g,false);
        pose.charge=0;
        hero.solve(g.player,g.pf,pose,1.04f,{},playerBones);
        const auto& head=hero.bones[2].mat;
        if(cameraShot==Shot::Seal){
            // Keep the eyes in the composition as the wrists turn. The
            // focus moves down to the fingers just before the seal ignites.
            const V palmCentre=(hero.L+hero.R)*.5f;
            const float beat=sstep(presentation::HandShot,presentation::Wide,age);
            aim=mix(palmCentre,hero.eyes,.51f-.09f*beat);
            eye=aim+d*(1.56f-.13f*beat)+side*(.42f-.22f*beat)+Y*.077f;
            lens=4.26f+.18f*beat;
            focusMetres=dot(mix(hero.eyes,palmCentre,.47f+.25f*beat)-eye,unit(aim-eye));
        }else{
            const float drive=sstep(.01f,.33f,age);
            eye=hero.eyes+head.z*(1.02f-.19f*drive)+head.x*(.082f-.071f*drive)-Y*.015f;
            aim=hero.eyes+Y*(.013f+.006f*drive);
            lens=7.f+4.9f*drive;
            focusMetres=dot(hero.eyes-eye,unit(aim-eye))-.012f;
        }
        break;
    }
    case Shot::Strike:{
        // Stay over the player's shoulder through Tear. Balance the two
        // sight lines, even for an airborne opponent above a grounded hero.
        const float lift=sstep(presentation::Wide,1.15f,age);
        eye=clearCourt(g.player-d*(4.48f+lift*.83f)+side*(2.14f+.61f*lift)+Y*(1.26f-.70f*lift));
        const V from=unit(g.player+Y-eye),to=unit(g.enemy+Y-eye);
        const float climb=.16f+.205f*lift;
        aim=eye+unit(from+to)+Y*(climb*sstep(.8f,.14f,fabsf(from.y-to.y)));
        // Bound both projected torsos to the central 72% vertically.
        // For widely separated heights the two unit vectors subtend
        // equal angles about the bisector. tan(half angle)=|a-b|/|a+b|.
        const float span=len(from-to)/std::max(.01f,len(from+to));
        lens=std::min(lerp(2.15f,1.62f,lift),.72f/std::max(.1f,span));
        break;
    }
    case Shot::Split:{
        // Fly along the slash, then let the leading edge reach the primary.
        const float run=sstep(1.46f,1.84f,age);
        eye=clearCourt(g.player+Y*(5+7*run)+d*(3+8*run)+side*2);
        aim=eye+u.planet-side*(.32f-.30f*run)-Y*(.17f-.16f*run);
        lens=2.45f+.55f*run;
        break;
    }
    case Shot::Shock:{
        // Look along the advancing fault, even when Q was cast in flight.
        const float kick=sstep(presentation::Orbit,presentation::Court,age);
        const V axis=side*dot(side,g.player);
        eye=clearCourt(axis-d*6.f+side*(2.1f+kick*.10f*dx)+Y*(2.3f+kick*.10f*dy));
        aim=axis+d*4.5f+Y*.82f;
        lens=1.91f;
        roll=dy*.016f*kick;
        break;
    }
    case Shot::Orbit:{
        // Both smaller bodies must remain on screen for their delayed hits.
        const float drift=sstep(presentation::Orbit,4.24f,age);
        eye=g.player+Y*(14+6*drift);
        aim=eye+u.planet+side*(.08f-.20f*drift)-Y*(.05f+.13f*drift);
        lens=2.39f-.45f*drift;
        break;
    }
    case Shot::Return:{
        // The boss vanishes at 1.72. Return to the player's side, alone.
        const float settle=sstep(4.24f,5.88f,age);
        // The break is visible above the garden, then descend visually
        // along its fault to the scar. The final beat holds before results.
        const float tilt=sstep(.14f,.87f,settle);
        eye=clearCourt(g.player-d*(5.1f+1.6f*settle)+side*(1.61f+.84f*settle)+Y*(.76f+3.45f*tilt));
        aim=g.player+d*4.6f-side*.31f+Y*(2.56f-3.88f*tilt);
        lens=1.99f+.24f*settle;
        break;
    }
    }
    u.eye=eye;
    u.forward=unit(aim-eye);
    const V right=unit(cross(u.forward,Y));
    u.right=right*cosf(roll)+cross(right,u.forward)*sinf(roll);
    u.up=cross(u.right,u.forward);
    u.focal=lens;
    u.aspect=aspect;
}
