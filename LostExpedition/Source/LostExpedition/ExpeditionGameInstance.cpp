#include "ExpeditionGameMode.h"
#include "WorkRules.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CityPlan.h"
#include "FieldCare.h"
#include "ExpeditionGameInstance.h"
#include "ComplexRules.h"
#include "ExpeditionCharacter.h"
#include "ExpeditionSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "ExpeditionPickup.h"

#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "SaveRules.h"
#include "CampaignBridge.h"
#include "LocalAtlas.h"
#include "FieldOps.h"

namespace
{
    FString SlotName(int32 Slot,int32 Copy,int32 Generation=ExpeditionDisk::Current)
    {
        return FString::Printf(TEXT("JointOperationEdition_%s%d%s"),Generation<4 ? TEXT("") : Generation==4 ? TEXT("v4_") : TEXT("v5_"),Slot,Copy ? TEXT("_backup") : TEXT(""));
    }

    UExpeditionSaveGame* ReadCopy(int32 Slot,int32 Copy,int32 Generation=ExpeditionDisk::Current)
    {
        const FString Name = SlotName(Slot,Copy,Generation);
        if (!UGameplayStatics::DoesSaveGameExist(Name,0)) return nullptr;
        auto* S = Cast<UExpeditionSaveGame>(UGameplayStatics::LoadGameFromSlot(Name,0));
        if (!S || !ExpeditionDisk::Valid(S->Version,S->Health,S->Stamina,S->Magazine,S->Reserve)
            || S->Written<0 || S->Written==MAX_int64 || !S->PlayerTransform.IsValid() || S->View.ContainsNaN()
            || !FMath::IsFinite(S->ArmLength)) return nullptr;
        if (FMath::Max(S->Version,3)!=Generation) return nullptr;
        if (S->Version<4) S->CampaignEvents.Reset();
        auto& R=S->Records;
        if (S->Version<5)
        {
            R=FFieldRecords{};
            for (const auto& Source:FieldOps::Sources)
            {
                const FName Key(UTF8_TO_TCHAR(Source.Item));
                if (S->Inventory.Contains(Key) || S->CollectedPickups.Contains(FName(UTF8_TO_TCHAR(Source.Id))) ||
                    S->CampaignEvents.Contains(FString(UTF8_TO_TCHAR(Source.Id)))) R.Archive.AddUnique(Key);
            }
        }
        if(!ExpeditionWork::Wallet(R.MarketBalance))return nullptr;
        for(const auto& Pair:R.Recollections) if(Pair.Value<1||Pair.Value>5) return nullptr;
        for(const auto& Pair:R.Responses) if(Pair.Value<1||Pair.Value>2||!R.Recollections.Contains(Pair.Key)) return nullptr;
        R.RemoveRetiredCard();
        if (R.PassagePose.ContainsNaN() || !FMath::IsFinite(R.PassageSpeed) || R.PassageSpeed<0 || R.PassageSpeed>951) return nullptr;
        if (R.Helming && (!S->CompletedObjectives.Contains("BW.Released") || !S->CompletedObjectives.Contains("BW.Arrived")
            || S->CompletedObjectives.Contains("BW.Departed") || R.PassagePose.X<6710 || R.PassagePose.X>15800 ||
            FMath::Abs(R.PassagePose.Y)>4800 || FMath::Abs(R.PassagePose.Z)>55)) return nullptr;
        S->Inventory.Remove("Lift card");
        if (!Care::Valid(R) || R.Quick.Num()>6) return nullptr;
        for (const auto& Q:R.Quick) if (Q.Key<0 || Q.Key>=6) return nullptr;
        for (const auto& Mark:R.Marks) if (Mark.Value.ContainsNaN()) return nullptr;
        for (FName Id:R.Reviewed) if (!R.Archive.Contains(Id)) return nullptr;
        if (R.Photos.Num()>(S->CompletedObjectives.Contains("HC.Photo") ? 4 : 3)) return nullptr;
        for (const auto& Photo:R.Photos)
            if (!Photo.Value.Valid() || !R.Archive.Contains(Photo.Key)) return nullptr;
        if (R.Dropped.Num()!=R.DropPositions.Num()) return nullptr;
        for (const auto& Drop:R.Dropped)
            if (!Drop.Key.ToString().StartsWith(TEXT("Drop.")) || !FieldOps::Droppable(TCHAR_TO_UTF8(*Drop.Value.ToString())) ||
                !R.DropPositions.Contains(Drop.Key) || R.DropPositions.FindRef(Drop.Key).ContainsNaN()) return nullptr;
        for (const auto& Quality:R.Condition) if (Quality.Value<0 || Quality.Value>100) return nullptr;
        for (FName Key:R.Analyzed) if (!R.Archive.Contains(Key)) return nullptr;
        for (FName Key:R.Pins) if (!R.Analyzed.Contains(Key)) return nullptr;
        for (const auto& Pair:R.Links)
        {
            FString A,B;
            if (!Pair.Key.Split(TEXT("|"),&A,&B) || !FieldOps::CanLink(R.Pins.Contains(FName(*A)),
                R.Pins.Contains(FName(*B)),A==B,Pair.Value) || R.Notes.FindRef(Pair.Key).Len()>160) return nullptr;
        }
        for (const auto* Bag:{&S->Inventory,&R.Fort,&R.Vessel})
            for (const auto& Stack:*Bag) if (Stack.Value<=0 || Stack.Value>10000) return nullptr;
        for (FName Key:R.Archive)
            if (int64(S->Inventory.FindRef(Key))+R.Fort.FindRef(Key)+R.Vessel.FindRef(Key)>1) return nullptr;
        const bool Chapter=!S->CampaignEvents.IsEmpty() && S->CampaignEvents[0]==TEXT("Chapter.DeadCalm");
        if (Chapter!=(Slot>=2)) return nullptr;
        Aegis::Trail Check;
        if (!CampaignBridge::Replay(Check,S->CampaignEvents,S->CollectedPickups,S->CompletedObjectives)) return nullptr;
        if (S->CompletedObjectives.Contains("HC.Arrived") &&
            (!Check.Has("Depart") || !Underworks::Read(S->CompletedObjectives).Valid())) return nullptr;
        if(S->CompletedObjectives.Contains("JO.Start") && (!S->CompletedObjectives.Contains("DB.Arrived") || !Narrows::Read(S->CompletedObjectives).Valid())) return nullptr;
        if (S->CompletedObjectives.Contains("DB.Arrived") &&
            (!S->CompletedObjectives.Contains("HC.Arrived") || !DryLake::Read(S->CompletedObjectives).Valid())) return nullptr;
        if (R.Flight.Aboard && (!Check.Has("Ground") || Check.Has("ClosePort"))) return nullptr;
        // Legacy records keep their original version for camera restoration.
        // Never rewrite a slot during migration or while searching for Continue.
        if (ExpeditionDisk::NeedsFieldDefaults(S->Version))
        {
            S->Explored.Reset();
            S->EquippedGear=NAME_None;
        }
        if (S->Explored.Num()>3*Atlas::AreaSize) return nullptr;
        for (const int32 Cell : S->Explored) if (Cell<0 || Cell>=3*Atlas::AreaSize) return nullptr;
        if (!S->EquippedGear.IsNone() && (S->EquippedGear!="Headlamp" || S->Inventory.FindRef(S->EquippedGear)<=0)) return nullptr;
        return S;
    }

