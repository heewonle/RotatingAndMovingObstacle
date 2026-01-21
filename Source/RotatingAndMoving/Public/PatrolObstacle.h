#pragma once

#include "CoreMinimal.h"
#include "BaseObstacle.h"
#include "PatrolObstacle.generated.h"

UCLASS()
class ROTATINGANDMOVING_API APatrolObstacle : public ABaseObstacle
{
	GENERATED_BODY()

public:
	APatrolObstacle();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	// 엔진 델리게이트 → BaseObstacle의 공통 함수로 위임
	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(
		UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
