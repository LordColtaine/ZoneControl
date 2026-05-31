// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "PingComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ZONECONTROL_API UPingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UPingComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	UFUNCTION(BlueprintCallable, Category = "Ping System")
	void ClientAttemptPing() const;

protected:
	UFUNCTION(Server, Reliable)
	void Server_ProcessPing(FVector PingLocation) const;
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SpawnPingVisual(FVector PingLocation) const;

	UPROPERTY(EditAnywhere)
	TSubclassOf<AActor> PingMarkerClass;
		
};
