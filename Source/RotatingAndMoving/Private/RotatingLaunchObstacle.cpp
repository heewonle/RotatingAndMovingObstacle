#include "RotatingLaunchObstacle.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARotatingLaunchObstacle::ARotatingLaunchObstacle()
{
	PrimaryActorTick.bCanEverTick = true;

	ObstacleType = FName("RotatingLaunch");

	// 이동은 없음(고정)
	MoveSettings.MoveSpeed = 0.f;
	MoveSettings.MaxRange = 0.f;

	// 회전만 사용
	RotationSettings.bEnableRotation = true;
	RotationSettings.RotationSpeedPerSecond = FRotator(0.f, 120.f, 0.f);
	RotationSettings.MaxRotationAngle = 0.f;

	// 메시(선택)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(
		TEXT("/Game/Resources/Megascans/3D/Old_Wooden_Log_wcokfh1/Medium/wcokfh1_tier_2/StaticMeshes/SM_wcokfh1_tier_3.SM_wcokfh1_tier_3")
	);
	if (MeshAsset.Succeeded() && StaticMeshComp)
	{
		StaticMeshComp->SetStaticMesh(MeshAsset.Object);
	}

	// StepTrigger
	StepTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StepTrigger"));
	StepTrigger->SetupAttachment(SceneRoot);
	StepTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	StepTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);
	StepTrigger->SetGenerateOverlapEvents(true);
}

void ARotatingLaunchObstacle::BeginPlay()
{
	Super::BeginPlay();

	if (StepTrigger)
	{
		StepTrigger->SetBoxExtent(StepTriggerExtent);
		StepTrigger->SetRelativeLocation(StepTriggerRelativeLocation);
		StepTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARotatingLaunchObstacle::HandleStepBeginOverlap);
	}

	if (ChangeRotationEvery > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			RotationTimerHandle,
			this,
			&ARotatingLaunchObstacle::RandomizeRotation,
			ChangeRotationEvery,
			true
		);
	}
}

void ARotatingLaunchObstacle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (RotationSettings.bEnableRotation)
	{
		RotateBySettings(DeltaTime);
	}
}

void ARotatingLaunchObstacle::RandomizeRotation()
{
	const float NewSpeed = FMath::RandRange(MinYawSpeed, MaxYawSpeed);
	const float Dir = bRandomizeDirection ? (FMath::RandBool() ? 1.f : -1.f) : 1.f;

	RotationSettings.RotationSpeedPerSecond = FRotator(0.f, NewSpeed * Dir, 0.f);
}

void ARotatingLaunchObstacle::HandleStepBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this) return;
	OnObstacleBeginOverlap(OtherActor); // ✅ 이 클래스 override로 발사 처리
}

void ARotatingLaunchObstacle::OnObstacleBeginOverlap(AActor* OverlapActor)
{
	ACharacter* Character = Cast<ACharacter>(OverlapActor);
	if (!Character) return;

	// “밟기” 판정: 캐릭터가 발판보다 충분히 위
	const float ObstacleZ = GetActorLocation().Z;
	const float CharZ = Character->GetActorLocation().Z;
	if (CharZ < ObstacleZ + MinStepZOffset) return;

	// 쿨타임
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastLaunchTimeSec < LaunchCooldown) return;
	LastLaunchTimeSec = Now;

	// 회전 접선 방향 계산
	const FVector Up = GetActorUpVector();

	FVector Radial = Character->GetActorLocation() - GetActorLocation();
	Radial.Z = 0.f;
	if (Radial.IsNearlyZero())
	{
		Radial = GetActorForwardVector();
	}
	Radial = Radial.GetSafeNormal();

	const float YawSign = (RotationSettings.RotationSpeedPerSecond.Yaw >= 0.f) ? 1.f : -1.f;

	const FVector Tangent = FVector::CrossProduct(Up, Radial).GetSafeNormal() * YawSign;

	const FVector LaunchVelocity = Tangent * LaunchStrength + FVector(0.f, 0.f, LaunchUp);
	Character->LaunchCharacter(LaunchVelocity, true, true);
}
