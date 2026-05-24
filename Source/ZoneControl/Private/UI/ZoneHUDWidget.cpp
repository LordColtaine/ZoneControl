// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ZoneHUDWidget.h"

#include "Components/TextBlock.h"
#include "Player/ZonePlayerState.h"

void UZoneHUDWidget::UpdateScoreDisplay(const int32 NewScore) const
{
	if (IsValid(ScoreText))
	{
		const FString FormattedString = FString::Printf(TEXT("Zone Score: %d"), NewScore);
		ScoreText->SetText(FText::FromString(FormattedString));
	}
}

void UZoneHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	TryBindToPlayerState();
}

void UZoneHUDWidget::OnZoneScoreChanged(int32 NewScore)
{
	UpdateScoreDisplay(NewScore);
}

void UZoneHUDWidget::TryBindToPlayerState()
{
	if (AZonePlayerState* ZonePS = Cast<AZonePlayerState>(GetOwningPlayerState()))
	{
		ZonePS->OnScoreChanged.AddDynamic(this, &UZoneHUDWidget::OnZoneScoreChanged);
		UpdateScoreDisplay(ZonePS->GetZoneScore());
		GetWorld()->GetTimerManager().ClearTimer(InitTimerHandle);
	}
	else
	{
		++BindRetries;
		static constexpr float MAX_RETRIES = 50;
		if (BindRetries >= MAX_RETRIES)
		{
			UE_LOG(LogTemp, Error, TEXT("UI ERROR: PlayerState failed to arrive after 5 seconds. Aborting bind."));
			return;
		}
		
		GetWorld()->GetTimerManager().SetTimer(InitTimerHandle, this, &UZoneHUDWidget::TryBindToPlayerState, 0.1f, false);
	}
}
