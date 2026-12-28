#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "StackScene.generated.h"
class UStaticMeshComponent; class UMaterialInterface; class UStaticMesh; class ACameraActor;
UCLASS()
class AStackMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AStackMode();
 virtual void StartPlay() override;
 virtual void Tick(float Dt) override;
 int32 Score=0,Best=0,Combo=0;
 int32 State=0; // menu, play, pause, loss, win
 float Time=0, Feedback=0;
 bool bSound=true,bCalm=false;
 FString Message;
 void BeginRound(); void Drop(); void Pause(); void Options(); void Tone(float Hz,float Seconds=.12f);
private:
 UPROPERTY() UStaticMesh* Cube=nullptr;
 UPROPERTY() UMaterialInterface* Paint=nullptr;
 UPROPERTY() ACameraActor* Camera=nullptr;
 UPROPERTY() AActor* Root=nullptr;
 UPROPERTY() TArray<UStaticMeshComponent*> Pieces;
 UPROPERTY() UStaticMeshComponent* Current=nullptr;
 UPROPERTY() UStaticMeshComponent* Guide=nullptr;
 struct Falling { UStaticMeshComponent* Mesh; FVector Velocity; float Age; };
 TArray<Falling> Waste;
 FVector2D Center=FVector2D::ZeroVector, Size=FVector2D(210,210);
 float Position=0,Direction=1,Elapsed=0;
 int32 Axis=0;
 bool AutoTest=false; int AutoStage=0;
 float AutoClock=0;
 FLinearColor Color(int32 N) const;
 UStaticMeshComponent* Box(FVector Pos,FVector Dim,FLinearColor C,bool Shadow=true);
 void SpawnNext(); void Pose(); void Finish(bool Win); void Clear(); void CameraTick(float Dt); void Save();
};
UCLASS()
class AStackHUD : public AHUD {
 GENERATED_BODY()
public: virtual void DrawHUD() override;
};