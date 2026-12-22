#pragma once
#include "SeaRoute.h"
#include <initializer_list>

namespace SeaRoute
{
    struct Vec { double X,Y,Z; };
    enum Finish { Navy, Steel, White, Orange, Water, Marine, Red, Concrete, Sheet, Plaster, Tile, Linoleum, Cot, Desk, Crate, Rack,
        WalkTile, FlightAsphalt, Concourse, Blockwork, PumpDeck,
        BarracksDeck, SlabPanel, ShedRoof, BlastWall, Cladding,
        PressWall, FreightFloor, CargoRamp, LabGlaze, NavyPier,
        ServiceShutter, Precast, RibbedTower, SaltSheet, OldShutter,
        GangwayMetal, CoastalPier, CleanFloor, TimberDeck, Runway, FinishCount };
    inline constexpr Vec GateCenter{2070,0,220},GateSize{54,510,440},StationSize{76,108,172};
    // Two quay entrances feed a service loop. Keep the longitudinal patrol lanes
    // at 2180 and 5520 clear of furniture and station collision.
    template<class Emit>
    void Annex(Area Zone,Emit Box)
    {
        const bool Medical=Zone==Glass, FreightHall=Zone==Graycap;
        const Finish Wall=Medical ? LabGlaze : FreightHall ? Blockwork : Precast;
        const Finish Stripe=Medical ? Marine : FreightHall ? Orange : Red;
        Box({3700,-4030,-80},{4400,4260,160},Medical ? Tile : FreightHall ? FreightFloor : Linoleum);
        for(double X:{1520.,5880.})
            Box({X,-4025,230},{40,4250,460},Wall);
        Box({3700,-6140,230},{4400,40,460},Wall);
        Box({3700,-2360,230},{2700,40,460},Wall);
        Box({3700,-2328,330},{2700,24,45},Stripe,false);
        Box({3700,-4260,475},{4460,3920,30},Sheet);
        for(double X:{2170.,3700.,5510.})
        {
            Box({X,-4260,432},{42,3800,56},Steel);
            for(double Y:{-3100.,-5140.})
                Box({X,Y,397},{78,260,14},White,false);
        }
        // A treatment suite, freight sorting cages and a protected signals room.
        if (Medical)
        {
            for(double X:{2900.,4630.})
            {
                Box({X,-3320,210},{32,1340,420},Wall);
                for(double Y:{-5570.,-4930.})
                    Box({X,Y,55},{165,315,110},Cot);
            }
            for(double X:{3450.,4120.})
                Box({X,-3470,53},{185,470,106},Desk);
            Box({3730,-4290,175},{1120,32,350},Marine);
        }
        else if (FreightHall)
        {
            for(int Row=0;Row<3;++Row)
            {
                const double Y=-3250.-Row*1050;
                const double X=Row==1 ? 4350 : 3030;
                for(int i=0;i<3;++i)
                    Box({X+i*245,Y,117},{230,330,234},Crate);
                Box({X+245,Y,243},{760,350,18},Orange);
            }
            Box({4500,-3030,60},{440,180,120},Desk);
        }
        else
        {
            Box({3700,-3870,215},{2440,50,430},Concrete);
            for(double X:{2690.,4710.})
            {
                Box({X,-4760,220},{50,990,440},Wall);
                Box({X,-5610,150},{180,220,300},Rack);
                Box({X,-3200,57},{270,200,114},Desk);
            }
            for(int i=0;i<4;++i)
                Box({3200.+i*340,-5950,150},{232,185,300},Rack);
        }
    }
    template<class Emit>
    void Layout(Area Zone,Emit Box)
    {
        const bool Cargo=Zone==AegisDock;
        const bool Lab=Zone==Glass;
        if (!Cargo) Box({2800,0,-145},{39000,39000,36},Water,false);
        else
        {
            // Leave the sealed Lower Works and both descending approaches dry.
            Box({-100,0,-470},{33200,39000,36},Water,false);
            Box({19400,-8550,-470},{5800,21900,36},Water,false);
            Box({19400,13400,-470},{5800,12200,36},Water,false);
            Box({19400,4850,-990},{5800,4900,36},Water,false);
        }
        Box({3700,0,-80},{4400,3800,160},Zone==Glass ? CoastalPier : Zone==Graycap ? Runway : Zone==Blackwater ? NavyPier : CargoRamp);
        Box({0,0,-65},{1600,980,130},Navy);
        Box({0,0,-6},{1590,970,12},Steel);
        Box({1150,0,-12},{710,360,24},White);
        Box({-580,0,170},{285,740,340},White);
        Box({-580,0,223},{290,748,107},Marine);
        Box({-580,0,357},{352,840,34},Navy);
        Box({-580,0,535},{22,22,325},Steel);
        Box({-580,0,613},{18,300,17},White);
        Box({-580,0,711},{28,28,25},Orange);
        if (HasAnnex(Zone)) Annex(Zone,Box);
        for (double Side:{-1.,1.})
        {
            Box({0,Side*475,47},{1590,26,94},White);
            Box({1150,Side*176,45},{700,12,90},Steel);
            if (Side<0 && HasAnnex(Zone)) Box({3700,-1875,64},{2700,40,128},Navy);
            else Box({3700,Side*1875,64},{4400,40,128},Navy);
            Box({1510,Side*1040,70},{26,1700,140},Steel);
            Box({3690,Side*360,1},{4270,14,2},Orange,false);
            for (int i=0;i<8;++i)
                Box({1630.+i*540,Side*303,2},{203,12,3},White,false);
            if (Cargo) Box({2070,Side*1070,223},{55,1640,446},Navy);
            // Open-sided sheds leave a central lane and a second path behind cover.
            const double X=Side<0 ? 3600 : 4920;
            Box({X,Side*1580,212},{1360,38,424},Zone==Blackwater ? OldShutter : ServiceShutter);
            Box({X,Side*1090,438},{1470,1120,28},ShedRoof);
            for (double Edge:{-620.,620.})
                Box({X+Edge,Side*641,212},{44,44,424},Orange);
            for (int i=0;i<4;++i)
            {
                const double P=Side<0 ? 4670.+i*269 : 2420.+i*300;
                Box({P,Side*940,133},{255,524,266},i%2 ? SaltSheet : (Lab ? Marine : Navy));
                for (int k=0;k<5;++k)
                    Box({P-100+k*48,Side*674,133},{8,8,240},Steel,false);
            }
        }
        if (!Cargo) Box({5880,0,80},{40,3800,160},Navy);
        if (Cargo)
        {
            Box({2070,0,513},{105,3800,140},Steel);
            for (int i=0;i<3;++i)
            {
                const double X=2400.+i*1450;
                Box({X,-1810,990},{114,114,1980},Orange);
                Box({X,-1190,1930},{112,2890,140},Orange);
                Box({X,-80,1580},{12,12,600},Navy);
                Box({X,-80,1260},{230,84,70},Steel);
            }
        }
        if (Lab)
        {
            // Glass process cabinets and benches around the specimen register.
            for (double X:{3180.,4030.})
            {
                Box({X,-1160,58},{145,515,116},Steel);
                for (double Y:{-1320.,-1170.,-1020.})
                {
                    Box({X,Y,198},{92,102,164},Marine);
                    Box({X,Y,285},{117,118,12},White);
                }
            }
            Box({3600,-1548,270},{1280,26,74},Marine);
            Box({2590,1150,480},{290,290,960},White);
            Box({2590,1150,855},{300,300,78},Marine);
        }
        if (Zone==Graycap)
        {
            for (int i=0;i<9;++i)
                Box({1740.+i*460,0,2},{210,28,3},White,false);
            for (double Side:{-1.,1.})
                Box({5170,Side*1680,563},{216,148,1126},Steel);
            Box({5170,1680,1180},{456,376,160},Marine);
            Box({5170,1680,1270},{520,438,20},White);
        }
        if (Zone==Blackwater)
        {
            // Patrol boat alongside the far end of the quay.
            Box({6710,-540,-45},{1550,782,152},Navy);
            Box({6730,-540,228},{650,586,404},Steel);
            Box({6730,-540,324},{664,610,96},Marine);
            Box({6730,-540,451},{735,646,44},White);
            Box({6760,-540,704},{35,35,500},White);
            Box({6760,-540,939},{57,426,31},Steel);
            Box({5650,-540,4},{405,360,8},Orange,false);
            for (double Y:{-1680.,1680.})
            {
                Box({2980,Y,450},{265,230,900},RibbedTower);
                Box({2980,Y,855},{515,410,154},Marine);
                Box({2980,Y,946},{544,444,32},Steel);
            }
        }
    }
}
