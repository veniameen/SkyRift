#include "SkyTemple.h"
#include "RiftEnvWeather.inl"
TempleArt::World templeWorld;
template<class Export> void templeInit(Mesh& terrain,Export save){
    terrain.clear();
    terrain.v.reserve(350000);
    terrain.i.reserve(580000);
    templeWorld={};
    TempleArt art(terrain,templeWorld);
    art.pad(); save("Court",terrain); terrain.clear();
    art.palace(); save("Palace",terrain); terrain.clear();
    art.stairs(); save("Stairs",terrain); terrain.clear();
    art.guardian({9.12f,.29f,-20.4f},1.f,1.32f);
    art.guardian({-9.12f,.29f,-20.4f},-1.f,1.32f);
    save("Guardians",terrain); terrain.clear();
    art.brokenGate(); save("MoonGate",terrain); terrain.clear();
    art.mountains(); save("StoneForest",terrain); terrain.clear();
    art.galleries(); save("Courtyards",terrain); terrain.clear();
    art.rim(); save("Ramparts",terrain); terrain.clear();
    art.grove(); save("FloweringGrove",terrain); terrain.clear();
    art.bell(); save("Bell",terrain); terrain.clear();
    for(float side:{-1.f,1.f}){
        V p={side*6.46f,.681f,-20.71f};
        art.box(p,{1.9f,.812f,1.91f},TempleArt::slate());
        art.box(p+Y*.414f,{1.96f,.109f,1.96f},TempleArt::granite());
        art.censer(p+Y*.468f);
    }
    art.wetBanks(); save("Riverbanks",terrain); terrain.clear();
}
void templeFrame(float seconds,float riftIntensity,const Duel& g){
    TempleArt moving(body,templeWorld);
    const float age=g.ult()-presentation::Court,ruin=sstep(.035f,.255f,age);
    float blast=sstep(0,.21f,age)*sstep(1.19f,.32f,age);
    for(const auto& hit:g.bursts)
        if(hit.kind==FX::Ground||hit.kind==FX::Storm)
            blast=std::max(blast,sstep(0,.27f,g.t-hit.at)*sstep(1.06f,.34f,g.t-hit.at));
    weather(moving,seconds,g,blast);
    moving.wind(seconds,riftIntensity+blast*1.7f,u);
    moving.water(seconds,u);
    moving.cranes(seconds,riftIntensity+blast*.35f,u);
    moving.petals(seconds,riftIntensity,u.eye,blast,ruin);
    const size_t bellStart=body.v.size();
    moving.pendulum(seconds,riftIntensity);
    for(size_t i=bellStart;i<body.v.size();++i){
        auto& vertex=body.v[i];
        vertex.p=vertex.p*V{1.53f,1.53f,1.f}-Y*1.03f;
        vertex.n=unit(vertex.n*V{1,1,1.53f});
    }
    if(ruin>=1.f)return;
    for(float side:{-1.f,1.f}){
        V hearth={side*6.46f,2.273f,-20.71f};
        if(!TempleArt::inView(u,hearth,hearth+Y*2.2f,2.72f))continue;
        // Keep distant fire from reading as a crown on the opponent. Measure
        // clearance on the plane of the head, not in world-space XY.
        float visibility=1.f;
        const V head=g.enemy+Y*1.86f-u.eye,fire=hearth+Y*.45f-u.eye;
        const float nearDepth=dot(head,u.forward),farDepth=dot(fire,u.forward);
        if(g.engaged && g.ult()<0 && nearDepth>.1f && farDepth>nearDepth){
            const float gap=len(fire*(nearDepth/farDepth)-head);
            visibility=lerp(.075f,1.f,sstep(.44f,1.36f,gap));
        }
        visibility*=1.f-ruin;
        const size_t firstFlame=body.v.size();
        moving.flames(hearth,seconds,riftIntensity);
        for(size_t i=firstFlame;i<body.v.size();++i){
            body.v[i].glow*=visibility;
            body.v[i].p.y=lerp(body.v[i].p.y,hearth.y,ruin);
        }
        float pulse=(.9f+.084f*sinf(seconds*7.31f+side))*visibility;
        spot(hearth+Y*.45f,1.48f,V{1,.236f,.039f}*(.47f*pulse));
        spot(hearth+Y*.29f,2.14f,V{1,.146f,.059f}*(.161f*pulse));
        for(int i=1;i<=10;++i){
            float f=TempleArt::fract(rnd(i*31)+seconds*(.49f+.36f*rnd(i*114)));
            V p=hearth+pair(rnd(i*43)*tau)*(.62f+.19f*f)+Y*(f*2.166f);
            p.x+=.12f*sinf(f*6.f+i)+f*f*.76f;
            spot(p,.024f+.017f*rnd(i),V{1,.38f,.017f}*(3.f*(1.f-f)*visibility),.054f);
        }
    }
    int ordinal=0;
    for(const auto& lamp:templeWorld.lights){
        // A handful of soft pools, with the lamp bodies carrying the local bloom.
        ++ordinal;
        if(lamp.scale<.8f || len(lamp.p-u.eye)>68.f || !TempleArt::inView(u,lamp.p,lamp.p,1.75f*lamp.scale))continue;
        float pulse=(.89f+.095f*sinf(seconds*3.1f+ordinal*3.731f))*(1.f-.8f*blast)*(1.f-ruin);
        V p=lamp.p+unit(u.eye-lamp.p)*(.42f*lamp.scale);
        spot(p,1.08f*lamp.scale,V{1,.26f,.059f}*(.26f*pulse));
    }
}
