#pragma once

#include "CoreMinimal.h"
#include "BaseObstacle.h"
#include "RotatingLaunchObstacle.generated.h"

class UBoxComponent;

UCLASS()
class ROTATINGANDMOVING_API ARotatingLaunchObstacle : public ABaseObstacle
{
	GENERATED_BODY()

public:
	ARotatingLaunchObstacle();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ===== Step Trigger =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> StepTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|Trigger")
	FVector StepTriggerExtent = FVector(80.f, 80.f, 40.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|Trigger")
	FVector StepTriggerRelativeLocation = FVector(0.f, 0.f, 40.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|Trigger")
	float MinStepZOffset = 20.f;

	// ===== Launch =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch")
	float LaunchStrength = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch")
	float LaunchUp = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch")
	float LaunchCooldown = 0.5f;

	// ===== Random Rotation (Timer) =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|RandomRotation")
	float ChangeRotationEvery = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|RandomRotation")
	float MinYawSpeed = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|RandomRotation")
	float MaxYawSpeed = 240.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Launch|RandomRotation")
	bool bRandomizeDirection = true;

	FTimerHandle RotationTimerHandle;
	double LastLaunchTimeSec = -1e9;

private:
	UFUNCTION()
	void HandleStepBeginOverlap(
		UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	void RandomizeRotation();

	// ✅ Base 공통 밀기 대신 “발사”를 쓰기 위해 override
	virtual void OnObstacleBeginOverlap(AActor* OverlapActor) override;
};
