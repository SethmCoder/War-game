#include "ExpeditionInteractable.h"
#include "GameFramework/Actor.h"

FExpeditionPrompt IExpeditionInteractable::GetPrompt_Implementation(AExpeditionCharacter* Player) const
{
    FExpeditionPrompt Result;
    Result.Action=NSLOCTEXT("Expedition","Use","Interact");
    if (const auto* Actor=Cast<AActor>(_getUObject()))
        Result.DisplayName=FText::FromString(Actor->GetHumanReadableName());
    return Result;
}
