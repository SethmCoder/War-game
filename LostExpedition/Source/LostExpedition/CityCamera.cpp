#include "ExpeditionGameMode.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionGameInstance.h"
#include "ComplexRules.h"
#include "ExpeditionPickup.h"
#include "CityPlan.h"
#include "CitySite.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

void AExpeditionCharacter::CameraEvidence()
{
    if (UGameplayStatics::IsGamePaused(this)) return;
    auto* Game=GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (!Game || Game->InScene()) return;
    if (!Game->Passage().Linked) { Game->Notify(TEXT("Camera available after cargo review")); return; }
    Lower();
    Viewfinder=!Viewfinder;
}

void AExpeditionGameMode::Photograph()
{
    if (InScene() || (BuiltZone!=SeaRoute::AegisDock && BuiltZone!=SeaRoute::Complex) || !Passage().Linked) return;
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    auto* Client=GetWorld()->GetGameViewport();
    if (!PC || !PC->GetPawn() || !Client || !Client->Viewport) return;
    FVector Eye;
    FRotator Look;
    PC->GetPlayerViewPoint(Eye,Look);
    FHitResult Hit;
    FCollisionQueryParams Query(NAME_None,false,PC->GetPawn());
    GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Look.Vector()*2400,ECC_Visibility,Query);
    if (BuiltZone==SeaRoute::Complex)
    {
        if (ComplexSites.IsValidIndex(Underworks::Photograph) && Hit.GetActor()==ComplexSites[Underworks::Photograph])
            UseComplex(Underworks::Photograph,Cast<AExpeditionCharacter>(PC->GetPawn()));
        else Notify(TEXT("Center the original receiver"));
        return;
    }
    auto* Target=Cast<ACitySite>(Hit.GetActor());
    if (!Target || !CityPoints.Contains(Target) || Aegis::Sites[Target->Index].Type!=Aegis::Optional)
    {
        Notify(TEXT("Frame the evidence in the center of the view"));
        return;
    }
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    const FName Key(UTF8_TO_TCHAR(Aegis::Sites[Target->Index].Name));
    if (R.Archive.Contains(Key)) { Notify(TEXT("Already filed")); return; }
    if (!CaptureField(Key,UTF8_TO_TCHAR(Aegis::Zones[Aegis::Sites[Target->Index].D].Name))) return;
    Checkpoint();
    Notify(TEXT("Photograph filed    /    Field archive"));
}

bool AExpeditionGameMode::CaptureField(FName Key,const FString& Where)
{
    auto* Client=GetWorld()->GetGameViewport();
    if (!Client || !Client->Viewport) return false;
    auto& R=GetGameInstance<UExpeditionGameInstance>()->Records;
    TArray<FColor> Frame;
    const FIntPoint Size=Client->Viewport->GetSizeXY();
    if (Size.X<320 || Size.Y<180 || !Client->Viewport->ReadPixels(Frame) || Frame.Num()!=Size.X*Size.Y)
    {
        Notify(TEXT("Camera capture failed"));
        return false;
    }
    // Store only the center crop, independent of window aspect ratio.
    const double Scale=FMath::Min(Size.X/320.,Size.Y/180.);
    auto& Image=R.Photos.FindOrAdd(Key);
    Image.Pixels.SetNumUninitialized(320*180*4);
    for (int y=0;y<180;++y) for (int x=0;x<320;++x)
    {
        const int i=int(Size.X*.5+(x-159.5)*Scale),j=int(Size.Y*.5+(y-89.5)*Scale);
        FColor Pixel=Frame[j*Size.X+i];
        Pixel.A=255;
        FMemory::Memcpy(Image.Pixels.GetData()+(y*320+x)*4,&Pixel,4);
    }
    R.File(Key,Where);
    return true;
}
