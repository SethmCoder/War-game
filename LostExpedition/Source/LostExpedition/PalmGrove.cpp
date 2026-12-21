#include "PalmGrove.h"
#include "PalmGeometry.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
    struct Leaves
    {
        TArray<FVector> Positions, Normals;
        TArray<int32> Indices;

        void Triangle(FVector A,FVector B,FVector C)
        {
            const FVector Normal = FVector::CrossProduct(B-A,C-A).GetSafeNormal();
            // Independent backs keep crowns visible from the trail and above.
            auto Face = [&](FVector U,FVector V,FVector W,FVector N)
            {
                const int32 Start = Positions.Num();
                Positions.Add(U); Positions.Add(V); Positions.Add(W);
                for (int i=0;i<3;++i) { Indices.Add(Start+i); Normals.Add(N); }
            };
            Face(A,C,B,Normal);
            Face(A,B,C,-Normal);
        }
    };
}

void BuildPalmGrove(AActor* Owner,UStaticMesh* Trunk,FVector Origin,int32 Seed)
{
    FRandomStream Rand(Seed);
    auto* Bark = NewObject<UInstancedStaticMeshComponent>(Owner);
    Owner->AddInstanceComponent(Bark);
    Bark->SetMobility(EComponentMobility::Movable);
    Bark->SetStaticMesh(Trunk);
    Bark->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Bark->SetCullDistances(8300,10500);
    Bark->RegisterComponent();
    if (auto* Mat = Bark->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue("Color",FLinearColor(.18,.11,.061));

    // Separate sectors keep an off-camera stand from drawing the entire island.
    for (int Sector=0; Sector<8; ++Sector)
    {
        auto* Crown = NewObject<UProceduralMeshComponent>(Owner);
        Owner->AddInstanceComponent(Crown);
        Crown->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Crown->RegisterComponent();
        Crown->SetWorldLocation(Origin);
        Crown->SetCullDistance(10500);
        Leaves Shapes[3];
        for (int Tree=0; Tree<12; ++Tree)
        {
            const float X = -1400 + (Sector%4)*1880 + Rand.FRandRange(0,1840);
            const float Y = (Sector<4 ? -1 : 1)*Rand.FRandRange(X>3060 ? 810 : 1540,2230);
            const float Height = Rand.FRandRange(430,990);
            const float Width = Rand.FRandRange(.21,.39);
            const FRotator Lean(Rand.FRandRange(-9,9),Rand.FRandRange(0,360),0);
            const FVector Root(X,Y,-10);
            const FVector Stem = Lean.RotateVector(FVector(0,0,Height));
            Bark->AddInstance(FTransform(Lean,Origin+Root+Stem*.5,FVector(Width,Width,Height/100)),true);
            for (int Fan=0;Fan<10;++Fan)
            {
                const float Azimuth = Fan*137.508f+Lean.Yaw;
                const FVector Out = FRotator(0,Azimuth,0).Vector();
                const FVector Across(-Out.Y,Out.X,0);
                const FVector Center = Root+Stem;
                auto WorldPoint = [&](Field::LeafPoint P)
                {
                    return Center+Out*P.Out+Across*P.Across+FVector(0,0,P.Height);
                };
                const float Span = Rand.FRandRange(155,250)*(Fan<3 ? .73f : 1.f);
                const float Rise = 1.29f-Fan*.097f;
                Field::Frond(Span,Rise,.82f,8,[&](auto A,auto B,auto C)
                {
                    Shapes[Fan/4].Triangle(WorldPoint(A),WorldPoint(B),WorldPoint(C));
                });
            }
        }
        const FLinearColor Shades[] = {{.16,.32,.058},{.063,.206,.047},{.11,.144,.037}};
        for (int Shade=0; Shade<3; ++Shade)
        {
            const auto& Batch = Shapes[Shade];
            Crown->CreateMeshSection(Shade,Batch.Positions,Batch.Indices,Batch.Normals,
                TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            if (auto* Mat = Crown->CreateDynamicMaterialInstance(Shade,Trunk->GetMaterial(0)))
                Mat->SetVectorParameterValue("Color",Shades[Shade]);
        }
    }
}
