// BaseObstacle.cpp (오타 수정 + 공통 밀어내기 + EndOverlap 정리 최종본)
#include "BaseObstacle.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

ABaseObstacle::ABaseObstacle()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	StaticMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComp->SetupAttachment(SceneRoot);

	// 기본 오버랩 설정(자식에서 바꿔도 됨)
	if (StaticMeshComp)
	{
		StaticMeshComp->SetGenerateOverlapEvents(true);
		StaticMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		StaticMeshComp->SetCollisionResponseToAllChannels(ECR_Overlap);
	}
}

void ABaseObstacle::BeginPlay()
{
	Super::BeginPlay();

	MoveSettings.StartLocation = GetActorLocation();
	RotationSettings.StartRotation = GetActorRotation();
}

void ABaseObstacle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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

void ABaseObstacle::SetSpawnBounds(const FBox& InBounds)
{
	SpawnBounds = InBounds;
	bUseSpawnBounds = true;
}

bool ABaseObstacle::ClampToBounds()
{
	if (!bUseSpawnBounds) return false;

	const FVector Loc = GetActorLocation();
	const FVector Clamped = SpawnBounds.GetClosestPointTo(Loc);

	const bool bOut = !Loc.Equals(Clamped, 0.1f);
	if (bOut)
	{
		SetActorLocation(Clamped);
	}
	return bOut;
}

void ABaseObstacle::OnObstacleBeginOverlap(AActor* OverlapActor)
{
	if (!OverlapActor || OverlapActor == this) return;

	OverlappingActors.Add(OverlapActor);

	ACharacter* Character = Cast<ACharacter>(OverlapActor);
	if (!Character) return;

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (const float* Last = LastPushTimeByActor.Find(OverlapActor))
	{
		if ((Now - *Last) < PushCooldown)
		{
			return;
		}
	}
	LastPushTimeByActor.Add(OverlapActor, Now);

	FVector PushDir;

	if (bUseObstacleToPlayerDir)
	{
		PushDir = Character->GetActorLocation() - GetActorLocation();
	}
	else
	{
		PushDir = MoveSettings.MoveAxis.GetSafeNormal() * MoveSettings.MoveSign;
	}

	PushDir.Z = 0.f;
	PushDir = PushDir.GetSafeNormal();

	const FVector LaunchVel =
		PushDir * PushStrength + FVector(0.f, 0.f, PushUpStrength);

	Character->LaunchCharacter(LaunchVel, true, true);
}

void ABaseObstacle::OnObstacleEndOverlap(AActor* OverlapActor)
{
	if (!OverlapActor || OverlapActor == this) return;

	OverlappingActors.Remove(OverlapActor);

	if (bClearCooldownOnEndOverlap)
	{
		LastPushTimeByActor.Remove(OverlapActor);
	}
}

FName ABaseObstacle::GetObstacleType() const
{
	return ObstacleType;
}

// ===== 인터페이스 시그니처 유지(호환용) =====
void ABaseObstacle::Move(float MaxRange, float MoveSpeed, FVector StartLocation)
{
	// 필요하면 “옛 시그니처”로도 호출되게 연결 가능
	// 하지만 실제 Tick은 MoveBySettings 사용 권장
}

void ABaseObstacle::Rotate()
{
	// 필요하면 “옛 시그니처”로도 호출되게 연결 가능
	// 하지만 실제 Tick은 RotateBySettings 사용 권장
}

// ===== Settings 기반 유틸 =====
void ABaseObstacle::MoveBySettings(float DeltaTime)
{
	if (MoveSettings.MoveSpeed <= 0.f || MoveSettings.MaxRange <= 0.f) return;

	const FVector CurrentLocation = GetActorLocation();
	const float Distance = FVector::Dist(CurrentLocation, MoveSettings.StartLocation);

	if (Distance >= MoveSettings.MaxRange)
	{
		MoveSettings.MoveSign *= -1.f;
	}

	const FVector Axis = MoveSettings.MoveAxis.GetSafeNormal();
	AddActorWorldOffset(Axis * MoveSettings.MoveSign * MoveSettings.MoveSpeed * DeltaTime, true);
}

void ABaseObstacle::RotateBySettings(float DeltaTime)
{
	if (!RotationSettings.bEnableRotation) return;

	const FRotator DeltaRot = RotationSettings.RotationSpeedPerSecond * DeltaTime;

	// 제한 회전(왕복) 옵션이 있으면 누적값으로 제어
	if (RotationSettings.MaxRotationAngle > 0.f)
	{
		RotationSettings.AccumulatedRotation += DeltaRot.Yaw;

		if (FMath::Abs(RotationSettings.AccumulatedRotation) >= RotationSettings.MaxRotationAngle)
		{
			RotationSettings.RotationSpeedPerSecond.Yaw *= -1.f;
			RotationSettings.AccumulatedRotation =
				FMath::Clamp(RotationSettings.AccumulatedRotation,
					-RotationSettings.MaxRotationAngle,
					RotationSettings.MaxRotationAngle);
		}
	}

	AddActorLocalRotation(DeltaRot);
}

void ABaseObstacle::DestroyObstacle()
{
	Destroy();
}
