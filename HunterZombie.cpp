#include "HunterZombie.h"
#include "FinalProject_ManjotCharacter.h"
#include "HunterAIController.h"
#include "ZombieChaser.h"

#include "Animation/AnimMontage.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"


AHunterZombie::AHunterZombie()
{
	PrimaryActorTick.bCanEverTick = false;

	// Use the hearing controller, whether placed in the level or spawned later
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AHunterAIController::StaticClass();

	// Turn to face the direction it crawls
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->bUseRVOAvoidance = false;

	// Anything inside this sphere is within claw reach
	AttackRange = CreateDefaultSubobject<USphereComponent>(TEXT("AttackRange"));
	AttackRange->SetupAttachment(RootComponent);
	AttackRange->InitSphereRadius(170.f);
	AttackRange->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));

	// Breathing that gets louder as it closes in
	BreathAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("BreathAudio"));
	BreathAudio->SetupAttachment(RootComponent);
	BreathAudio->bAutoActivate = false;
}

void AHunterZombie::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

	AttackRange->OnComponentBeginOverlap.AddDynamic(this, &AHunterZombie::OnAttackRangeBeginOverlap);
	AttackRange->OnComponentEndOverlap.AddDynamic(this, &AHunterZombie::OnAttackRangeEndOverlap);

	// The two enemies pass through each other, so a frozen mannequin can't block the Whisper
	TArray<AActor*> Chasers;
	UGameplayStatics::GetAllActorsOfClass(this, AZombieChaser::StaticClass(), Chasers);
	for (AActor* Chaser : Chasers)
	{
		GetCapsuleComponent()->IgnoreActorWhenMoving(Chaser, true);

		if (ACharacter* ChaserCharacter = Cast<ACharacter>(Chaser))
		{
			ChaserCharacter->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
		}
	}

	// Hidden, silent and frozen until the hunt starts
	if (bStartDormant)
	{
		bDormant = true;
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		GetCharacterMovement()->DisableMovement();
		return;
	}

	BreathAudio->Play();
}

void AHunterZombie::WakeUp()
{
	if (!bDormant)
	{
		return;
	}
	bDormant = false;

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	BreathAudio->Play();
}


// Roar (called by the Behavior Tree task)

float AHunterZombie::PlayRoar(const FVector& NoiseLocation)
{
	GetCharacterMovement()->StopMovementImmediately();

	// Face the noise, staying level
	FVector ToNoise = NoiseLocation - GetActorLocation();
	ToNoise.Z = 0.f;
	if (!ToNoise.IsNearlyZero())
	{
		SetActorRotation(ToNoise.Rotation());
	}

	if (RoarSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RoarSound, GetActorLocation());
	}

	// PlayAnimMontage returns the montage length in seconds
	const float Duration = RoarMontage ? PlayAnimMontage(RoarMontage) : 0.f;

	// The player reacts, but only if he is close enough to have heard it.
	// 6000 matches the falloff distance of the roar's sound attenuation.
	if (AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (FVector::Dist(Player->GetActorLocation(), GetActorLocation()) <= 6000.f)
		{
			Player->OnHeardRoar();
		}
	}

	return FMath::Max(Duration, 0.5f);
}


// Attack

void AHunterZombie::OnAttackRangeBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the player's body capsule counts
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor);
	if (!Player || OtherComp != Player->GetCapsuleComponent())
	{
		return;
	}

	TargetInRange = Player;
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AHunterZombie::StartSwing, AttackInterval, true, 0.3f);
}

void AHunterZombie::OnAttackRangeEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AFinalProject_ManjotCharacter* Player = Cast<AFinalProject_ManjotCharacter>(OtherActor);
	if (!Player || OtherComp != Player->GetCapsuleComponent())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(AttackTimer);
	TargetInRange.Reset();
}

void AHunterZombie::StartSwing()
{
	if (!TargetInRange.IsValid())
	{
		return;
	}

	if (AttackMontage)
	{
		PlayAnimMontage(AttackMontage);
	}

	// Damage lands when the claw connects. The attack animation has two strikes,
	// so the second one gets its own timer.
	GetWorldTimerManager().SetTimer(HitTimer, this, &AHunterZombie::ApplyHit, HitDelay, false);
	if (SecondHitDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(SecondHitTimer, this, &AHunterZombie::ApplyHit, SecondHitDelay, false);
	}
}

void AHunterZombie::ApplyHit()
{
	// Misses if the player got out of reach during the swing
	AActor* Target = TargetInRange.Get();
	if (!Target)
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
}