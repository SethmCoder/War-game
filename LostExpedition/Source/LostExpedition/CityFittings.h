#pragma once
#include "CityPlan.h"

namespace Aegis
{
    // Centimetres from district origin. Z is the supporting surface, not the mesh pivot.
    struct Fitting
    {
        District Area;
        const char* Model;
        int X,Y,Z,Width,Depth,Height;
    };
    inline constexpr Fitting Fittings[]={
        {Cargo,"hand_truck",600,1350,0,61,71,141},
        {Cargo,"wooden_crate_01",710,1350,0,84,42,36},
        {Cargo,"wooden_crate_01",710,1410,0,84,42,36},
        {Cargo,"barrel_03",-1430,-1410,0,65,65,94},
        {Cargo,"barrel_03",-1350,-1410,0,65,65,94},
        {Hub,"metal_office_desk",-980,-455,0,201,96,80},
        {Hub,"vintage_radio_transceiver",-1020,-455,80,58,42,44},
        {Hub,"metal_stool_01",-970,-340,0,36,36,89},
        {Hub,"drawer_cabinet",-1160,-455,0,116,50,189},
        {Hub,"ceiling_fan",500,-530,305,147,147,53},
        {Residential,"old_bed_frame",-930,-540,0,201,91,121},
        {Residential,"wheelchair_01",-905,-345,0,84,111,111},
        {Residential,"folding_wooden_stool",-763,-540,0,56,56,45},
        {Residential,"drawer_cabinet",815,-492,0,116,50,189},
        {Residential,"ceiling_fan",-500,545,305,147,147,53},
        {Industry,"tool_cart",-990,475,0,128,76,97},
        {Industry,"metal_tool_chest",-840,475,0,70,42,66},
        {Industry,"old_military_compressor",775,-495,0,61,169,119},
        {Industry,"propane_tank",893,-473,0,35,35,56},
        {Industry,"propane_tank",943,-473,0,35,35,56},
        {Industry,"metal_office_desk",-930,-520,0,201,96,80},
        {Industry,"bench_vice_01",-1000,-520,80,41,21,30},
        {Industry,"metal_toolbox",-879,-520,80,41,28,31},
        {Military,"worn_metal_rack",-835,465,0,94,61,191},
        {Military,"wooden_military_crate",-999,465,0,125,53,47},
        {Military,"ammo_box",-996,465,47,27,10,19},
        {Military,"concrete_road_barrier",660,1260,0,156,65,84},
        {Research,"metal_office_desk",945,465,0,201,96,80},
        {Research,"desk_lamp_arm_01",893,465,80,21,62,90},
        {Research,"metal_stool_01",940,342,0,36,36,89},
        {Research,"drawer_cabinet",-995,501,0,116,50,189},
        {Aviation,"hand_truck",-1100,515,0,61,71,141},
        {Aviation,"tool_cart",-922,515,0,128,76,97},
        {Aviation,"metal_jerrycan",-780,515,0,36,18,47},
        {Aviation,"metal_jerrycan",-780,550,0,36,18,47},
        {Lower,"portable_generator",-910,1000,0,83,57,59},
        {Lower,"utility_box_01",-914,1140,0,54,44,113},
        {Lower,"old_military_compressor",1240,-960,0,61,169,119},
        {Lower,"modular_industrial_pipes_01_1",1380,-940,0,22,22,196},
        {Lower,"modular_industrial_pipes_01_1",1460,-940,0,22,22,196},
        {Defense,"utility_box_01",845,505,0,54,44,113},
        {Defense,"portable_generator",986,505,0,83,57,59},
        {Defense,"concrete_road_barrier",-813,-1230,0,156,65,84}
    };
}
