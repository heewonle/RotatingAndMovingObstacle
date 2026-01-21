#include "FallingObstacle.h"

#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AFallingObstacle::AFallingObstacle()
{
	PrimaryActorTick.bCanEverTick = false; // Timer 중심

	ObstacleType = FName("Falling");

	// BaseObstacle 이동/회전 비활성화
	MoveSettings.MoveSpeed = 0.f;
	MoveSettings.MaxRange = 0.f;
	RotationSettings.bEnableRotation = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
		TEXT("/Game/Resources/Megascans/3D/Old_Wooden_Log_wcokfh1/Medium/wcokfh1_tier_2/StaticMeshes/wcokfh1_tier_2.wcokfh1_tier_2")
	);

	if (MeshAsset.Succeeded() && StaticMeshComp)
	{
		StaticMeshComp->SetStaticMesh(MeshAsset.Object);

		// 시작은 고정 → Drop에서 물리 ON
		StaticMeshComp->SetSimulatePhysics(false);
		StaticMeshComp->SetEnableGravity(false);

		StaticMeshComp->SetNotifyRigidBodyCollision(true);
		StaticMeshComp->BodyInstance.bUseCCD = true;

		StaticMeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		StaticMeshComp->SetCollisionResponseToAllChannels(ECR_Block);

		// “튐”을 더 줄이고 싶으면(코드 추가 없이) 에디터에서 PhysMat Restitution 0 권장
	}
}

void AFallingObstacle::BeginPlay()
{
	Super::BeginPlay();

	InitialLocation = GetActorLocation();

	if (SpawnHeightOffset != 0.f)
	{
		SetActorLocation(InitialLocation + FVector(0.f, 0.f, SpawnHeightOffset));
	}

	if (StaticMeshComp)
	{
		StaticMeshComp->OnComponentHit.AddDynamic(this, &AFallingObstacle::HandleMeshHit);
	}

	if (bAutoDrop && DropDelay >= 0.f)
	{
		GetWorldTimerManager().SetTimer(
			DropTimerHandle,
			this,
			&AFallingObstacle::StartDrop,
			DropDelay,
			false
		);
	}
}

void AFallingObstacle::StartDrop()
{
	if (bDropping) return;
	bDropping = true;

	if (!StaticMeshComp) return;

	StaticMeshComp->SetSimulatePhysics(true);
	StaticMeshComp->SetEnableGravity(true);

	// 감쇠(너무 멈추면 낮추고, 너무 미끄러지면 올리기)
	StaticMeshComp->SetLinearDamping(0.05f);
	StaticMeshComp->SetAngularDamping(0.1f);
}

void AFallingObstacle::HandleMeshHit(
	UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse,
	const FHitResult& Hit)
{
	// 첫 착지 순간만
	if (!bDropping || bLanded) return;
	bLanded = true;

	if (!StaticMeshComp) return;

	// 1) 수평 방향(Forward 기반 + 랜덤), Z는 0 강제
	FVector Dir = GetActorForwardVector();
	Dir.Z = 0.f;
	if (Dir.IsNearlyZero()) Dir = FVector::ForwardVector;
	Dir = Dir.GetSafeNormal();

	const float YawJitter = FMath::RandRange(-60.f, 60.f);
	Dir = Dir.RotateAngleAxis(YawJitter, FVector::UpVector).GetSafeNormal();

	// 2) 수평 속도 직접 세팅
	//    - Z=0으로 강제해서 튐 방지
	//    - true: 기존 속도에 덮어씀(예측 가능)
	const FVector NewVel = Dir * RollSpeed; // 이미 수평
	StaticMeshComp->SetPhysicsLinearVelocity(NewVel, true);

	// 3) (선택) 약한 토크로 “구르는 느낌” 보정
	if (RollTorqueInRadians > 0.f)
	{
		const FVector TorqueAxis = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
		StaticMeshComp->AddTorqueInRadians(TorqueAxis * RollTorqueInRadians, NAME_None, true);
	}

	// 4) 착지 후 제거(타이머)
	if (DestroyDelayAfterLanding > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			DestroyTimerHandle,
			this,
			&AFallingObstacle::DestroySelf,
			DestroyDelayAfterLanding,
			false
		);
	}
}

void AFallingObstacle::DestroySelf()
{
	DestroyObstacle();
}
