#pragma once
#include <algorithm>
#include <cmath>

namespace Field
{
    struct FootPose
    {
        float KneeX, KneeZ, AnkleX, AnkleZ;
    };

    // Solve two equal leg segments in the sagittal plane. The stance foot
    // travels backwards while the free foot swings forward over the ground.
    inline FootPose Solve(float Phase,float Speed,float HalfHeight,bool Crouch,bool Air)
    {
        const float Stride = std::min(1.f,Speed/420.f);
        const float Swing = std::sin(Phase);
        const float X = std::cos(Phase)*Stride*(Crouch ? 9.f : 24.f);
        const float Lift = Air ? (Crouch ? 7.f : 13.f) : std::max(0.f,-Swing)*Stride*(Crouch ? 7.f : 15.f);
        const float Z = 9.f-HalfHeight+Lift;
        constexpr float Hip = -9.f;
        constexpr float Bone = 42.f;
        const float Down = Hip-Z;
        const float Length = std::sqrt(X*X+Down*Down);
        const float Bend = std::sqrt(std::max(0.f,Bone*Bone-Length*Length*.25f))/std::max(Length,1.f);
        return {X*.5f+Down*Bend,(Hip+Z)*.5f+X*Bend,X,Z};
    }

    inline float CycleSpeed(float Speed,bool Crouch)
    {
        return std::min(Crouch ? 9.f : 16.f, Speed*(Crouch ? .048f : .03f));
    }
}
