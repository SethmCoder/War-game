#include "ExpeditionGameMode.h"
#include "Camera/CameraActor.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "Channels/MovieSceneDoubleChannel.h"
#include "Sections/MovieScene3DTransformSection.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Engine/World.h"

// The pad is relative to the runtime player start. Bind the live camera rather
// than baking an editor-world reference into the campaign.
void AExpeditionGameMode::PlayExtractionTrack(FVector Focus)
{
    auto* Film=NewObject<ULevelSequence>(this,NAME_None,RF_Transient);
    Film->Initialize();
    auto* Timeline=Film->GetMovieScene();
    if (!Timeline || !ShotCamera) return;
    const auto Frames=Timeline->GetTickResolution();
    const int32 Length=Frames.AsFrameNumber(RaidCombat::Duration(Sequence)).Value;
    if (Length<=0) return;
    Timeline->SetPlaybackRange(FFrameNumber(0),Length,false);
    const FGuid Id=Timeline->AddPossessable(TEXT("Extraction camera"),ACameraActor::StaticClass());
    Film->BindPossessableObject(Id,*ShotCamera,GetWorld());
    auto* Track=Timeline->AddTrack<UMovieScene3DTransformTrack>(Id);
    if (!Track) return;
    auto* Section=Cast<UMovieScene3DTransformSection>(Track->CreateNewSection());
    if (!Section) return;
    Section->SetRange(TRange<FFrameNumber>::All());
    Track->AddSection(*Section);
    const auto Channels=Section->GetChannelProxy().GetChannels<FMovieSceneDoubleChannel>();
    if (Channels.Num()<9) return;
    auto Key=[&](int32 Frame,FVector Position)
    {
        const auto Aim=(Focus-Position).Rotation();
        const double Values[]={Position.X,Position.Y,Position.Z,0.,Aim.Pitch,Aim.Yaw,1.,1.,1.};
        for (int32 i=0;i<9;++i) Channels[i]->AddLinearKey(FFrameNumber(Frame),Values[i]);
    };
    if (Sequence==RaidCombat::Scene::Sailing)
    {
        Key(0,Focus+FVector(-1980,640,315));
        Key(Length/2,Focus+FVector(-1150,555,226));
        Key(Length,Focus+FVector(-480,465,140));
    }
    else
    {
    Key(0,Focus+FVector(-180,134,51));
    Key(Length/3,Focus+FVector(-246,192,92));
    Key(Length*2/3,Focus+FVector(-330,255,186));
    Key(Length,Focus+FVector(-420,278,319));
    }
    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bPauseAtEnd=true;
    ALevelSequenceActor* Actor=nullptr;
    ExtractionPlayer=ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(),Film,Settings,Actor);
    ExtractionActor=Actor;
    if (ExtractionPlayer) ExtractionPlayer->Play();
}

void AExpeditionGameMode::StopExtractionTrack()
{
    if (ExtractionPlayer) ExtractionPlayer->Stop();
    if (IsValid(ExtractionActor)) ExtractionActor->Destroy();
    ExtractionPlayer=nullptr;
    ExtractionActor=nullptr;
}
