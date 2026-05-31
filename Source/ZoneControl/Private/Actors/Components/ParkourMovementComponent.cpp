#include "Actors/Components/ParkourMovementComponent.h"
#include "GameFramework/Character.h"
#include "DrawDebugHelpers.h"

// ============================================================================
// NETWORK PREDICTION: THE SAVED MOVE
// ============================================================================

void FSavedMove_Parkour::Clear()
{
    Super::Clear();
    bSavedIsWallRunning = 0;
}

bool FSavedMove_Parkour::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
    if (const FSavedMove_Parkour* Parkour = static_cast<FSavedMove_Parkour*>(NewMove.Get());
        bSavedIsWallRunning != Parkour->bSavedIsWallRunning)
    {
        return false;
    }
    
    return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_Parkour::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, class FNetworkPredictionData_Client_Character& ClientData)
{
    Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

    if (const UParkourMovementComponent* CharacterMovement = Cast<UParkourMovementComponent>(C->GetCharacterMovement());
        IsValid(CharacterMovement))
    {
        bSavedIsWallRunning = CharacterMovement->IsWallRunning();
    }
}

void FSavedMove_Parkour::PrepMoveFor(ACharacter* C)
{
    Super::PrepMoveFor(C);

    if (UParkourMovementComponent* CharacterMovement = Cast<UParkourMovementComponent>(C->GetCharacterMovement());
        IsValid(CharacterMovement))
    {
        CharacterMovement->SetIsWallRunning(bSavedIsWallRunning);
    }
}

// ============================================================================
// NETWORK PREDICTION: THE MANAGER
// ============================================================================

FNetworkPredictionData_Client_Parkour::FNetworkPredictionData_Client_Parkour(const UCharacterMovementComponent& ClientMovement)
    : Super(ClientMovement)
{
}

FSavedMovePtr FNetworkPredictionData_Client_Parkour::AllocateNewMove()
{
    return MakeShared<FSavedMove_Parkour>();
}

UParkourMovementComponent::UParkourMovementComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UParkourMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (WallRunCooldown > 0.0f)
    {
        WallRunCooldown -= DeltaTime;
    }

    if (bIsWallRunning)
    {
        UpdateWallRun(DeltaTime);
    }
}

bool UParkourMovementComponent::DoJump(bool bReplayingMoves, float DeltaTime)
{
    if (bIsWallRunning)
    {
        StopWallRun(); 
        
        FVector JumpDirection = CurrentWallNormal + FVector::UpVector;
        JumpDirection.Normalize(); 
                
        static consteval float WallJumpForce = 800.0f;
        Velocity = JumpDirection * WallJumpForce;
                
        WallRunCooldown = 0.5f; 
        GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, TEXT("WALL JUMP EXECUTED!"));
                
        return true; 
    }
    
    if (IsFalling())
    {
        if (TryTriggerWallRun())
        {
            return true; 
        }
    }
    
    return Super::DoJump(bReplayingMoves, DeltaTime);
}

bool UParkourMovementComponent::TryTriggerWallRun()
{
    if (WallRunCooldown > 0.0f) return false;

    const ACharacter* OwnerCharacter = GetCharacterOwner();
    if (!IsValid(OwnerCharacter))
    {
        return false;
    }

    const FVector StartLocation = OwnerCharacter->GetActorLocation();
    const FVector RightVector = OwnerCharacter->GetActorRightVector();
    const FVector LeftVector = -RightVector; 
    
    static consteval float TriggerDistance = 120.0f; 

    const FVector RightEnd = StartLocation + (RightVector * TriggerDistance);
    const FVector LeftEnd = StartLocation + (LeftVector * TriggerDistance);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(OwnerCharacter); 

    FHitResult RightHit, LeftHit;
    
    if (GetWorld()->LineTraceSingleByChannel(RightHit, StartLocation, RightEnd, ECC_Visibility, QueryParams))
    {
        StartWallRun(RightHit);
        return true; 
    }

    if (GetWorld()->LineTraceSingleByChannel(LeftHit, StartLocation, LeftEnd, ECC_Visibility, QueryParams))
    {
        StartWallRun(LeftHit);
        return true; 
    }

    return false; 
}

void UParkourMovementComponent::StartWallRun(const FHitResult& WallHit)
{
    if (bIsWallRunning)
    {
        return;
    }

    bIsWallRunning = true;
    CurrentWallNormal = WallHit.ImpactNormal;
    WallRunCurrentTime = 0.0f; 

    SetMovementMode(MOVE_Falling); 
    GravityScale = 0.35f; 

    Velocity.Z = FMath::Min(Velocity.Z, 150.0f); 

    const FString NetRole = GetCharacterOwner()->HasAuthority() ? TEXT("SERVER: ") : TEXT("CLIENT: ");
    const FString DebugMessage = NetRole + TEXT("WALLRUN STARTED!");
    GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, DebugMessage);
}

void UParkourMovementComponent::UpdateWallRun(float DeltaTime)
{
    WallRunCurrentTime += DeltaTime;
    
    if (IsMovingOnGround() || WallRunCurrentTime >= WallRunMaxTime)
    {
        StopWallRun();
        return;
    }

    const ACharacter* OwnerCharacter = GetCharacterOwner();
    if (!OwnerCharacter) return;

    const FVector StartLocation = OwnerCharacter->GetActorLocation();
    const FVector EndLocation = StartLocation - (CurrentWallNormal * 100.0f);
    
    FHitResult WallHit;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(OwnerCharacter);

    if (GetWorld()->LineTraceSingleByChannel(WallHit, StartLocation, EndLocation, ECC_Visibility, QueryParams))
    {
        CurrentWallNormal = WallHit.ImpactNormal;
    }
    else
    {
        StopWallRun();
        return; 
    }

    FVector WallRunDirection = FVector::CrossProduct(CurrentWallNormal, FVector::UpVector).GetSafeNormal();
    if (FVector::DotProduct(WallRunDirection, Velocity) < 0)
    {
        WallRunDirection *= -1.0f;
    }
    
    float CurrentSpeed = Velocity.Size2D();
    CurrentSpeed = FMath::Clamp(CurrentSpeed, 700.0f, 1000.0f);
    GravityScale = FMath::Lerp(0.15f, 1.5f, WallRunCurrentTime / WallRunMaxTime);

    const FVector ForwardVelocity = WallRunDirection * CurrentSpeed;
    const FVector WallGlue = CurrentWallNormal * 15.0f;

    Velocity = FVector(ForwardVelocity.X, ForwardVelocity.Y, Velocity.Z) - WallGlue;
}

void UParkourMovementComponent::StopWallRun()
{
    if (!bIsWallRunning)
    {
        return;
    }

    bIsWallRunning = false;
    WallRunCooldown = 0.35f; 

    GravityScale = 1.0f;
    SetMovementMode(MOVE_Falling);

    if (!IsMovingOnGround())
    {
        Velocity += CurrentWallNormal * 250.0f;
    }

    const FString NetRole = GetCharacterOwner()->HasAuthority() ? TEXT("SERVER: ") : TEXT("CLIENT: ");
    const FString DebugMessage = NetRole + TEXT("PoP WALLRUN ENDED!");

    GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red, DebugMessage);
}

// ============================================================================
// NETWORK PREDICTION: COMPONENT OVERRIDES
// ============================================================================

FNetworkPredictionData_Client* UParkourMovementComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        UParkourMovementComponent* MutableThis = const_cast<UParkourMovementComponent*>(this);
        MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Parkour(*this);
    }
    
    return ClientPredictionData;
}