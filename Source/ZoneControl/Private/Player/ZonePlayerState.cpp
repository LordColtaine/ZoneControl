// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/ZonePlayerState.h"

#include "Net/UnrealNetwork.h"

void AZonePlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ZoneScore)
}

void AZonePlayerState::SetZoneScore(const int32 Value)
{
	if (HasAuthority())
	{
		ZoneScore = Value;
		OnScoreChanged.Broadcast(ZoneScore);
	}
}

void AZonePlayerState::OnRep_ZoneScore()
{
	OnScoreChanged.Broadcast(ZoneScore);
}
