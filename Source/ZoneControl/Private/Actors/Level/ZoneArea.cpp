// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Level/ZoneArea.h"

#include "Components/BoxComponent.h"
#include "Player/ZonePlayerState.h"

// Sets default values
AZoneArea::AZoneArea(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Optimization: This Actor doesn't need to update every frame. Turn off Tick.
	PrimaryActorTick.bCanEverTick = false;
	
	ZoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMesh"));
	RootComponent = ZoneMesh;
	
	ZoneCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneCollision"));
	ZoneCollision->SetupAttachment(RootComponent);
	ZoneCollision->SetBoxExtent(FVector(300.0f, 300.0f, 100.0f));
	ZoneCollision->OnComponentBeginOverlap.AddDynamic(this, &AZoneArea::OnZoneOverlapBegin);
	ZoneCollision->OnComponentEndOverlap.AddDynamic(this, &AZoneArea::OnZoneOverlapEnd);
}

void AZoneArea::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority())
	{
		GetWorld()->GetTimerManager().SetTimer(ScoreTimerHandle, this, &AZoneArea::AwardPoints, 1.0f, true);
	}
}

void AZoneArea::OnZoneOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority()) 
	{
		return; 
	}
	
	if (const APawn* OverlappingPawn = Cast<APawn>(OtherActor);
		IsValid(OverlappingPawn))
	{
		if (AZonePlayerState* ZonePS = OverlappingPawn->GetPlayerState<AZonePlayerState>();
			IsValid(ZonePS))
		{
			PlayersInZone.AddUnique(ZonePS);
			UE_LOG(LogTemp, Warning, TEXT("SERVER: Added %s to the Zone Roster"), *ZonePS->GetName());
		}
	}
}

void AZoneArea::OnZoneOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority()) 
	{
		return; 
	}

	if (const APawn* OverlappingPawn = Cast<APawn>(OtherActor);
			IsValid(OverlappingPawn))
	{
		if (AZonePlayerState* ZonePS = OverlappingPawn->GetPlayerState<AZonePlayerState>();
			IsValid(ZonePS))
		{
			PlayersInZone.RemoveSwap(ZonePS);
			UE_LOG(LogTemp, Warning, TEXT("SERVER: Added %s to the Zone Roster"), *ZonePS->GetName());
		}
	}
}

void AZoneArea::AwardPoints()
{
	for (AZonePlayerState* PlayerState : PlayersInZone)
	{
		if (PlayerState != nullptr)
		{
			PlayerState->IncrementScore();
			UE_LOG(LogTemp, Display, TEXT("SCORE UPDATE: %s now has %d points."), *PlayerState->GetPlayerName(), PlayerState->GetZoneScore());
		}
	}
}

