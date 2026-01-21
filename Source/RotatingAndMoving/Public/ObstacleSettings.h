#pragma once 

#include "CoreMinimal.h" 
#include "ObstacleSettings.generated.h" 
USTRUCT(BlueprintType) 
struct ROTATINGANDMOVING_API FObstacleMoveSettings 
{ 
	GENERATED_BODY() 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MoveSpeed = 200.f; 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") 
	float MaxRange = 300.f; 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") 
	FVector MoveAxis = FVector::ForwardVector; // 런타임 상태값 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement") 
	FVector StartLocation = FVector::ZeroVector; 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement") 
	float MoveSign = 1.f; }; 

USTRUCT(BlueprintType) 
struct ROTATINGANDMOVING_API FObstacleRotationSettings { 
	GENERATED_BODY() 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation") 
	bool bEnableRotation = true; // 초당 회전 속도 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation") 
	FRotator RotationSpeedPerSecond = FRotator(0.f, 90.f, 0.f); 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation") 
	float MaxRotationAngle = 0.f; // 런타임 상태값 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rotation") 
	float AccumulatedRotation = 0.f; 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rotation")
	FRotator StartRotation = FRotator::ZeroRotator; 
};