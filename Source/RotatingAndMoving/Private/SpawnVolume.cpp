#include "SpawnVolume.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "BaseObstacle.h"
#include "FallingObstacle.h"
#include "RotatingLaunchObstacle.h"

ASpawnVolume::ASpawnVolume()
{
    PrimaryActorTick.bCanEverTick = false;

    Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
    SetRootComponent(Scene);

    SpawningBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawningBox"));
    SpawningBox->SetupAttachment(Scene);

    ObstacleDataTable = nullptr;
}

// ====== [추가] 스폰 겹침 방지 파라미터(헤더로 빼도 됨) ======
static constexpr int32  kSpawnTryCount = 25;      // 랜덤 위치 시도 횟수
static constexpr float  kMinSpawnDist = 180.f;   // 최소 간격(장애물 크기에 맞춰 튜닝)
static constexpr float  kZLiftOnFail = 30.f;    // 실패 시 살짝 띄워서 겹침 감소(옵션)

// 기존 스폰된 액터들과 거리 체크
static bool IsFarFromExisting(UWorld* World, const FVector& Candidate, float MinDist)
{
    if (!World) return false;

    const float MinDistSq = MinDist * MinDist;

    for (TActorIterator<ABaseObstacle> It(World); It; ++It)
    {
        const ABaseObstacle* Existing = *It;
        if (!IsValid(Existing)) continue;

        const float DistSq = FVector::DistSquared(Existing->GetActorLocation(), Candidate);
        if (DistSq < MinDistSq)
        {
            return false;
        }
    }

    return true;
}

// [추가] 겹치지 않는 랜덤 스폰 위치 찾기
FVector ASpawnVolume::GetNonOverlappingPointInVolume() const
{
    if (!GetWorld() || !SpawningBox) return GetActorLocation();

    FVector Best = GetRandomPointInVolume();

    for (int32 Try = 0; Try < kSpawnTryCount; ++Try)
    {
        const FVector Candidate = GetRandomPointInVolume();
        Best = Candidate;

        if (IsFarFromExisting(GetWorld(), Candidate, kMinSpawnDist))
        {
            return Candidate;
        }
    }

    // 못 찾으면 마지막 후보를 약간 띄워서 겹침을 줄이는 안전망(원치 않으면 제거)
    Best.Z += kZLiftOnFail;
    return Best;
}

void ASpawnVolume::BeginPlay()
{
    Super::BeginPlay();

    for (int32 i = 0; i < 10; ++i)
    {
        SpawnRandomObstacle();
    }

    if (bLoopSpawn && SpawnInterval > 0.f && GetWorld())
    {
        GetWorld()->GetTimerManager().SetTimer(
            LoopSpawnTimerHandle,
            this,
            &ASpawnVolume::SpawnRandomObstacle,
            SpawnInterval,
            true
        );
    }
}

void ASpawnVolume::SpawnRandomObstacle()
{
    if (!GetWorld() || !ObstacleDataTable) return;

    if (FObstacleSpawnRow* SelectedRow = GetRandomObstacle())
    {
        if (UClass* ActualClass = SelectedRow->ObstacleClass.Get())
        {
            SpawnObstacle(ActualClass);
        }
    }
}

FVector ASpawnVolume::GetRandomPointInVolume() const
{
    if (!SpawningBox) return GetActorLocation();

    const FVector Extent = SpawningBox->GetScaledBoxExtent();
    const FVector Origin = SpawningBox->GetComponentLocation();

    return Origin + FVector(
        FMath::FRandRange(-Extent.X, Extent.X),
        FMath::FRandRange(-Extent.Y, Extent.Y),
        FMath::FRandRange(-Extent.Z, Extent.Z)
    );
}

FObstacleSpawnRow* ASpawnVolume::GetRandomObstacle() const
{
    if (!ObstacleDataTable) return nullptr;

    TArray<FObstacleSpawnRow*> AllRows;
    static const FString ContextString(TEXT("ObstacleSpawnContext"));
    ObstacleDataTable->GetAllRows(ContextString, AllRows);

    if (AllRows.IsEmpty()) return nullptr;

    float TotalChance = 0.f;
    for (const FObstacleSpawnRow* Row : AllRows)
    {
        if (Row) TotalChance += Row->SpawnChance;
    }
    if (TotalChance <= 0.f) return nullptr;

    const float RandValue = FMath::FRandRange(0.f, TotalChance);
    float Acc = 0.f;

    for (FObstacleSpawnRow* Row : AllRows)
    {
        if (!Row) continue;
        Acc += Row->SpawnChance;

        if (RandValue <= Acc)
        {
            return Row;
        }
    }
    return AllRows.Last();
}

