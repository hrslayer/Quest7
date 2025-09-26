#include "MyPawn.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"

AMyPawn::AMyPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	CapsuleComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleComponent"));
	RootComponent = CapsuleComp;
	CapsuleComp->SetCapsuleHalfHeight(88.0f);
	CapsuleComp->SetCapsuleRadius(34.0f);
	CapsuleComp->SetSimulatePhysics(false);

	MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	MeshComp->SetupAttachment(RootComponent);
	MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	MeshComp->SetSimulatePhysics(false);

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComp->SetupAttachment(RootComponent);
	SpringArmComp->TargetArmLength = 350.0f;
	SpringArmComp->bUsePawnControlRotation = false;

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComp->SetupAttachment(SpringArmComp);
}

void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
	
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void AMyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsFlying)
	{
		GroundCheck();
	}

	if (!bIsFlying && !bIsGrounded)
	{
		AddActorWorldOffset(FVector(0.0f, 0.0f, -GravityStrength * DeltaTime), true);
	}

}

void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyPawn::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyPawn::Look);

		EnhancedInputComponent->BindAction(ToggleFlightAction, ETriggerEvent::Started, this, &AMyPawn::ToggleFlight);
		EnhancedInputComponent->BindAction(AscendAction, ETriggerEvent::Triggered, this, &AMyPawn::Ascend);

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMyPawn::StopMoving);
	}

}

void AMyPawn::Move(const FInputActionValue& Value)
{
	if (!bIsFlying && bIsGrounded)
	{
		bIsWalking = true;
	}

	const FVector2D MoveVector = Value.Get<FVector2D>();
	const float DeltaTime = UGameplayStatics::GetWorldDeltaSeconds(this);

	if (Controller == nullptr) return;

	if (bIsFlying)
	{
		const FVector ForwardDirection = CameraComp->GetForwardVector();
		const FVector RightDirection = CameraComp->GetRightVector();

		FVector DesiredDirection = (ForwardDirection * MoveVector.Y + RightDirection * MoveVector.X).GetSafeNormal();

		AddActorWorldOffset(DesiredDirection * FlySpeed * DeltaTime, true);
	}
	else
	{
		AddActorLocalOffset(FVector(MoveVector.Y, 0.0f, 0.0f) * WalkSpeed * DeltaTime, true);
		AddActorLocalOffset(FVector(0.0f, MoveVector.X, 0.0f) * WalkSpeed * DeltaTime, true);
	}
}

void AMyPawn::Look(const FInputActionValue& Value)
{
	const FVector2D LookVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		if (bIsFlying == false)
		{
			AddActorLocalRotation(FRotator(0.0f, LookVector.X, 0.0f));

			FRotator CurrentSpringArmRotation = SpringArmComp->GetRelativeRotation();
			float NewPitch = CurrentSpringArmRotation.Pitch + (LookVector.Y * -1.0f);
			float ClampedPitch = FMath::Clamp(NewPitch, -80.0f, 80.0f);

			SpringArmComp->SetRelativeRotation(FRotator(ClampedPitch, 0.0f, 0.0f));
		}
		else
		{
			AddActorLocalRotation(FRotator(LookVector.Y, LookVector.X, 0.0f));
		}
	}
}

void AMyPawn::ToggleFlight(const FInputActionValue& Value)
{
	bIsFlying = !bIsFlying;

	if (bIsFlying == true)
	{
		SpringArmComp->TargetArmLength = 500.0f;
	}
	else
	{
		SpringArmComp->TargetArmLength = 350.0f;
		
		FRotator NewRotator = RootComponent->GetRelativeRotation();
		RootComponent->SetRelativeRotation(FRotator(0.f, NewRotator.Yaw, 0.f));
	}
}

void AMyPawn::Ascend(const FInputActionValue& Value)
{
	const float AscendInput = Value.Get<float>();
	const float DeltaTime = UGameplayStatics::GetWorldDeltaSeconds(this);

	if (bIsFlying && AscendInput != 0.0f)
	{
		AddActorWorldOffset(FVector(0.0f, 0.0f, AscendInput * AscendSpeed * DeltaTime), true);
	}
}

void AMyPawn::GroundCheck()
{

	FVector StartLocation = GetActorLocation();
	FHitResult HitResult;

	float TraceDistance = CapsuleComp->GetScaledCapsuleHalfHeight() + 5.0f;
	FVector EndLocation = StartLocation - FVector(0.0f, 0.0f, TraceDistance);

	FCollisionQueryParams CollisionParams;
	CollisionParams.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, CollisionParams);

	if (bHit)
	{
		bIsGrounded = true;

		FVector TargetLocation = HitResult.ImpactPoint + FVector(0, 0, CapsuleComp->GetScaledCapsuleHalfHeight());
		SetActorLocation(TargetLocation);
	}
	else
	{
		bIsGrounded = false;
	}
}

void AMyPawn::StopMoving(const FInputActionValue& Value)
{
	bIsWalking = false;
}