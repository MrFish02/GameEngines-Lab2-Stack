#include "StackScene.h"
#include "StackRules.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "UnrealClient.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

AStackMode::AStackMode(){
 PrimaryActorTick.bCanEverTick=true;
 DefaultPawnClass=nullptr; HUDClass=AStackHUD::StaticClass();
 static ConstructorHelpers::FObjectFinder<UStaticMesh> B(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 Cube=B.Object; Paint=M.Object;
}
void AStackMode::StartPlay(){
 Super::StartPlay();
 Root=GetWorld()->SpawnActor<AActor>();
 auto* R=NewObject<USceneComponent>(Root); Root->SetRootComponent(R); R->RegisterComponent();
 auto* L=GetWorld()->SpawnActor<ADirectionalLight>(); L->GetLightComponent()->SetMobility(EComponentMobility::Movable); L->SetActorRotation(FRotator(-52,-43,0)); L->GetLightComponent()->SetIntensity(4);
 auto* L2=GetWorld()->SpawnActor<ADirectionalLight>(); L2->GetLightComponent()->SetMobility(EComponentMobility::Movable); L2->SetActorRotation(FRotator(-33,135,0)); L2->GetLightComponent()->SetIntensity(.85); L2->GetLightComponent()->SetCastShadows(false);
 Camera=GetWorld()->SpawnActor<ACameraActor>(); Camera->GetCameraComponent()->SetFieldOfView(39);
 if(auto* PC=UGameplayStatics::GetPlayerController(this,0)){PC->SetViewTarget(Camera); PC->bShowMouseCursor=false; PC->SetInputMode(FInputModeGameOnly());}
 GConfig->GetInt(TEXT("StackGame"),TEXT("Best"),Best,GGameUserSettingsIni); GConfig->GetBool(TEXT("StackGame"),TEXT("Sound"),bSound,GGameUserSettingsIni); GConfig->GetBool(TEXT("StackGame"),TEXT("Calm"),bCalm,GGameUserSettingsIni);
 BeginRound(); State=0;
 AutoTest=FParse::Param(FCommandLine::Get(),TEXT("StackTest")); if(AutoTest){BeginRound(); bSound=false;}
}
UStaticMeshComponent* AStackMode::Box(FVector Pos,FVector Dim,FLinearColor C,bool Shadow) {
 auto* P=NewObject<UStaticMeshComponent>(Root); Root->AddInstanceComponent(P); P->SetupAttachment(Root->GetRootComponent()); P->SetMobility(EComponentMobility::Movable); P->SetStaticMesh(Cube); P->SetRelativeLocation(Pos); P->SetRelativeScale3D(Dim/100); P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCastShadow(Shadow); P->RegisterComponent();
 auto* M=UMaterialInstanceDynamic::Create(Paint,P); P->SetMaterial(0,M); M->SetVectorParameterValue(TEXT("Color"),C); Pieces.Add(P); return P;
}
FLinearColor AStackMode::Color(int32 N) const {
 const FLinearColor A(.08,.72,.62),B(.20,.46,.91),C(.65,.39,.82),D(.98,.59,.42);
 float T=FMath::Fmod(N*.125f,4.f); int I=FMath::FloorToInt(T); FLinearColor P[]={A,B,C,D,A}; return FMath::Lerp(P[I],P[I+1],T-I);
}
void AStackMode::Clear(){for(auto* P:Pieces)if(IsValid(P))P->DestroyComponent(); Pieces.Reset();Waste.Reset(); Current=nullptr;Guide=nullptr;}
void AStackMode::BeginRound(){
 Clear(); Score=Combo=0; Time=Feedback=0; Center={0,0};Size={210,210};Axis=0;State=1;Message=TEXT("PRESS SPACE");
 Box({0,0,-106},{9000,9000,30},FLinearColor(.028,.045,.075),false);
 Box({0,0,-64},{350,350,54},FLinearColor(.065,.105,.17));
 Box({0,0,-33},{270,270,24},FLinearColor(.13,.21,.30));
 Box({0,0,0},{210,210,41},Color(0));
 SpawnNext(); if(Camera)CameraTick(100);
}
void AStackMode::SpawnNext(){
 Axis=Score%2; Direction=(Score%4<2)?1:-1; Position=-Direction*252; Elapsed=0;
 Current=Box({0,0,42.0*(Score+1)},{Size.X,Size.Y,41},Color(Score+1)); Pose();
 // Delicate target marker underneath the moving block. Thin colored line, never occludes the block.
 Guide=Box({Center.X,Center.Y,42.0*Score+22},{Size.X*.93,Size.Y*.93,1.3},FLinearColor(.87,.94,.98),false);
}
void AStackMode::Pose(){if(Current)Current->SetRelativeLocation({Center.X+(Axis==0?Position:0),Center.Y+(Axis==1?Position:0),42.0*(Score+1)});}
void AStackMode::Drop(){
 if(State!=1 || !Current)return;
 auto Result=Cut(Center[Axis],Center[Axis]+Position,Size[Axis],7.35);
 FVector P=Current->GetRelativeLocation(),D(Size.X,Size.Y,41);
 if(Guide){Pieces.Remove(Guide);Guide->DestroyComponent();Guide=nullptr;}
 if(Result.miss){Waste.Add({Current,{Axis==0?Direction*100.0:0,Axis==1?Direction*100.0:0,-20},0});Current=nullptr;Finish(false);return;}
 if(Result.wasteWidth>0){FVector W=P, WD=D; W[Axis]=Result.wasteCenter;WD[Axis]=Result.wasteWidth;
 auto* Chip=Box(W,WD,Color(Score+1));Waste.Add({Chip,{Axis==0?FMath::Sign(Position)*55:0,Axis==1?FMath::Sign(Position)*55:0,-35},0});}
 Center[Axis]=Result.center;Size[Axis]=Result.width; P[Axis]=Result.center; D[Axis]=Result.width;Current->SetRelativeLocation(P);Current->SetRelativeScale3D(D/100);Current=nullptr;Score++;
 Combo=Result.perfect?Combo+1:0;Feedback=0.9f;Message=Result.perfect?TEXT("PERFECT"):TEXT("GOOD");
 Tone(Result.perfect?750+FMath::Min(Combo,8)*45:440);
 if(Score>=30){Finish(true);return;} SpawnNext();
}
void AStackMode::Save(){GConfig->SetInt(TEXT("StackGame"),TEXT("Best"),Best,GGameUserSettingsIni);GConfig->SetBool(TEXT("StackGame"),TEXT("Sound"),bSound,GGameUserSettingsIni);GConfig->SetBool(TEXT("StackGame"),TEXT("Calm"),bCalm,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
void AStackMode::Finish(bool Win){State=Win?4:3;Message=Win?TEXT("TOWER COMPLETE"):TEXT("TRY AGAIN");Best=FMath::Max(Best,Score);if(!AutoTest)Save();Tone(Win?880:160,.23);}
void AStackMode::Pause(){if(State==1)State=2;else if(State==2)State=1;}
void AStackMode::Options(){bSound=!bSound;Save();}
void AStackMode::Tone(float Hz,float Seconds){if(!bSound)return; constexpr int Rate=22050; int N=int(Rate*Seconds);TArray<int16> S;S.SetNumUninitialized(N);
 for(int I=0;I<N;++I){float T=float(I)/N; S[I]=int16(5000*FMath::Sin(2*PI*Hz*I/Rate)*FMath::Min(1.f,T*30)*(1-T)*(1-T));}
 auto* W=NewObject<USoundWaveProcedural>();W->SetSampleRate(Rate);W->NumChannels=1;W->Duration=Seconds;W->bLooping=false;W->QueueAudio(reinterpret_cast<const uint8*>(S.GetData()),S.Num()*sizeof(int16));if(auto* AC=UGameplayStatics::SpawnSound2D(this,W,.7))AC->FadeOut(Seconds,0);
}
void AStackMode::CameraTick(float Dt){
 if(!Camera)return; FVector Aim(Center.X*.6,Center.Y*.6,Score*42.0+42);
 FVector Offset(-620,-780,620);
 FVector Target=Aim+Offset; FVector C=bCalm?Target:FMath::VInterpTo(Camera->GetActorLocation(),Target,Dt,4);
 Camera->SetActorLocationAndRotation(C,(Aim-C).Rotation());
}
void AStackMode::Tick(float Dt){
 Super::Tick(Dt); auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC)return;
 auto K=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
 if(!AutoTest){
 if(K(EKeys::Escape)){if(State==1||State==2)Pause();else if(State>=3)State=0;else UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);}
 if(K(EKeys::M))Options(); if(K(EKeys::V)){bCalm=!bCalm;Save();}
 if(K(EKeys::F11)){auto* U=GEngine->GetGameUserSettings();U->SetFullscreenMode(U->GetFullscreenMode()==EWindowMode::Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);U->ApplySettings(false);}
 if(K(EKeys::R))BeginRound();else if(K(EKeys::SpaceBar)||K(EKeys::LeftMouseButton)||K(EKeys::Enter)){if(State==0||State>=3)BeginRound();else if(State==2)Pause();else Drop();}
 }
 if(State==1){
 Time+=Dt; Feedback=FMath::Max(0.f,Feedback-Dt); Elapsed+=Dt;
 float Speed=FMath::Min(346.5f,136.5f+Score*7.f);
 Position+=Direction*Speed*Dt;if(Position>252){Position=504-Position;Direction=-1;}else if(Position<-252){Position=-504-Position;Direction=1;}Pose();
 if(Time>=120)Finish(false);
 }
 if(State!=2)for(int I=Waste.Num()-1;I>=0;--I){auto& W=Waste[I];W.Age+=Dt;W.Velocity.Z-=650*Dt;W.Mesh->AddRelativeLocation(W.Velocity*Dt);W.Mesh->AddRelativeRotation(FRotator(32*Dt,12*Dt,28*Dt));if(W.Age>3){Pieces.Remove(W.Mesh);W.Mesh->DestroyComponent();Waste.RemoveAtSwap(I);}}
 if(State!=2)CameraTick(Dt);
 if(AutoTest){AutoClock+=Dt;
 if(AutoStage==0&&AutoClock>.5){Position=0;Pose();Drop();if(Score!=1||Combo!=1)UE_LOG(LogTemp,Fatal,TEXT("perfect")); AutoStage++;}
 else if(AutoStage==1&&AutoClock>1){Position=40;Pose();Drop();if(Score!=2||Size.Y!=170||Waste.Num()!=1)UE_LOG(LogTemp,Fatal,TEXT("cut"));AutoStage++;}
 else if(AutoStage==2&&AutoClock>1.5){Pause();if(State!=2)UE_LOG(LogTemp,Fatal,TEXT("pause"));Pause();Position=252;Pose();Drop();if(State!=3)UE_LOG(LogTemp,Fatal,TEXT("miss"));AutoStage++;}
 else if(AutoStage==3&&AutoClock>2){BeginRound();for(int I=0;I<30;++I){Position=0;Pose();Drop();}if(State!=4||Score!=30)UE_LOG(LogTemp,Fatal,TEXT("win")); FFileHelper::SaveStringToFile(TEXT("PASS: perfect, cut, falling chip, pause, miss, restart, 30-block win"),*(FPaths::ProjectSavedDir()/TEXT("StackTest.txt"))); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("03-win.png"),true,false); AutoStage++;} else if(AutoStage==4 && AutoClock>4){UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);AutoStage++;}
 }
}
void AStackHUD::DrawHUD(){
 Super::DrawHUD();if(!Canvas||!GEngine)return;auto* A=Cast<AStackMode>(UGameplayStatics::GetGameMode(this));if(!A)return;
 float W=Canvas->ClipX,H=Canvas->ClipY,S=FMath::Min(W/1280.f,H/720.f),X=(W-1280*S)/2,Y=(H-720*S)/2;
 FLinearColor Ink(.018,.034,.055,.92),White(.9,.95,1),Mint(.3,.96,.78),Muted(.60,.74,.85);UFont* F=GEngine->GetMediumFont();
 auto Rect=[&](float x,float y,float w,float h,FLinearColor c){DrawRect(c,X+x*S,Y+y*S,w*S,h*S);};
 auto Txt=[&](FString t,float x,float y,float sz,FLinearColor c,bool centered=false){float tw,th;GetTextSize(t,tw,th,F,sz*S);DrawText(t,c,X+x*S-(centered?tw/2:0),Y+y*S,F,sz*S);};
 Rect(32,26,198,92,Ink); Txt(TEXT("S T A C K"),46,38,.85,Mint);Txt(FString::Printf(TEXT("%02d / 30"),A->Score),46,61,1.6,White);
 Rect(1050,26,198,92,Ink);Txt(TEXT("BEST / TIME"),1066,38,.72,Muted);Txt(FString::Printf(TEXT("%02d   %03ds"),A->Best,FMath::Max(0,FMath::CeilToInt(120-A->Time))),1066,66,1.1,White);
 Rect(32,123,198,4,Ink);Rect(32,123,198*A->Score/30.f,4,Mint);
 if(A->State==1){Rect(380,657,520,36,Ink);Txt(TEXT("SPACE / CLICK  PLACE     ESC  PAUSE     R  RESET"),640,665,.76,Muted,true);
 if(A->Feedback>0)Txt(A->Message,640,130,1.2,Mint,true);return;}
 Rect(0,0,1280,720,FLinearColor(0,0,0,.36));Rect(390,190,500,329,Ink);Rect(390,190,500,4,Mint);
 FString Title=A->State==0?TEXT("STACK"):A->State==2?TEXT("PAUSED"):A->State==4?TEXT("TOWER COMPLETE"):TEXT("STACK OVER");
 Txt(Title,640,226,2.4,White,true);Txt(A->State==0?TEXT("30 blocks. One tap. Find the rhythm."):FString::Printf(TEXT("Blocks %d / 30     Best %d"),A->Score,A->Best),640,297,.95,Muted,true);
 Rect(485,345,310,47,FLinearColor(.08,.35,.32));Txt(A->State==2?TEXT("SPACE  /  RESUME"):TEXT("SPACE  /  PLAY"),640,358,1.1,White,true);
 Txt(TEXT("R restart   M sound   V calm   F11 window"),640,425,.78,Muted,true);
 Txt(TEXT("ESC back / exit"),640,469,.78,Muted,true);
}