    int64 Stamp(const UExpeditionSaveGame* S) { return S ? S->Written : -1; }

    UExpeditionSaveGame* ReadSlot(int32 Slot)
    {
        auto* A = ReadCopy(Slot,0);
        auto* B = ReadCopy(Slot,1);
        auto* Latest=Stamp(B)>Stamp(A) ? B : A;
        for (int32 Generation:{3,4}) for (int32 Copy=0;Copy<2;++Copy)
        {
            auto* Old=ReadCopy(Slot,Copy,Generation);
            if (Stamp(Old)>Stamp(Latest)) Latest=Old;
        }
        return Latest;
    }
}

bool UExpeditionGameInstance::Unsaved(const AExpeditionCharacter* P) const
{
    if (!P || !Baseline) return true;
    return !P->GetActorLocation().Equals(Baseline->PlayerTransform.GetLocation(),10.f)
        || P->Health!=Baseline->Health || P->Stamina!=Baseline->Stamina
        || P->Gun.Loaded!=Baseline->Magazine || P->Gun.Spare!=Baseline->Reserve
        || P->EquippedWeapon!=Baseline->EquippedWeapon || P->EquippedGear!=Baseline->EquippedGear
        || !Records.Same(Baseline->Records)
        || CampaignEvents!=Baseline->CampaignEvents || Explored!=Baseline->Explored
        || !P->Inventory.OrderIndependentCompareEqual(Baseline->Inventory)
        || CompletedObjectives!=Baseline->CompletedObjectives || CollectedPickups!=Baseline->CollectedPickups
        || DiscoveredLocations!=Baseline->DiscoveredLocations;
}

