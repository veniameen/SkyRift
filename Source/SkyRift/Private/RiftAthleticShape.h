#pragma once
#include "RiftBackShape.h"
#include <cmath>

// Centimetres in the shared MetaHuman reference pose. +Y faces the camera.
// This is sampled before skinning by the body, the neck and the fitted inlay.
namespace RiftAthleticShape
{
struct Delta { float X, Y, Z; };

inline float Bell(float T)
{
    return std::exp(-T*T);
}

inline Delta Sculpt(float X,float Y,float Z)
{
    using RiftBackShape::Ramp;
    const float A=X<0.f?-X:X;
    if(Z<=111.f||Z>=162.f||A>=38.f)return {};
    const float Side=X<0.f?-1.f:1.f;
    const float High=Ramp(162.f,158.f,Z)*(1.f-Ramp(157.f,157.8f,Z)*Ramp(-1.f,2.f,Y));
    const float Sleeve=Ramp(38.f,28.f,A)*High;
    // Allow the acromion to sit below the neck. Curve back to the head
    // of the humerus, keeping the outer third of the deltoid round.
    const float Slope=Ramp(5.35f,14.95f,A)*Ramp(134.f,153.f,Z)*High*Ramp(34.f,24.f,A);
    const float Drop=(2.91f-1.10f*Ramp(15.f,22.f,A))*Slope;
    const float Tuck=1.68f*Ramp(5.f,20.f,A)*Ramp(122.f,144.f,Z)*Sleeve;
    const float Cap=Bell((A-22.15f)/3.35f)*Bell((Z-146.f)/4.50f);
    const float Torso=Ramp(111.f,120.f,Z)*Ramp(142.f,130.f,Z)*Ramp(20.f,14.f,A);
    const float Flank=.75f*Ramp(3.f,15.f,A)*Torso;
    float Out=.32f*Cap*Ramp(-15.f,-9.f,Y)*Sleeve-Flank-Tuck;
    const float Face=Ramp(1.f,7.f,Y)*Ramp(157.f,153.f,Z)*Ramp(20.f,13.f,A);
    // Upper and costal fibres converge laterally. Separate the deltoid
    // from the chest and roll the inferior fold into the rib cage.
    const float Groove=A-(16.62f+.40f*(Z-143.f));
    const float V=Z-143.6f-.088f*A;
    const float Chest=Ramp(.45f,3.8f,A)*Bell((A-8.8f)/6.f);
    const float Pectoral=Chest*(.94f*Bell(V/4.4f)+.28f*Bell((V-4.9f)/3.3f)
        -.30f*Bell((V+5.25f)/1.58f));
    const float Notch=.25f*Bell(A/1.26f)*Bell((Z-144.f)/6.7f);
    float Depth=Face*Ramp(132.f,137.f,Z)*(Pectoral-Notch);
    Depth+=Ramp(-3.f,4.f,Y)*Sleeve*(.68f*Cap-.43f*Bell(Groove/1.7f)*Ramp(134.f,141.f,Z)*Ramp(154.f,149.f,Z));
    // The clavicle and the hollow above it occupy an oblique plane.
    const float D=(Z-Y-146.f)-(-3.04f+.51f*A);
    const float Root=Ramp(4.4f,7.f,A)*Ramp(16.7f,12.2f,A)*Ramp(.1f,4.f,Y)*Ramp(146.f,150.f,Z)*Ramp(157.f,154.f,Z);
    const float Ridge=Root*(.35f*Bell(D/1.32f)-.23f*Bell((D-2.12f)/1.6f));
    // A restrained abdominal wall and a taper above the waist.
    const float Core=Torso*Ramp(4.f,10.f,Y);
    const float Rectus=Bell((A-3.54f)/3.4f);
    const float Rib=Z-.16f*A;
    Depth+=Core*(.36f*Rectus-.22f*Bell(A/1.1f)
        -.29f*Rectus*(Bell((Rib-120.8f)/1.1f)+Bell((Rib-127.65f)/1.21f))
        -.21f*Bell((A-8.2f-.125f*(Z-123.f))/1.68f));
    return {Side*Out,Depth+Ridge,-Drop+.72f*Ridge};
}

inline Delta Offset(float X,float Y,float Z,float Strength=1.f)
{
    const float F=RiftBackShape::Advance(X,Y,Z);
    const auto M=Sculpt(X,Y,Z);
    return {Strength*M.X,F+Strength*M.Y,RiftBackShape::Pitch*F+Strength*M.Z};
}
}
