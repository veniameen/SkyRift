#pragma once
#include "SkyDuel.h"
#include "RiftPresentation.h"
#include "SkyPose.h"
#include <unordered_map>
namespace rift {
constexpr V gold{1,.44f,.055f}, ivory{1,.81f,.42f}, crimson{1,.03f,.055f}, violet{.23f,.27f,1};
struct Vert {V p,n,c; float metal=.0f,rough=.45f,glow=0,opacity=1;};
struct Mesh {
    std::vector<Vert> v;
    std::vector<uint32_t> i;
    void clear(){v.clear();i.clear();}
    void tri(int a,int b,int c){i.insert(i.end(),{(uint32_t)a,(uint32_t)b,(uint32_t)c});}
    void quad(Vert a,Vert b,Vert c,Vert d){int k=(int)v.size();v.insert(v.end(),{a,b,c,d});tri(k,k+1,k+2);tri(k,k+2,k+3);}
};
#include "SkyFace.h"
struct FRiftJoint
{
    const char* Name;
    int Parent;
    V Offset;
};

inline constexpr FRiftJoint BindPose[] = {
    {"hips", -1, {0.0f, 1.01f, 0.0f}},
    {"chest", 0, {0.0f, 0.19f, 0.0f}},
    {"head", 1, {0.0f, 0.46f, 0.0f}},
    {"upperArmL", 1, {0.243f, 0.33f, 0.0f}},
    {"forearmL", 3, {0.0f, -0.315f, 0.0f}},
    {"handL", 4, {0.0f, -0.262f, 0.0f}},
    {"thighL", 0, {0.101f, -0.01f, 0.0f}},
    {"shinL", 6, {0.0f, -0.46f, 0.0f}},
    {"footL", 7, {0.0f, -0.44f, 0.0f}},
    {"robeL", 0, {0.12f, 0.04f, -0.04f}},
    {"sashL", 1, {0.17f, 0.33f, -0.09f}},
    {"upperArmR", 1, {-0.243f, 0.33f, 0.0f}},
    {"forearmR", 11, {0.0f, -0.315f, 0.0f}},
    {"handR", 12, {0.0f, -0.262f, 0.0f}},
    {"thighR", 0, {-0.101f, -0.01f, 0.0f}},
    {"shinR", 14, {0.0f, -0.46f, 0.0f}},
    {"footR", 15, {0.0f, -0.44f, 0.0f}},
    {"robeR", 0, {-0.12f, 0.04f, -0.04f}},
    {"sashR", 1, {-0.17f, 0.33f, -0.09f}},
    {"hair", 2, {0.0f, 0.16f, -0.08f}},
    {"hairTip", 19, {0.0f, -0.34f, -0.2f}},
};

// Resolve sockets and eye vectors from the exact authored local rotations supplied to UE.
struct Rig {
    struct Bone {V p; Basis mat,local;};
    std::array<Bone, std::size(BindPose)> bones{};
    std::array<float,FaceWeights::Count> weights{};
    V R{},L{},eyes{};
    float sink=0,attack=0,guard=0;
    void solve(V origin,V fwd,const Pose& pose,float scale,const FaceState& face,const FighterSockets* live=nullptr){
        if(live && live->valid){
            R=live->right;L=live->left;eyes=live->eyes;
            bones[2].p=live->head;bones[2].mat=live->axes;
            sink=pose.sink;attack=pose.attack;guard=pose.guard;
            return;
        }
        Basis orient;
        orient.z=unit(fwd);orient.x=unit(cross(Y,orient.z));orient.y=cross(orient.z,orient.x);
        sink=pose.sink;attack=pose.attack;guard=pose.guard;
        for(size_t i=0;i<bones.size();++i){
            auto& bone=bones[i];
            const auto& spec=BindPose[i];
            const auto parent=spec.Parent;
            const Basis basis=parent<0?orient:bones[parent].mat;
            bone.p=parent<0?origin+Y*((1.01f-sink)*scale):bones[parent].p+basis*(spec.Offset*scale);
            bone.local=rot(rotation(spec.Name,pose));
            bone.mat=basis*bone.local;
        }
        R=bones[13].p-bones[13].mat.y*(.073f*scale);
        L=bones[5].p-bones[5].mat.y*(.073f*scale);
        eyes=bones[2].p+bones[2].mat*V{0,.098f,.088f};
        const FaceWeights blend(face,bones[2].p,bones[2].mat,scale);
        std::copy(std::begin(blend.w),std::end(blend.w),weights.begin());
    }
};
struct alignas(16) Params {
    V eye;float aspect; V right;float focal;V up;float time;V forward;float cut;
    V planet;float size;V flash;float impact;V p1;float charge;V p2;float warning;V timing;float strike;
    V sun;float twilight;V tangent;float farLight;V lightUp;float cinematic;
};
struct Stage {
    Rig hero,boss;
    #include "RiftEnvCamera.inl"
    Mesh body,fx;
    Params u{};
    float t=0;
    void spot(V p,float w,V color,float h=0,float a=0,float shape=1){
        if(w<=.00001f)return;
        V x=(u.right*cosf(a)+u.up*sinf(a))*w;
        V y=(u.up*cosf(a)-u.right*sinf(a))*(h<=0?w:h);
        fx.quad({p-x-y,{-1,-1,shape},color},{p+x-y,{1,-1,shape},color},{p+x+y,{1,1,shape},color},{p-x+y,{-1,1,shape},color});
    }
    #include "SkyTemple.inl"
    #include "RiftFxForms.inl"
    #include "SkyDragon.inl"
    #include "RiftFxSky.inl"
    #include "RiftFxFlight.inl"
    #include "RiftFxCombat.inl"
    #include "RiftFxCues.inl"
    void build(const Duel& g,float aspect,const FighterSockets* playerBones=nullptr,const FighterSockets* enemyBones=nullptr){
        // The input state suppresses revealing() on pause. Keep the held portrait
        // and its FX on the cutaway clock even if this is the first displayed sample.
        if(g.paused&&g.cutaway()<.94f&&!g.over()){
            Duel still=g;still.paused=false;
            build(still,aspect,playerBones,enemyBones);
            return;
        }
        body.clear();fx.clear();
        silk.clear();airLens.clear();debris.clear();mantle.clear();emitters.clear();
        bool title=g.state==State::Title;
        t=title?g.clock:g.t+g.elapsed;
        float age=g.ult(),cut=age-1.23f;
        if(g.revealing())t+=g.cutaway();
        float panic=expf(-19*(t-g.hitAt)),pain=expf(-11*(t-g.damageAt));
        float shock=expf(-16*(t-g.parryAt));
        float shake=panic*.012f+pain*.042f+shock*.047f+(cut>0?.103f*expf(-5*cut):0)+(g.broken?.076f*expf(-3*(cut-.69f)):0);
        V d=g.pf,b=g.ef;
        frameCamera(g,aspect,playerBones,enemyBones,shake);
        const V eye=u.eye;
        u.time=t;u.cut=cut;
        u.flash=crimson*(pain*.136f)+ivory*(panic*.042f+shock*.081f);
        u.timing={t-g.parryAt,t-g.dashAt,t-g.castTime};
        u.strike=g.heavy?panic:0;
        u.impact=shake+.046f*g.dash();
        u.p1=g.player+Y;u.p2=g.enemy+Y;
        u.charge=g.charge()+g.drawStrength()*.28f;
        u.warning=g.dangerous()?sstep(.95f,.25f,g.untill())*sstep(-.32f,0,g.untill()):0;
        u.sun=unit({-.58f,.64f,-.5f});u.tangent=unit(cross(-u.sun,Y));u.lightUp=cross(u.tangent,-u.sun);
        u.cinematic=title||g.revealing()||(age>=0&&age<presentation::Wide)?2.f:age>=0?1.f:0;
        // The reveal advances on the cutaway clock while the duel is frozen.
        // Keep its storm through the return, even on a skipped portrait.
        const float storm=g.phase2?.65f-.06f*sstep(0,2.65f,g.t-g.ascentTime):0.f;
        u.twilight=std::max(storm,sstep(.0f,1.01f,age));
        u.farLight=31.f;
        if(g.revealing())u.twilight=storm*sstep(.0f,.37f,g.cutaway());
        templeFrame(t,u.twilight,g);
        Pose player=bodyPose(g,false),enemy=bodyPose(g,true);
        if(age>=0)player.charge=sstep(.45f,.90f,age)*sstep(1.33f,1.09f,age);
        FaceState pf{t,title?.74f:g.engaged?.68f:.18f,sat(g.drawStrength()+g.charge()+panic*.44f),sat(g.hurt()+player.down),g.enemy+Y*1.92f,false};
        FaceState bf{t,title?.69f:g.engaged?.71f:.29f,sat(u.warning+.19f*g.phase2),sat(enemy.hurt+enemy.down),g.player+Y*1.73f,true};
        pf.openL=sat(g.guard()+.42f*g.drawStrength()+player.airborne*.58f+g.charge());
        pf.openR=sat(g.guard()+g.drawStrength()+player.airborne*.33f+g.charge()+sstep(.62f,.34f,g.swing()));
        bf.openL=sat(u.warning+enemy.airborne*.49f);
        bf.openR=sat(u.warning+enemy.airborne*.43f+enemy.down*.71f);
        if(title){pf.target=bf.target=eye;}
        if(g.revealing()){
            bf.target=eye;bf.pain=sstep(.37f,0,g.cutaway());bf.rage=.81f*sstep(.05f,.52f,g.cutaway());
            bf.focus=sstep(0,.34f,g.cutaway());enemy.hurt=0;enemy.guard=0;enemy.down=.027f;
            enemy.time=t;enemy.attack=-1;
            u.warning=.37f*sstep(.0f,.87f,g.cutaway());
        }
        if(age>=0&&age<.69f){
            // The guardian bellows. The swordsman inhales and tightens his
            // jaw as the seal ignites, exhaling only as the camera cuts wide.
            float settle=sstep(.04f,.31f,age);
            pf.rage=.27f*(1.f-settle)+.035f+.58f*sstep(.505f,.645f,age);
            pf.focus=.73f+.27f*settle;
            pf.target=eye;
        }
        hero.solve(g.player,d,player,1.04f,pf,playerBones);
        boss.solve(g.enemy,b,enemy,1.145f,bf,enemyBones);
        choreography(g,d);
    }
};
}