int32 UExpeditionGameInstance::LatestSlot(int32 Base) const
{
    const int32 Index=ExpeditionDisk::Latest(Stamp(ReadSlot(Base)),Stamp(ReadSlot(Base+1)));
    return Index<0 ? -1 : Base+Index;
}
bool UExpeditionGameInstance::HasCampaign(int32 Slot) const { return ReadSlot(Slot)!=nullptr; }
bool UExpeditionGameInstance::SaveCampaign(AExpeditionCharacter* Player, int32 Slot)
{
    if (!IsValid(Player) || Slot<0 || Slot>1) return false;
    const auto* Mode=Player->GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (Mode && (Mode->InAircraft || Mode->DrivingAid)) return false;
    if (CampaignPart()==5 && !Narrows::Read(CompletedObjectives).Valid()) return false;
    if (CampaignPart()>=4 && !DryLake::Read(CompletedObjectives).Valid()) return false;
    if (ChapterOnly()) Slot+=2;
    UExpeditionSaveGame* Save = Cast<UExpeditionSaveGame>(UGameplayStatics::CreateSaveGameObject(UExpeditionSaveGame::StaticClass()));
    if (!Save) return false;
    Aegis::Trail Check;
    if (!CampaignBridge::Replay(Check,CampaignEvents,CollectedPickups,CompletedObjectives)) return false;
    if (CompletedObjectives.Contains("HC.Arrived") &&
        (!Check.Has("Depart") || !Underworks::Read(CompletedObjectives).Valid())) return false;
    Save->SectionTitle=UTF8_TO_TCHAR(History::Sections[StorySection()]);
    Save->CampaignEvents=CampaignEvents;
    Save->Records=Records;
    const int64 Primary=Stamp(ReadCopy(Slot,0)), Backup=Stamp(ReadCopy(Slot,1));
    const int32 Copy=ExpeditionDisk::WriteTarget(Primary,Backup);
    Save->Version=ExpeditionDisk::Current;
    Save->Explored=Explored;
    Save->EquippedGear=Player->EquippedGear;
    const int64 OldStamp=Stamp(ReadSlot(Slot));
    const int64 Previous=FMath::Max(OldStamp,FMath::Max(Primary,Backup));
    if (Previous>=MAX_int64-1) return false;
    Save->Written=FMath::Max(FDateTime::UtcNow().GetTicks(),Previous+1);
    Save->View=Player->GetControlRotation();
    Save->ArmLength=Player->CameraBoom->TargetArmLength;
    Save->PlayerTransform = Player->GetActorTransform();
    // Restore on standing feet even if the save was taken while crouched.
    const float Standing=Player->GetClass()->GetDefaultObject<AExpeditionCharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    Save->PlayerTransform.AddToTranslation(FVector(0,0,Standing-Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
    Save->Health = Player->Health; Save->Stamina = Player->Stamina;
    Save->Magazine = Player->Gun.Loaded;
    Save->Reserve = Player->Gun.Spare;
    Save->Inventory = Player->Inventory; Save->EquippedWeapon = Player->EquippedWeapon;
    Save->CompletedObjectives = CompletedObjectives; Save->DiscoveredLocations = DiscoveredLocations;
    Save->CollectedPickups = CollectedPickups;
    if (!ExpeditionDisk::Valid(Save->Version,Save->Health,Save->Stamina,Save->Magazine,Save->Reserve)) return false;
    if (!UGameplayStatics::SaveGameToSlot(Save,SlotName(Slot,Copy),0)) return false;
    if (Stamp(ReadCopy(Slot,Copy))!=Save->Written) return false;
    Baseline=Save;
    return true;
}
bool UExpeditionGameInstance::LoadCampaign(AExpeditionCharacter* Player, int32 Slot)
{
    if (!IsValid(Player)) return false;
    auto* Save=ReadSlot(Slot);
    if (!Save) return false;
    Aegis::Trail Candidate;
    if (!CampaignBridge::Replay(Candidate,Save->CampaignEvents,Save->CollectedPickups,Save->CompletedObjectives)) return false;
    auto* Game=Player->GetWorld()->GetAuthGameMode<AExpeditionGameMode>();
    if (Save->Records.Flight.Aboard && !Game) return false;
    if (Game && (Game->InAircraft || Game->DrivingAid))
    {
        Game->DrivingAid=Game->InAircraft=false;
        Player->SetActorHiddenInGame(false);
        Player->SetActorEnableCollision(true);
        Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        if (auto* PC=Cast<APlayerController>(Player->GetController())) PC->SetViewTarget(Player);
    }
    CampaignEvents=Save->CampaignEvents;
    Trail=Candidate;
    CompletedObjectives=Save->CompletedObjectives;
    if (Save->Records.Flight.Aboard)
    {
        // SeaOrigin depends on the restored campaign. Never resume at an airborne transform.
        const auto& P=Aegis::ApronReturn;
        Save->PlayerTransform.SetLocation(Game->SeaOrigin()+FVector(P.X,P.Y,P.Z));
        Save->Records.Flight.Aboard=false;
    }
    Records=Save->Records;
    Baseline=Save;
    Player->UnCrouch();
    Player->CameraBoom->TargetArmLength=FMath::Clamp(Save->ArmLength,200.f,600.f);
    Player->SetActorTransform(Save->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
    if (auto* Controller = Player->GetController())
        Controller->SetControlRotation(Save->Version==1 ? Save->PlayerTransform.Rotator() : Save->View);
    Player->Health = FMath::Clamp(Save->Health, 0.f, 100.f); Player->Stamina = FMath::Clamp(Save->Stamina, 0.f, 100.f);
    Player->Inventory = Save->Inventory; Player->EquippedWeapon = Save->EquippedWeapon;
    Player->SetGear(Save->EquippedGear);
    Explored=Save->Explored;
    Player->ResetAction();
    Player->Gun.Loaded = FMath::Clamp(Save->Magazine,0,12);
    Player->Gun.Spare = FMath::Clamp(Save->Reserve,0,36);
    if (Save->Version<5 && !Trail.Mission && Player->EquippedWeapon.IsNone() && !Save->CompletedObjectives.Contains("FA.Awake") && Player->GetWorld()->GetMapName().EndsWith(TEXT("Entry")))
    {
        Player->EquippedWeapon = "Carbine";
        Player->Inventory.Add("Carbine",1);
    }
    DiscoveredLocations = Save->DiscoveredLocations;
    CollectedPickups = Save->CollectedPickups;
    for (TActorIterator<AExpeditionPickup> It(Player->GetWorld()); It; ++It)
        if (!It->PersistentId.IsNone()) It->SetCollected(CollectedPickups.Contains(It->PersistentId));
    OnCampaignChanged.Broadcast();
    return true;
}
