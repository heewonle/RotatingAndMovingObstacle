#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"          // UDataTable, FTableRowBase
#include "ObstacleSpawnRow.h"
#include "SpawnVolume.generated.h"


class UBoxComponent;

UCLASS()
class ROTATINGANDMOVING_API ASpawnVolume : public AActor
{
	GENERATED_BODY()

public:
	ASpawnVolume();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// ✅ 겹치지 않는 위치 계산
	FVector GetNonOverlappingPointInVolume() const;

	// ✅ 데이터테이블에서 랜덤 행 선택(가중치)
	FObstacleSpawnRow* GetRandomObstacle() const;

	// ✅ 루프 스폰에서 호출
	void SpawnRandomObstacle();

	// ✅ 실제 스폰 구현 (cpp에서 쓰는 시그니처)
	void SpawnObstacle(TSubclassOf<AActor> ObstacleClass);

protected:
	// ===== Components =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawning")
	USceneComponent* Scene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawning")
	UBoxComponent* SpawningBox;

	// ===== Data =====
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning")
	UDataTable* ObstacleDataTable;

	// ===== Loop Spawn =====
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning|Loop")
	bool bLoopSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawning|Loop", meta = (ClampMin = "0.01"))
	float SpawnInterval = 1.0f;

	FTimerHandle LoopSpawnTimerHandle;

public:
	// ✅ 박스 내부 임의 좌표
	UFUNCTION(BlueprintCallable, Category = "Spawning")
	FVector GetRandomPointInVolume() const;

};
