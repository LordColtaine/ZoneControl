#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ParkourMovementComponent.generated.h"

class FSavedMove_Parkour : public FSavedMove_Character
{
public:
    typedef FSavedMove_Character Super;
	
    uint8 bSavedIsWallRunning : 1;
	
    virtual void Clear() override;
    virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
    virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
    virtual void PrepMoveFor(ACharacter* C) override;
};

class FNetworkPredictionData_Client_Parkour : public FNetworkPredictionData_Client_Character
{
public:
    typedef FNetworkPredictionData_Client_Character Super;

    FNetworkPredictionData_Client_Parkour(const UCharacterMovementComponent& ClientMovement);
    virtual FSavedMovePtr AllocateNewMove() override;
};

UCLASS()
class ZONECONTROL_API UParkourMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UParkourMovementComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

	bool IsWallRunning() const { return bIsWallRunning; }
	void SetIsWallRunning(bool Value) { bIsWallRunning = Value; }

private:
	bool bIsWallRunning = false;
	FVector CurrentWallNormal = FVector::Zero();

	float WallRunCurrentTime = 0.0f;
	float WallRunMaxTime = 2.25f;
	float WallRunCooldown = 0.0f; 

	bool TryTriggerWallRun();
	void UpdateWallRun(float DeltaTime);
	void StartWallRun(const FHitResult& WallHit);
	void StopWallRun();
};