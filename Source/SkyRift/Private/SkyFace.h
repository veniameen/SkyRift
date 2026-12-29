#pragma once
// Included inside rift after Mesh and Vert. All deltas are bone-local in metres.
// Channels follow the blend shapes produced by Art/Warriors/portrait.mjs.
struct FaceState {
    float time = 0, focus = 0, rage = 0, pain = 0;
    V target{};   // eye position of the target in world space
    bool enemy = false;
    float openL = 0, openR = 0;
};

struct FaceWeights {
    enum { Focus, Rage, Pain, Blink, Left, Right, Upward, Downward,
           Breath, Smirk, BlinkFocus, BlinkRage, BlinkPain, WindA, WindB, OpenLeft, OpenRight, CurlLeft, CurlRight, Count };
    float w[Count]{};
    FaceWeights(const FaceState& s,V p,Basis basis,float size) {
        const float tm=std::max(0.f,s.time)+(s.enemy?.916f:0.f);
        const float hurt=sat(s.pain);
        const float shout=sat(s.rage)*(1.f-hurt);
        const float alert=sat(s.focus)*(1.f-hurt-shout);
        const float rest=1.f-hurt-shout-alert;
        w[Focus]=alert; w[Rage]=shout; w[Pain]=hurt;
        const float inhale=.5f+.5f*sinf(tm*2.37f+.24f*sinf(tm*1.11f));
        w[Breath]=inhale*(rest+.27f*alert);
        w[Smirk]=(s.enemy?.81f:.32f)*(rest+.51f*alert)*(.68f+.32f*sinf(tm*1.25f+1.94f));
        // A brief, irregular blink and a delayed second blink, inhibited at contact.
        auto blink=[&](float start,float duration){
            const float q=fmodf(tm,11.38f)-start;
            return sstep(0.f,duration*.34f,q)*sstep(duration,duration*.48f,q);
        };
        const float blinkWeight=std::max({blink(1.63f,.169f),blink(5.96f,.185f),
                                blink(6.26f,.127f),blink(9.56f,.151f)})*(1.f-.81f*shout);
        // Apply the exact closure of each expression. Closing already narrowed eyes
        // by a second full lid height would send the upper lash through the cheek.
        w[Blink]=blinkWeight*rest;
        w[BlinkFocus]=blinkWeight*alert;
        w[BlinkRage]=blinkWeight*shout;
        w[BlinkPain]=blinkWeight*hurt;

        const V v=s.target-(p+basis*V{0,.103f*size,.081f*size});
        const float f=std::max(.01f,dot(v,basis.z));
        const float lock=sstep(-.36f,.25f,dot(unit(v),basis.z))*(1.f-.68f*hurt);
        // Small saccades bring the gaze to rest between larger target changes.
        const float tick=.12f*sinf(1.98f*tm)+.07f*sinf(6.4f*tm+1.7f);
        const float h=std::clamp(atan2f(dot(v,basis.x),f)*2.65f*lock+tick,-1.f,1.f);
        const float k=std::clamp(atan2f(dot(v,basis.y),f)*2.57f*lock+.057f*cosf(tm*3.18f),-1.f,1.f);
        w[Left]=std::max(0.f,h); w[Right]=std::max(0.f,-h);
        w[Upward]=std::max(0.f,k); w[Downward]=std::max(0.f,-k);
        const float breeze=tm*(s.enemy?4.21f:3.71f)+.36f*sinf(tm*1.94f);
        const float strength=.61f+.3f*shout+.12f*hurt+.08f*inhale;
        w[WindA]=strength*sinf(breeze); w[WindB]=strength*cosf(breeze);
        w[OpenLeft]=sat(s.openL); w[OpenRight]=sat(s.openR);
        w[CurlLeft]=4.f*w[OpenLeft]*(1.f-w[OpenLeft]);
        w[CurlRight]=4.f*w[OpenRight]*(1.f-w[OpenRight]);
    }
};

