#pragma once
#include <cmath>
#include <initializer_list>

namespace Field
{
    struct LeafPoint { float Out, Across, Height; };

    // Coordinates relative to the crown in centimetres. Mature fronds sag
    // below the crown, while younger ones rise from its center.
    template<class Emit>
    void Frond(float Span, float Rise, float Droop, int Pairs, Emit Triangle)
    {
        auto Spine = [&](float T) -> LeafPoint
        {
            return {T*Span,0,Span*T*(Rise-Droop*T)};
        };
        for (int i=0; i<Pairs; ++i)
        {
            const float T = float(i)/Pairs;
            const float Next = float(i+1)/Pairs;
            const float Width = Span*(.028f+.17f*std::sin(3.141593f*(T*.91f+.08f)));
            for (int Sign : {-1,1})
            {
                auto A = Spine(T);
                auto B = Spine(Next);
                auto C = Spine(Next+.075f);
                auto D = Spine(T+.103f);
                C.Across = Sign*Width*.88f;
                D.Across = Sign*Width;
                C.Height -= Width*.39f;
                D.Height -= Width*.48f;
                if (Sign>0) { Triangle(A,B,C); Triangle(A,C,D); }
                else { Triangle(A,C,B); Triangle(A,D,C); }
            }
        }
    }
}
