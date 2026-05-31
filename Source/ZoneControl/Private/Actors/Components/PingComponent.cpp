// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Components/PingComponent.h"

#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"


UPingComponent::UPingComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPingComponent::ClientAttemptPing() const
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, TEXT("1. LOCAL: Button Pressed! Firing Trace..."));
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!IsValid(Pawn))
	{
		return;
	}

	const APlayerController* Controller = Cast<APlayerController>(Pawn->GetController());
	if (!IsValid(Controller))
	{
		return;
	}

	// Grab the exact position and rotation of the player's camera lens
	FVector CameraLocation;
	FRotator CameraRotation;
	Controller->GetPlayerViewPoint(CameraLocation, CameraRotation);

	// Calculate the laser beam: Start at the camera, shoot forward 10,000 centimeters (100 meters)
	const FVector TraceStart = CameraLocation;
	const FVector TraceEnd = TraceStart + (CameraRotation.Vector() * 10000.0f);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Pawn); // Make sure the laser doesn't hit the back of our own head

	// Fire the physics Raycast

	if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, TEXT("1b. LOCAL: Trace Hit! Sending to Server..."));
		// We hit a wall or floor! Package the exact 3D coordinate and mail it to the Server.
		Server_ProcessPing(HitResult.Location);
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("1b. LOCAL: Trace MISSED! Packet aborted."));
	}
}

void UPingComponent::Multicast_SpawnPingVisual_Implementation(FVector PingLocation) const
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("3. MULTICAST: Command Received!"));

	// Let's ask the RAM exactly what is going on
	if (IsValid(PingMarkerClass))
	{
		AActor* SpawnedPing = GetWorld()->SpawnActor<AActor>(PingMarkerClass, PingLocation, FRotator::ZeroRotator);
		if (SpawnedPing)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("4. SUCCESS: Actor physically spawned!"));
		}
	}
	else
	{
		// If this prints, the Blueprint reference is broken on this specific machine
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("ERROR: PingMarkerClass is NULL in memory!"));
	}
}

void UPingComponent::Server_ProcessPing_Implementation(FVector PingLocation) const
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Purple, TEXT("2. SERVER: Received Ping Request! Routing to Multicast..."));
	if (PingLocation.ContainsNaN())
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("2a. SERVER: NaN found!"));
		return;
	}

	Multicast_SpawnPingVisual(PingLocation);
}


