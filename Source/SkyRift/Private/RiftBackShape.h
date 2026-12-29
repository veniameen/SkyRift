#pragma once

// Hero bind coordinates in cm. Use this same field on either side of the
// 93-vertex neck seam. The upper scapula rolls forward and down. Its
// medial edge preserves a little more height than the lateral slope.
namespace RiftBackShape
{
constexpr float Pitch = -.48f;
inline float Ramp(float From,float To,float Value)
{
    const float T=(Value-From)/(To-From);
    return T<=0.f?0.f:T>=1.f?1.f:T*T*(3.f-2.f*T);
}
inline float Advance(float X,float Y,float Z)
{
    const float A=X<0.f?-X:X;
    const float Height=Ramp(139.f,154.6f,Z)*Ramp(162.f,157.f,Z);
    const float Blade=Ramp(-5.3f,-13.7f,Y)*Ramp(-24.f,-18.3f,Y);
    const float Across=Ramp(18.f,9.f,A)*(1.60f+.49f*Ramp(0.f,6.f,A));
    return Height*Blade*Across;
}
}
