// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ZoneHUDWidget.generated.h"

class UTextBlock;

/**
 * 
 */
UCLASS()
class ZONECONTROL_API UZoneHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateScoreDisplay(const int32 NewScore) const;
	
protected:
	virtual void NativeConstruct() override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

private:
	UFUNCTION()
	void OnZoneScoreChanged(int32 NewScore);
	
	void TryBindToPlayerState();

	FTimerHandle InitTimerHandle;
	int32 BindRetries = 0;
};
