#pragma once

#include "CoreMinimal.h"
#include "BaseObstacle.h"
#include "FallingObstacle.generated.h"

UCLASS()
class ROTATINGANDMOVING_API AFallingObstacle : public ABaseObstacle
{
	GENERATED_BODY()

public:
	AFallingObstacle();

protected:
	virtual void BeginPlay() override;

private:
	// ===== Drop =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Falling", meta = (AllowPrivateAccess = "true"))
	bool bAutoDrop = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Falling", meta = (AllowPrivateAccess = "true"))
	float DropDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Falling", meta = (AllowPrivateAccess = "true"))
	float SpawnHeightOffset = 800.f;

	// ===== Roll (Velocity 기반) =====
	// 착지 후 수평 속도(굴러가는 느낌의 핵심)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rolling", meta = (AllowPrivateAccess = "true"))
	float RollSpeed = 900.f;

	// 약한 토크(선택): 너무 “미끄러지기만” 하면 약간만 주면 구름 느낌이 살아남
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rolling", meta = (AllowPrivateAccess = "true"))
	float RollTorqueInRadians = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rolling", meta = (AllowPrivateAccess = "true"))
	float DestroyDelayAfterLanding = 2.0f;

	// ===== Runtime =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State", meta = (AllowPrivateAccess = "true"))
	bool bDropping = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State", meta = (AllowPrivateAccess = "true"))
	bool bLanded = false;

	FVector InitialLocation = FVector::ZeroVector;

	FTimerHandle DropTimerHandle;
	FTimerHandle DestroyTimerHandle;

private:
	void StartDrop();
	void DestroySelf();

	UFUNCTION()
	void HandleMeshHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse,
		const FHitResult& Hit);
};
