#include "RiftSound.h"

#include "SkyDuel.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"

namespace RiftAudio
{
using namespace rift;

// The first group maps to Cue. Extra recordings are variations or layers,
// deliberately separate from simulation decisions.
enum Sample : unsigned {
    Falls=Land+1, Pines, BirdA, BirdB, BirdC, Wings, BellA, BellB, Drips,
    Left2, Left3, Right2, Right3, Cloth2, Cloth3, Swing2, Swing3, Heavy2,
    Hit1B, Hit1C, Hit2B, Clash2, Guard2, Sparks2, Wrist, Focus, Storm, Aura,
    Breath, Glare, Count
};
constexpr const char* Names[]={
    "wind","dash","hit1","hit2","cut","cast","shot","hurt","parry","ready","charge",
    "rift","shatter","win","lose","stone_l","stone_r","cloth","draw","swing","heavy",
    "clash","scrape","sparks","guard","stagger","finish","land",
    "falls","pines","bird_a","bird_b","bird_c","wings","bell_a","bell_b","drips",
    "stone_l2","stone_l3","stone_r2","stone_r3","cloth2","cloth3","swing2","swing3",
    "heavy2","hit1b","hit1c","hit2b","clash2","guard2","sparks2","wrist","focus","storm","aura",
    "breath","glare"
};
static_assert(sizeof(Names)/sizeof(*Names)==Count && Wind==0 && Land==27);
enum class Layer : uint8_t { Air, Body, Arm, Rival, Collision, Accent };

struct Event {
    unsigned sample;
    float gain=0, rate=1, from=0, to=0, filter=1, send=.16f;
    float delay=0;
    Layer layer=Layer::Body;
};


struct Voice {
    TWeakObjectPtr<UAudioComponent> component;
    Event event;
    float age=0, sweep=.1f;
};

// The game thread only schedules events. Unreal owns mixing, spatialisation,
// pitch, filtering, fades, reverb sends and playback on its audio thread.
struct Bank {
    TWeakObjectPtr<UWorld> owner;
    std::array<TStrongObjectPtr<USoundWave>, Count> waves;
    std::vector<Voice> live;
    std::vector<Event> pending;
    std::array<TWeakObjectPtr<UAudioComponent>,4> loops;
    FVector listener=FVector::ZeroVector;
    FRotator view=FRotator::ZeroRotator;
    float lastClock=0, hold=0, targetBed=1, bed=1, height=0, focus=0, threat=0;
    float birdWait=.7f, bellWait=2.6f, dripWait=5.7f;
    unsigned weatherSeed=70241;
    bool paused=false;
    float lastTime=0,lastFabric=-10,lastEmpty=-99,lastEvade=-99,foeSwing=-99;
    State lastState=State::Title;
    int rivalBeat=0;
    bool finisher=false,drawing=false,charged=false,engaged=false,glint=false;
    unsigned sequence=0;
    std::array<unsigned,Count> variants{};
    unsigned pick(unsigned a,unsigned b,unsigned c=0) {
        // Avoid retriggering exactly the same take, even at very high attack rates.
        unsigned &previous=variants[a];
        unsigned next=c ? (rnd(++sequence)>.5f ? (previous==a?b:a) : (previous==c?b:c))
                        : (previous==a?b:a);
        previous=next;
        return next;
    }
    void resetHistory() {
        lastTime=0;
        lastState=State::Title;
        lastFabric=-10;
        lastEmpty=lastEvade=foeSwing=-99;
        rivalBeat=0;
        finisher=drawing=charged=engaged=glint=false;
        sequence=0;
        variants.fill(0);
    }

