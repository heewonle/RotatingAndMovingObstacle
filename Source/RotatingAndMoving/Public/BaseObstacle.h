// BaseObstacle.h (오타 수정 + Begin/EndOverlap 공통 밀어내기 최종본)
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ObstacleInterface.h"
#include "ObstacleSettings.h"
#include "BaseObstacle.generated.h"

UCLASS()
class ROTATINGANDMOVING_API ABaseObstacle : public AActor, public IObstacleInterface
{
	GENERATED_BODY()

public:
	ABaseObstacle();

	virtual void Tick(float DeltaTime) override;

	// SpawnVolume에서 경계 주입
	void SetSpawnBounds(const FBox& InBounds);
	FObstacleMoveSettings& GetMoveSettings() { return MoveSettings; }
	FObstacleRotationSettings& GetRotationSettings() { return RotationSettings; }

	const FObstacleMoveSettings& GetMoveSettings() const { return MoveSettings; }
	const FObstacleRotationSettings& GetRotationSettings() const { return RotationSettings; }
	bool ClampToBounds();
protected:
	virtual void BeginPlay() override;

	// ===== Components =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StaticMeshComp;

	// ===== Meta =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	FName ObstacleType;

	// ===== Settings 묶음 =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ShowOnlyInnerProperties))
	FObstacleMoveSettings MoveSettings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation", meta = (ShowOnlyInnerProperties))
	FObstacleRotationSettings RotationSettings;

	// ===== Bounds =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bounds")
	bool bUseSpawnBounds = false;

	FBox SpawnBounds;

	// ===== Push (공통 반응) =====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Push")
	float PushStrength = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Push")
	float PushUpStrength = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Push")
	bool bUseObstacleToPlayerDir = true;

	// 겹친 상태에서 연속 발사 방지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Push")
	float PushCooldown = 0.2f;

	// EndOverlap 때 쿨타임 기록 제거(다시 들어오면 즉시 밀림)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Push")
	bool bClearCooldownOnEndOverlap = true;

	// ===== Interface Implement =====
	virtual void OnObstacleBeginOverlap(AActor* OverlapActor) override;
	virtual void OnObstacleEndOverlap(AActor* OverlapActor) override;
	virtual FName GetObstacleType() const override;

	virtual void Move(float MaxRange, float MoveSpeed, FVector StartLocation) override;
	virtual void Rotate() override;

	// ===== Internal Utils =====
	void MoveBySettings(float DeltaTime);
	void RotateBySettings(float DeltaTime);


	void DestroyObstacle();



private:
	// 겹친 액터들(EndOverlap에서 정리)
	UPROPERTY(Transient)
	TSet<TObjectPtr<AActor>> OverlappingActors;

	// Actor별 마지막 발사 시간
	UPROPERTY(Transient)
	TMap<TObjectPtr<AActor>, float> LastPushTimeByActor;
};