// ===== 랜덤 속성 부여 + "최소 1개 동작 유효 보장" =====
static void ApplyRandomSettingsToObstacle(ABaseObstacle* Ob)
{
    if (!Ob) return;

    auto& Move = Ob->GetMoveSettings();
    auto& Rot = Ob->GetRotationSettings();

    // 타입별 랜덤 제외
    if (Ob->IsA<AFallingObstacle>())
    {
        Move.MoveSpeed = 0.f;
        Move.MaxRange = 0.f;

        Rot.bEnableRotation = false;
        Rot.RotationSpeedPerSecond = FRotator::ZeroRotator;
        Rot.MaxRotationAngle = 0.f;
        return;
    }

    if (Ob->IsA<ARotatingLaunchObstacle>())
    {
        Move.MoveSpeed = 0.f;
        Move.MaxRange = 0.f;

        Rot.bEnableRotation = true;
        // Launch 타입은 자체에서 RotationSpeed 튜닝하도록 둠
        return;
    }

    // 랜덤
    bool bEnableMove = FMath::RandBool();
    bool bEnableRotate = FMath::RandBool();

    // “둘 다 OFF” 방지
    if (!bEnableMove && !bEnableRotate)
    {
        bEnableRotate = true;
    }

    // Move
    if (bEnableMove)
    {
        Move.MoveSpeed = FMath::RandRange(150.f, 450.f);
        Move.MaxRange = FMath::RandRange(150.f, 600.f);
        Move.MoveAxis = FMath::RandBool() ? FVector::ForwardVector : FVector::RightVector;
        Move.MoveSign = FMath::RandBool() ? 1.f : -1.f;
    }
    else
    {
        Move.MoveSpeed = 0.f;
        Move.MaxRange = 0.f;
    }

    // Rotate
    Rot.bEnableRotation = bEnableRotate;

    if (bEnableRotate)
    {
        const float YawSpeed = FMath::RandRange(60.f, 240.f) * (FMath::RandBool() ? 1.f : -1.f);
        Rot.RotationSpeedPerSecond = FRotator(0.f, YawSpeed, 0.f);
        Rot.MaxRotationAngle = FMath::RandBool() ? 0.f : FMath::RandRange(45.f, 180.f);
    }
    else
    {
        Rot.RotationSpeedPerSecond = FRotator::ZeroRotator;
        Rot.MaxRotationAngle = 0.f;
    }

    // ===== ✅ 최종 검증: "유효한 움직임" 최소 1개 보장 =====
    const bool bMoveValid = (Move.MoveSpeed > 0.f && Move.MaxRange > 0.f);
    const bool bRotateValid = (Rot.bEnableRotation && !Rot.RotationSpeedPerSecond.IsNearlyZero());

    if (!bMoveValid && !bRotateValid)
    {
        // 여기까지 왔는데 둘 다 사실상 정지면, 회전 강제
        Rot.bEnableRotation = true;
        const float ForcedYaw = FMath::RandRange(90.f, 180.f) * (FMath::RandBool() ? 1.f : -1.f);
        Rot.RotationSpeedPerSecond = FRotator(0.f, ForcedYaw, 0.f);
        Rot.MaxRotationAngle = 0.f;
    }
}

void ASpawnVolume::SpawnObstacle(TSubclassOf<AActor> ObstacleClass)
{
    if (!ObstacleClass || !GetWorld() || !SpawningBox) return;

    // ✅ 겹침 방지 위치 선택
    const FVector SpawnLoc = GetNonOverlappingPointInVolume();

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    AActor* Spawned = GetWorld()->SpawnActor<AActor>(
        ObstacleClass,
        SpawnLoc,
        FRotator::ZeroRotator,
        Params
    );

    ABaseObstacle* Ob = Cast<ABaseObstacle>(Spawned);
    if (!Ob) return;

    // SpawnBounds 주입
    const FVector Origin = SpawningBox->GetComponentLocation();
    const FVector Extent = SpawningBox->GetScaledBoxExtent();
    const FBox Bounds(Origin - Extent, Origin + Extent);
    Ob->SetSpawnBounds(Bounds);

    // 랜덤 설정 + “유효 동작” 보장
    ApplyRandomSettingsToObstacle(Ob);
    //스폰 직후 경계 밖이면 박스 안으로 한 번 당겨주기
    if (!Ob->IsA<AFallingObstacle>())
    {
        Ob->ClampToBounds();
    }
}