    void load(UWorld* world) {
        owner=world;
        live.reserve(32);
        pending.reserve(12);
        [[maybe_unused]] unsigned loaded=0;
        for (unsigned i=0;i<Count;++i) {
            const TCHAR* root=TEXT("/Game/Rift/Audio/");
            const FString leaf{UTF8_TO_TCHAR(Names[i])};
            const FString path=FString(root)+leaf+TEXT(".")+leaf;
            waves[i].Reset(LoadObject<USoundWave>(nullptr,*path));
            if (waves[i].IsValid()) ++loaded;
        }
        UE_LOG(LogTemp,Display,TEXT("SkyRift audio: %u/%u SoundWaves loaded"),loaded,unsigned(Count));
    }

    void stop() {
        for (const auto& voice:live) if (auto* c=voice.component.Get()) c->Stop();
        for (const auto& loop:loops) if (auto* c=loop.Get()) c->Stop();
        live.clear();
        pending.clear();
    }

    void cancel(bool restart) {
        auto stale=[restart](Layer layer){return restart?layer!=Layer::Air:layer==Layer::Arm;};
        std::erase_if(pending,[&](const Event& e){return stale(e.layer);});
        std::erase_if(live,[&](const Voice& v){
            if (!stale(v.event.layer)) return false;
            if (auto* c=v.component.Get()) {
                if (paused) c->Stop();
                else c->FadeOut(.021f,0.f);
            }
            return true;
        });
        if (restart) {
            hold=focus=threat=height=0;
            bed=targetBed=1;
            resetHistory();
        }
    }

    // Direction follows the gameplay camera even through a cut. Distance gain
    // comes from the actual combatants, independent of the shoulder camera boom.
    FVector position(float pan) const {
        const double a=std::clamp(pan,-1.f,1.f)*1.17;
        return listener+view.RotateVector(FVector(380*std::cos(a),380*std::sin(a),0));
    }

    UAudioComponent* create(const Event& e, float volume) {
        USoundWave* wave=waves[e.sample].Get();
        if (!wave) return nullptr;
        auto* c=UGameplayStatics::CreateSound2D(owner.Get(),wave,volume,e.rate);
        if (!c) return nullptr;
        // Configure the component before Play. CreateSound2D doesn't start it.
        c->bAllowSpatialization=true;
        c->bIsUISound=false;
        FSoundAttenuationSettings spatial;
        spatial.bAttenuate=false;
        spatial.bSpatialize=true;
        spatial.bEnableReverbSend=true;
        spatial.ReverbSendMethod=EReverbSendMethod::Manual;
        spatial.ManualReverbSendLevel=e.send;
        c->AdjustAttenuation(spatial);
        c->SetWorldLocation(position(e.from));
        if (e.filter<.97f) {
            c->SetLowPassFilterEnabled(true);
            c->SetLowPassFilterFrequency(900.f+18800.f*e.filter*e.filter);
        }
        c->Play();
        return c;
    }

    float gain(const Event& e) const {
        const float bus=e.layer==Layer::Air?bed*(1-.45f*threat):
            e.layer==Layer::Arm||e.layer==Layer::Body?.55f+.45f*bed:1.f;
        return e.gain*bus*.90f;
    }
    void duck(float amount,float duration) {
        if (amount<=targetBed) { targetBed=amount; hold=duration; }
    }
    void queue(const Event& event) {
        if (event.delay>.002f) { pending.push_back(event); return; }
        auto* c=create(event,gain(event));
        if (!c) return;
        const float sweep=.44f*waves[event.sample]->GetDuration()/event.rate;
        live.push_back({c,event,0.f,std::max(.04f,sweep)});
        switch (event.sample) {
            case Finish: case Tear: duck(.18f,.69f); break;
            case Break: duck(.24f,1.71f); break;
            case Charge: duck(.42f,1.1f); break;
            case Breath: duck(.32f,.45f); break;
            case Hurt: case Parry: duck(.50f,.22f); break;
            case Hit2: case Hit2B: case Clash: case Clash2: duck(.73f,.11f); break;
            default: break;
        }
    }


