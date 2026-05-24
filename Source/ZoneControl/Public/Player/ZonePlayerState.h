// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ZonePlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreChangedSignature, int32, NewScore);

/**
 * 
 */
UCLASS()
class ZONECONTROL_API AZonePlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnScoreChangedSignature OnScoreChanged;

	void IncrementScore() { SetZoneScore(GetZoneScore() + 1); }
	void SetZoneScore(const int32 Value);
	int32 GetZoneScore() const { return ZoneScore; }

private:
	UFUNCTION()
	void OnRep_ZoneScore();
	
	UPROPERTY(ReplicatedUsing = OnRep_ZoneScore)
	int32 ZoneScore = 0;
};
