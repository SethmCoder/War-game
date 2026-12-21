#include "FieldKit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FieldKit
{
    struct KitPoint
    {
        int32 X,Y,Z;
        FVector Position() const { return FVector(X,Y,Z)*.01; }
    };
    struct KitFace { uint16 A,B,C,Shade; };
    struct KitMesh
    {
        const TCHAR* Name;
        const KitPoint* Vertices;
        const KitFace* Faces;
        int32 Count,VertexCount;
    };
    #include "FieldKitData.inl"

    UProceduralMeshComponent* Build(UStaticMeshComponent* Proxy, FName Model)
    {
        if (!Proxy || !Proxy->GetStaticMesh() || !Proxy->IsVisible()) return nullptr;
        auto* Base=Proxy->GetStaticMesh()->GetMaterial(0);
        if (!Base) return nullptr;
        const KitMesh* Found=nullptr;
        for (const auto& Entry:Library)
            if (Model==FName(Entry.Name)) { Found=&Entry; break; }
        if (!Found) return nullptr;
        auto* Owner=Proxy->GetOwner();
        auto* Visual=NewObject<UProceduralMeshComponent>(Owner);
        Visual->SetupAttachment(Proxy);
        Visual->SetMobility(EComponentMobility::Movable);
        Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Visual->SetCanEverAffectNavigation(false);
        Visual->SetAbsolute(false,false,true);

        Owner->AddInstanceComponent(Visual);
        Visual->RegisterComponent();
        int32 Section=0;
        for (int32 Shade=0;Shade<int32(UE_ARRAY_COUNT(Palette));++Shade)
        {
            TArray<FVector> Points,Normals;
            TArray<int32> Indices;
            for (int32 i=0;i<Found->Count;++i)
            {
                const auto& Face=Found->Faces[i];
                if (Face.Shade!=Shade) continue;
                const auto* V=Found->Vertices;
                const FVector A=V[Face.A].Position(),B=V[Face.B].Position(),C=V[Face.C].Position();
                const FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
                for (const FVector& P:{A,C,B})
                {
                    Indices.Add(Points.Add(P));
                    Normals.Add(Normal);
                }
            }
            if (!Points.Num()) continue;
            Visual->CreateMeshSection(Section,Points,Indices,Normals,TArray<FVector2D>(),
                TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            auto* Paint=Visual->CreateDynamicMaterialInstance(Section++,Base);
            if (!Paint) { Visual->DestroyComponent(); return nullptr; }
            const uint32 RGB=Palette[Shade];
            Paint->SetVectorParameterValue("Color",FLinearColor::FromSRGBColor(
                FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))));
        }
        return Visual;
    }

    bool Attach(UStaticMeshComponent* Proxy,FName Model,double FloorOffset)
    {
        auto* Visual=Build(Proxy,Model);
        if (!Visual) return false;
        Visual->SetRelativeLocation(FVector(0,0,-50+FloorOffset/Proxy->GetComponentScale().Z));
        Proxy->SetVisibility(false,false);
        return true;
    }

    void Pickup(UStaticMeshComponent* Proxy,FName Id,FName Item)
    {
        static const TMap<FName,FName> Models={
            {"BT.Pass","Pass"},{"BT.Files","Dossier"},{"BT.Med","TraumaCase"},
            {"WR.Marker","SurveyBeacon"},{"FA.Blade","Machete"},{"FA.Kit","ProvisionCase"},
            {"FA.Plan","Chart"},{"FA.Fuse","FuseTray"},{"FA.Radio","Receiver"},
            {"FA.Relay","Relay"},{"FA.Tag","IdentityTag"},{"FA.Med","TraumaCase"},
            {"PK.Cargo","ColdChain"},{"PK.Clinic","TraumaCase"},{"PK.Safe","Note"},{"PK.Ledger","Ledger"}
        };
        if (const FName* Model=Models.Find(Id)) Attach(Proxy,*Model);
        else if (Id.ToString().StartsWith(TEXT("Drop.")))
        {
            if (Item=="Field dressing") Attach(Proxy,"TraumaCase");
            if (Item=="Headlamp") Attach(Proxy,"Headlamp");
            if (Item=="Water and rations") Attach(Proxy,"ProvisionCase");
        }
    }
}