    void loop(unsigned slot, unsigned sample, float level,float pan) {
        auto* c=loops[slot].Get();
        if (!c || !c->IsPlaying()) {
            if (level<.0005f) return;
            c=create({sample,1.f,1.f,pan,pan,.9f,.19f},level);
            loops[slot]=c;
        } else if (level<.0005f) {
            c->FadeOut(.055f,0.f);
            loops[slot].Reset();
        } else {
            c->SetVolumeMultiplier(level);
            c->SetWorldLocation(position(pan));
        }
    }
    float drift() { return rnd(++weatherSeed); }
    void scene(float dt,float water,float waterLevel,float eave) {
        if ((hold-=dt)<=0) targetBed=1;
        bed=lerp(bed,targetBed,damp(targetBed<bed?76.f:4.1f,dt));
        const float amb=bed*(1-.45f*threat);
        loop(0,Wind,amb*(.242f+.224f*height),.12f);
        loop(1,Falls,amb*.149f*waterLevel*(1-.46f*height),water);
        loop(2,Pines,amb*.053f,-.5f*water);
        loop(3,Aura,.32f*focus,.03f);
        if ((birdWait-=dt)<=0) {
            if (threat<.43f) {
                const float p=(drift()-.5f)*1.57f;
                queue({pick(BirdA,BirdB,BirdC),.057f+.039f*drift(),.91f+.19f*drift(),
                       p,.79f*p,.44f,.24f,0,Layer::Air});
            }
            birdWait=4.6f+6.84f*drift();
        }
        if ((bellWait-=dt)<=0) {
            if (threat<.81f) {
                const unsigned id=pick(BellA,BellB);
                const float p=id==BellA?eave:eave-.49f;
                queue({id,.067f+.029f*drift(),.975f+.05f*drift(),p,.88f*p,.45f,.34f,0,Layer::Air});
            }
            bellWait=8.61f+9.4f*drift();
        }
        if ((dripWait-=dt)<=0) {
            if (threat<.5f && height<.45f)
                queue({Drips,.055f,.87f+.22f*drift(),water,water*.9f,.42f,.16f,0,Layer::Air});
            dripWait=7.3f+6.7f*drift();
        }
    }

