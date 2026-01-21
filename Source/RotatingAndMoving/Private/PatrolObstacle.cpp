#include "PatrolObstacle.h"

#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

APatrolObstacle::APatrolObstacle()
{
	PrimaryActorTick.bCanEverTick = true;

	// 이동/회전 기본값(원하면 SpawnVolume 랜덤이 덮어씀)
	MoveSettings.MoveSpeed = 200.f;
	MoveSettings.MaxRange = 300.f;
	MoveSettings.MoveAxis = FVector::ForwardVector;

	RotationSettings.bEnableRotation = true;
	RotationSettings.RotationSpeedPerSecond = FRotator(0.f, 90.f, 0.f);
	RotationSettings.MaxRotationAngle = 0.f;

	ObstacleType = FName("Patrol");

	// 메시(선택)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
		TEXT("/Game/Resources/Free_Stone_Sphere/free_stone_sphere/StaticMeshes/free_stone_sphere.free_stone_sphere")
	);
	if (MeshAsset.Succeeded() && StaticMeshComp)
	{
		StaticMeshComp->SetStaticMesh(MeshAsset.Object);
	}

	// 오버랩 이벤트 받기
	if (StaticMeshComp)
	{
		StaticMeshComp->SetGenerateOverlapEvents(true);
		StaticMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		StaticMeshComp->SetCollisionResponseToAllChannels(ECR_Overlap);
	}
}

void APatrolObstacle::BeginPlay()
{
	Super::BeginPlay();

	if (StaticMeshComp)
	{
		StaticMeshComp->OnComponentBeginOverlap.AddDynamic(this, &APatrolObstacle::HandleBeginOverlap);
		StaticMeshComp->OnComponentEndOverlap.AddDynamic(this, &APatrolObstacle::HandleEndOverlap);
	}
}

void APatrolObstacle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 과제 요구사항: Tick 기반 이동/회전
	MoveBySettings(DeltaTime);

	if (ClampToBounds())
	{
		MoveSettings.MoveSign *= -1.f;
	}

	if (RotationSettings.bEnableRotation)
	{
		RotateBySettings(DeltaTime);
	}
}

void APatrolObstacle::HandleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this) return;
	OnObstacleBeginOverlap(OtherActor); // Base 공통 밀기
}

void APatrolObstacle::HandleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherActor || OtherActor == this) return;
	OnObstacleEndOverlap(OtherActor); // Base 공통 EndOverlap 정리
}
