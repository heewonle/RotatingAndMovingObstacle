// IObstacleInterface.h (오타 수정 최종본)
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ObstacleInterface.generated.h"

UINTERFACE(MinimalAPI)
class UObstacleInterface : public UInterface
{
	GENERATED_BODY()
};

class ROTATINGANDMOVING_API IObstacleInterface
{
	GENERATED_BODY()

public:
	virtual void OnObstacleBeginOverlap(AActor* OverlapActor) = 0;
	virtual void OnObstacleEndOverlap(AActor* OverlapActor) = 0;
	virtual FName GetObstacleType() const = 0;

	// (과제 기준 유지) 인터페이스 시그니처는 남겨두되,
	// 실제 구현은 BaseObstacle Settings 기반 유틸로 처리 가능
	virtual void Move(float MaxRange, float MoveSpeed, FVector StartLocation) = 0;
	virtual void Rotate() = 0;
};