    void update(const Duel& d) {
        if (d.t<lastTime || (lastState!=State::Fight && d.state==State::Fight)) cancel(true);
        const float dt=std::clamp(d.clock-lastClock,0.f,.1f);
        lastTime=d.t;
        lastState=d.state;
        lastClock=d.clock;
        if (paused!=d.paused) {
            paused=d.paused;
            for (const auto& voice:live) if (auto* c=voice.component.Get()) c->SetPaused(paused);
            for (const auto& loop:loops) if (auto* c=loop.Get()) c->SetPaused(paused);
        }
        if (paused) return;
        if (auto* pc=owner->GetFirstPlayerController()) pc->GetPlayerViewPoint(listener,view);
        std::erase_if(live,[&](Voice& v){
            auto* c=v.component.Get();
            if (!c || !c->IsPlaying()) return true;
            v.age+=dt;
            c->SetWorldLocation(position(lerp(v.event.from,v.event.to,sat(v.age/v.sweep))));
            if (v.event.layer==Layer::Air || v.event.layer==Layer::Arm || v.event.layer==Layer::Body)
                c->SetVolumeMultiplier(gain(v.event));
            return false;
        });
        // Use the duel clock for the few delayed layers so a pause cannot
        // advance a pending strike. Suppress a cancelled swing before dispatch.
        auto has=[&](Cue c) { return std::find(d.cues.begin(),d.cues.end(),c)!=d.cues.end(); };
        if (has(Dash) || has(Hurt) || has(Finish)) cancel(false);
        std::erase_if(pending,[&](Event& e){
            if ((e.delay-=dt)>.002f) return false;
            queue(e);
            return true;
        });
        const V cameraRight=cross(front(d.yaw),Y);
        auto azimuth=[&](V world) { return dot(unit(flat(world-d.player)),cameraRight); };
        // The six waterfall lips match the ledges in SkyTemple. Weight by
        // width and distance so the near fall follows camera orbits naturally.
        static constexpr V streams[]={{-26.32f,3.8f,-12.47f},{-33.44f,13.07f,10.4f},
            {-35.84f,11.39f,16.3f},{30.78f,12.1f,-5.61f},{31.23f,6.5f,22.58f},{14.56f,11.92f,55.78f}};
        static constexpr float widths[]={4.4f,5.33f,2.1f,5.27f,3.8f,6.22f};
        float weight=0, waterDirection=0;
        for (unsigned j=0;j<std::size(streams);++j) {
            V delta=streams[j]-d.player;
            float contribution=widths[j]/std::max(100.f,dot(delta,delta));
            weight+=contribution;
            waterDirection+=contribution*azimuth(streams[j]);
        }
        const float water=std::clamp(waterDirection/weight*1.6f,-.79f,.79f);
        const float waterLevel=std::clamp(sqrtf(weight/.019f),.65f,1.53f);
        threat=lerp(threat,d.over()?.11f:!d.engaged?0.f:d.ready()?.4f:1.f,damp(3,dt));
        height=lerp(height,sat(d.player.y*.097f+fabsf(d.altitudeVelocity)*.059f),damp(9,dt));
        focus=lerp(focus,d.over()?0:d.drawStrength(),damp(d.charging?30.f:70.f,dt));
        scene(dt,water,waterLevel,.74f*azimuth(V{16.f,8.f,-38.f}));
        if (d.state==State::Title) return;

        float toward=azimuth(d.enemy)*.76f;
        float range=sat((d.distance()-1.6f)/13.f);
        float falloff=1.f-range*.60f;
        float side=d.combo==1?-1.f:1.f;
        float movePan=std::clamp(dot(d.velocity,cameraRight)*.126f,-.5f,.5f);
        auto jitter=[&](float extent) { return (2.f*rnd(++sequence)-1.f)*extent; };
        auto sound=[&](unsigned id,Layer layer,float gain,float rate,float start,float end,
                       float bright=1.f,float space=.16f,float delay=0.f) {
            queue({id,gain,std::clamp(rate,.64f,1.35f),std::clamp(start,-1.f,1.f),
                       std::clamp(end,-1.f,1.f),std::clamp(bright,.06f,1.f),space,
                       std::max(0.f,delay),layer});
        };
        auto cloth=[&](float gain,float pan,float shift,float delay) {
            sound(pick(Cloth,Cloth2,Cloth3),Layer::Body,gain,1+jitter(.104f),
                  pan,pan+shift,.48f,.052f,delay);
        };
        auto foot=[&](bool left,bool other) {
            unsigned sample=left?pick(FootL,Left2,Left3):pick(FootR,Right2,Right3);
            float run=sat(((other?d.bossSpeed:d.speed)-1.4f)/4.3f);
            float pan=(other?toward:movePan*.32f)+(left?-.13f:.13f);
            float level=(.167f+.082f*run+jitter(.023f))*(other?.61f*falloff:1.f);
            sound(sample,other?Layer::Rival:Layer::Body,level,
                  (other?.91f:.98f)+.10f*run+jitter(.052f),pan,pan,.45f+.19f*run,other?.24f:.104f,.006f+jitter(.005f));
            if (!other && left && d.t-lastFabric>.24f) {
                cloth(.043f+.015f*run,pan,.29f,.021f);
                lastFabric=d.t;
            }
        };
        if (d.engaged && !engaged) {
            // An approaching blade flushes a small flock toward the eaves.
            sound(Wings,Layer::Air,.196f,1.06f,-.64f,.52f,.68f,.36f,.118f);
        }
        engaged=d.engaged;
        // The portrait freezes the combat clock but can be interrupted. Tie
        // the eye accent to the actual expression, not a delayed audio event.
        if (d.revealing() && d.cutaway()>=.407f && !glint) {
            sound(Glare,Layer::Accent,.362f,.99f,.09f,-.08f,.96f,.18f);
            glint=true;
        }
        int feet=int(d.rivalClock/pi);
        if (feet>rivalBeat && d.engaged && d.enemy.y<.09f && d.bossSpeed>.9f && d.ult()<0)
            foot((feet&1)!=0,true);
        rivalBeat=feet;
        if (d.charging && !drawing) cloth(.071f,-.12f,.25f,0);
        if (!charged && d.charging && d.t-d.holdAt>=.44f) {
            sound(Wrist,Layer::Arm,.152f,1.22f,-.13f,.19f,.86f,.21f);
            charged=true;
        }
        drawing=d.charging;
        if (!drawing) charged=false;
        if (d.energyAt>lastEmpty) {
            if (d.energyAt-lastEmpty>.27f) cloth(.12f,.24f,-.29f,0);
            lastEmpty=d.energyAt;
        }
        if (d.evadeAt>lastEvade) {
            sound(Swing3,Layer::Rival,.198f,.79f,-.77f,.81f,.45f,.13f);
            lastEvade=d.evadeAt;
        }
        if (d.dangerous() && d.ai!=Intent::Spears && d.aiAt!=foeSwing &&
            d.untill()>.004f && d.untill()<.17f && d.ult()<0) {
            // Wind-up can be heard before the hit test, even when it misses.
            bool power=d.ai==Intent::Crush;
            sound(power?unsigned(Heavy2):unsigned(Swing2),Layer::Rival,(power?.42f:.31f)*falloff,
                  power?.91f:1.04f,toward+.35f,toward-.34f,.78f,.24f);
            foeSwing=d.aiAt;
        }
        unsigned sparks=0,parries=0;
        for (Cue cue:d.cues) {
            switch(cue) {
                case Wind: break; // Wind is continuous.
                case FootL: case FootR: foot(cue==FootL,false); break;
                case Cloth:
                    if (d.dangerous() && d.t-d.aiAt<.11f) {
                        sound(Cloth2,Layer::Rival,.21f*falloff,.83f+jitter(.06f),toward,toward+.24f,.72f,.24f);
                        sound(Wrist,Layer::Rival,.13f*falloff,.83f,toward,toward-.12f,.64f,.26f,.046f);
                    } else cloth(.113f,movePan,.31f*side,0);
                    break;
                case Dash: {
                    bool rise=d.airborne && d.t-d.arrival<.15f;
                    float p=rise?.1f:d.dashSign;
                    sound(Dash,Layer::Body,rise?.38f:.32f,(rise?.74f:1.f)+jitter(.055f),-.45f*p,.62f*p,.96f,.15f);
                    if (rise) sound(Heavy2,Layer::Body,.223f,.66f,-.1f,.32f,.48f,.22f,.13f);
                    break;
                }
                case Draw:
                    if (d.guardHeld && d.t-d.wardAt<.11f)
                        sound(Wrist,Layer::Body,.23f,1+jitter(.044f),-.18f,.18f,.93f,.14f);
                    else sound(Draw,Layer::Rival,.312f,.94f+jitter(.032f),toward-.28f,toward+.27f,.78f,.31f);
                    break;
                case Swing: {
                    if (d.counterShot) {
                        sound(Wrist,Layer::Arm,.26f,1.24f,.65f*d.dashSign,-.22f*d.dashSign,.92f,.12f);
                        sound(Sparks2,Layer::Accent,.15f,1.18f,-.5f*d.dashSign,.12f,.72f,.19f,.065f);
                    }
                    unsigned blade=d.heavy?pick(Heavy,Heavy2):pick(Swing,Swing2,Swing3);
                    float rate=(d.heavy?.93f:d.combo==1?1.12f:.99f)+jitter(.047f);
                    cloth(d.heavy?.127f:.084f,-side*.19f,.31f*side,0);
                    sound(blade,Layer::Arm,d.heavy?.478f:.354f,rate,-.53f*side,.61f*side,
                          d.heavy?.66f:.91f,.16f,d.heavy?.074f:.021f);
                    break;
                }
                case Heavy:
                    // The charged projectile has left the hand. Its impact is a later cue.
                    sound(Shot,Layer::Arm,.34f,.80f+jitter(.028f),-.2f,.25f,.94f,.18f);
                    sound(Cut,Layer::Arm,.225f,.85f,.24f,-.35f,.83f,.15f,.012f);
                    break;
                case Cut:
                    sound(Cut,Layer::Rival,(has(Hurt)||has(Guard)||has(Parry)?.164f:.28f)*falloff,
                          .89f+jitter(.11f),toward-.32f,toward+.37f,.67f,.23f);
                    break;
                case rift::Cast:
                    if (d.t-d.castTime<.112f) sound(Focus,Layer::Arm,.37f,.875f,-.32f,.1f,.94f,.2f);
                    else sound(rift::Cast,Layer::Rival,.355f*falloff,1.2f/std::max(.7f,d.aiWind),toward,toward*.45f,.88f,.28f);
                    break;
                case Shot:
                    if (d.ai==Intent::Spears && fabsf(d.untill())<.125f) {
                        for (int j=-1;j<=1;++j)
                            sound(Shot,Layer::Rival,j?.133f:.275f,.94f+.09f*j,toward,
                                  float(j)*.7f,.82f,.24f,.034f*(j+1));
                    } else if (fabsf((d.t-d.castTime)-.47f)<.1f) {
                        sound(Storm,Layer::Accent,.51f,1.12f,azimuth(d.lotus)*.51f,.12f,.98f,.3f);
                    } else sound(Shot,Layer::Arm,.224f,1+jitter(.08f),-.1f,.09f,.77f,.18f);
                    break;
                case Hit1: case Hit2: {
                    bool large=cue==Hit2;
                    unsigned strike=large?pick(Hit2,Hit2B):pick(Hit1,Hit1B,Hit1C);
                    float gain=large?.646f:.535f;
                    if (has(Charge)||has(Ready)) gain*=.87f;
                    float p=toward+.113f*side;
                    sound(strike,Layer::Collision,gain*(1-.28f*range),1+jitter(.077f),p,p-.17f*side,
                          .98f-.25f*range,.167f+.164f*range);
                    break;
                }
                case Clash:
                    sound(pick(Clash,Clash2),Layer::Collision,.495f*falloff,.99f+jitter(.084f),toward,toward-.14f,.95f,.23f);
                    sound(Sparks2,Layer::Body,.165f,1.13f,toward-.32f,toward+.31f,.68f,.23f,.025f);
                    break;
                case Guard:
                    sound(pick(Guard,Guard2),Layer::Collision,.534f,.99f+jitter(.05f),toward*.34f,.09f,.91f,.18f);
                    sound(Scrape,Layer::Body,.142f,.81f+jitter(.07f),.22f,-.18f,.55f,.12f,.039f);
                    break;
                case Scrape:
                    sound(Scrape,Layer::Rival,.284f*falloff,.84f+jitter(.046f),toward-.23f,toward+.32f,.74f,.25f);
                    break;
                case Sparks: {
                    if (++sparks>2) break;
                    float p=jitter(.73f);
                    for (const auto &bolt:d.bolts) if (bolt.resolved && fabsf(d.t-bolt.at)<.04f)
                        p=.75f*azimuth(bolt.end);
                    sound(pick(Sparks,Sparks2),Layer::Body,has(Parry)?.19f:.154f,
                          1.f+jitter(.136f),p,p+.45f*side,.89f,.18f,.012f*sparks);
                    break;
                }
                case Parry:
                    if (++parries==1) {
                        sound(Parry,Layer::Accent,.571f,1+jitter(.031f),-.12f,.22f,.99f,.26f);
                        sound(Guard2,Layer::Collision,.205f,.78f,.08f,-.15f,.71f,.12f,.014f);
                    } else sound(Shot,Layer::Arm,.221f,1.19f,.12f,toward,.96f,.21f,.074f);
                    break;
                case Hurt:
                    sound(Hurt,Layer::Collision,.554f,.94f+jitter(.055f),toward*.38f,.04f,.78f,.21f);
                    break;
                case Stagger:
                    sound(Stagger,Layer::Collision,.40f,.95f+jitter(.06f),toward,toward-.24f,.83f,.24f);
                    break;
                case Land: {
                    bool crush=d.ai==Intent::Crush && fabsf(d.untill())<.11f;
                    if (crush) {
                        sound(Storm,Layer::Collision,.443f,.88f,toward*.63f,toward*.39f,.96f,.27f);
                        sound(Land,Layer::Body,.339f,.93f,toward,toward,.73f,.21f);
                    } else if (d.player.y<.16f) sound(Land,Layer::Body,.319f,1+jitter(.061f),movePan,0,.79f,.13f);
                    else cloth(.113f,-.16f,.31f,0);
                    break;
                }
                case Ready:
                    sound(Ready,Layer::Accent,.346f,1,.05f,-.08f,.96f,.21f,.083f);
                    break;
                case Charge:
                    if (d.ult()>=0) sound(Charge,Layer::Accent,.472f,1,-.14f,.11f,.99f,.16f);
                    else {
                        sound(Storm,Layer::Accent,.334f,.87f,toward,0,.45f,.34f,.018f);
                        if (d.revealing()) sound(Breath,Layer::Accent,.274f,.93f,-.07f,.02f,.91f,.055f,.065f);
                    }
                    break;
                case Finish:
                    finisher=true;
                    sound(Breath,Layer::Accent,.188f,1.18f,.06f,-.08f,.71f,.049f,.073f);
                    sound(Wrist,Layer::Accent,.202f,.78f,.06f,-.14f,.69f,.14f);
                    break;
                case Tear:
                    // The wind-up and contact can be separated by a pause. Wait for
                    // the simulation's confirmed tear instead of a wall-clock timer.
                    if (finisher) sound(Finish,Layer::Accent,.56f,1.f,-.08f,.17f,.99f,.23f);
                    sound(Tear,Layer::Accent,finisher?.39f:.58f,1,-.42f,.57f,1,.18f,finisher?.068f:0.f);
                    finisher=false;
                    break;
                case Break:
                    if(d.moons){
                        const float flank=d.moons==1?.66f:-.61f;
                        sound(Break,Layer::Accent,.241f,d.moons==1?1.39f:1.66f,flank,flank*.4f,.78f,.36f);
                        sound(Sparks2,Layer::Collision,.125f,.91f,flank,flank*.73f,.81f,.23f);
                    }else sound(Break,Layer::Accent,.621f,1,.01f,.03f,1,.21f);
                    break;
                case Win: case Lose:
                    sound(cue,Layer::Accent,.394f,1,0,.06f,.94f,.24f,.033f);
                    break;
            }
        }
    }


};
} // namespace RiftAudio

struct FRiftSound::FNative : RiftAudio::Bank {};

FRiftSound::FRiftSound() = default;
FRiftSound::~FRiftSound() { Stop(); }

void FRiftSound::Update(UWorld* World, const rift::Duel& D)
{
    if (!World || !World->bAllowAudioPlayback || !GEngine || !GEngine->UseSound()) return;
    if (Native && Native->owner.Get()!=World) Stop();
    if (!Native) {
        if (!FPlatformMisc::GetEnvironmentVariable(TEXT("RIFT_SILENT")).IsEmpty()) return;
        Native=MakeUnique<FNative>();
        Native->load(World);
    }
    Native->update(D);
}

void FRiftSound::Stop()
{
    if (Native) {
        Native->stop();
        Native.Reset();
    }
}

