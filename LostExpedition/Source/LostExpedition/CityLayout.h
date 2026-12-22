#pragma once
#include "CityPlan.h"
#include "SeaLayout.h"
namespace Aegis
{
    // Two walkways per connection. The broad causeway is exposed and the narrow one has screens.
    template<class Emit>
    void BuildPlatforms(Emit Box)
    {
        using namespace SeaRoute;
        for (const auto& Bridge:Bridges)
        {
            const auto& A=Zones[Bridge.A];
            const auto& B=Zones[Bridge.B];
            const bool EW=A.X!=B.X;
            for (int i=0;i<20;++i)
            {
                const double T=(1650.+(i+.5)*95)/5200.;
                const double X=A.X+(B.X-A.X)*T,Y=A.Y+(B.Y-A.Y)*T;
                const double Z=A.Z+(B.Z-A.Z)*(i+.5)/20.;
                auto Strip=[&](double Offset,double Width,double H,double Top,Finish Style)
                {
                    Box({X+(EW?0:Offset),Y+(EW?Offset:0),Z+Top-H*.5},
                        {EW?96.:Width,EW?Width:96.,H},Style,true);
                };
                Strip(0,540,95,0,WalkTile);
                Strip(1120,295,85,0,GangwayMetal);
                if (i>2 && i<17) Strip(970,18,248,248,Marine);
                if (i%3==0) Strip(248,18,72,72,Orange);
            }
        }
        for (int j=1;j<DistrictCount;++j)
        {
            const auto& P=Zones[j];
            auto Part=[&](double X,double Y,double Z,double W,double D,double H,Finish Paint,bool Solid=true){
                Box({P.X+X,P.Y+Y,P.Z+Z},{W,D,H},Paint,Solid);
            };
            const Finish Color=j==Residential ? White : j==Research ? Marine : j==Industry ? Red :
                j==Aviation ? Orange : j==Hub ? Steel : Navy;
            constexpr Finish Decks[]={CargoRamp,Concourse,TimberDeck,FreightFloor,BarracksDeck,
                CleanFloor,FlightAsphalt,PumpDeck,BlastWall};
            static_assert(sizeof(Decks)/sizeof(Decks[0])==DistrictCount);
            Part(0,0,-80,3300,3300,160,Decks[j]);
            for (double Sign:{-1.,1.})
            {
                Part(Sign*580,Sign*520,155,116,460,310,j==Industry ? PressWall : j==Research || j==Residential ? Cladding : Color);
                Part(-Sign*570,Sign*530,90,198,340,180,Color);
                Part(Sign*570,Sign*560,375,670,670,34,Color);
                Part(Sign*540,-Sign*540,372,610,610,28,Steel);
                Part(Sign*1490,-Sign*1470,415,254,240,830,Color);
                for (int k=0;k<5;++k) Part(Sign*1490,-Sign*1470,195.+k*125,268,258,46,Marine,false);
                Part(0,Sign*213,2,3240,13,3,White,false);
                if (j==Residential || j==Hub)
                    for (int k=0;k<3;++k)
                        Part(Sign*740,Sign*(730+k*230),54,75,160,108,k%2 ? Orange : White);
                if (j==Industry) for (int k=0;k<7;++k)
                    Part(Sign*1280,-Sign*(500+k*128),76,208,114,152,k%2 ? Orange : Navy);
                if (j==Lower) Part(Sign*1260,0,254,590,2940,41,Navy);
            }
            // Roof structures stay above a 3 m access envelope.
            if (j==Lower)
            {
                // Dry crossover. Six 16 cm risers at either end clear the surge.
                Part(200,0,48,240,800,96,Steel);
                for (double Side:{-1.,1.})
                {
                    for (int Step=1;Step<=5;++Step)
                    {
                        const double H=96.-16.*Step,Y=Side*(370+60*Step);
                        Part(200,Y,H/2,240,60,H,Steel);
                        Part(200,Y+Side*24,H+1,240,10,2,Orange,false);
                    }
                    Part(200+Side*111,0,98,14,800,4,Orange,false);
                    for (int k=-3;k<=3;++k)
                        Part(200+Side*111,k*110,148,9,9,104,Navy);
                    Part(200+Side*111,0,200,10,758,10,Orange);
                    // Overhead pressure mains and suspended mounting frames.
                    Part(Side*790,0,319,68,3080,68,Steel,false);
                    for(int k=-5;k<=5;++k)
                    {
                        Part(Side*790,k*284,319,82,14,80,Orange,false);
                        Part(Side*790,k*284,382,12,14,62,Navy,false);
                    }
                }
                Part(0,0,434,3300,3300,42,Navy);
                Part(1625,0,198,46,3300,426,SlabPanel);
                Part(0,1625,198,3300,46,426,SlabPanel);
                for (int k=-3;k<=3;++k)
                {
                    Part(k*440,0,393,56,3040,39,Orange,false);
                    Part(k*440,1595,178,325,14,122,Marine,false);
                    Part(1595,k*440,178,14,325,122,Marine,false);
                }
            }
            if (j==Industry || j==Research)
            {
                for (double Side:{-1.,1.})
                {
                    Part(0,Side*510,423,3100,92,84,Steel,false);
                    for (int k=-4;k<=4;++k) Part(k*330,Side*510,423,36,120,118,Color,false);
                }
            }
            if (j==Aviation)
            {
                // Empty stand. Flightline is an investigation on foot.
                for (double Edge:{-1.,1.})
                {
                    Part(Edge*365,0,2,12,1060,2,Orange,false);
                    Part(0,Edge*530,2,742,12,2,Orange,false);
                }
            }
            if (j==Defense || j==Military)
                for (double Sign:{-1.,1.}) Part(0,Sign*760,250,150,180,500,Navy);
            if (j==Hub) Part(0,0,630,1420,1360,144,Marine);
            if (j==Research) Part(0,0,105,310,220,210,Marine);
        }
    }
}
