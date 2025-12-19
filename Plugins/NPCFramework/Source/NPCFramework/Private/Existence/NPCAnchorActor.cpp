// Copyright Epic Games, Inc. All Rights Reserved.

#include "Existence/NPCAnchorActor.h"
#include "Components/BillboardComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/SphereComponent.h"
#include "UObject/ConstructorHelpers.h"

ANPCAnchorActor::ANPCAnchorActor()
{
	PrimaryActorTick.bCanEverTick = false;

	// Create root component
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

#if WITH_EDITORONLY_DATA
	// Create billboard sprite for visibility in editor
	SpriteComponent = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (SpriteComponent)
	{
		SpriteComponent->SetupAttachment(Root);
		SpriteComponent->SetRelativeScale3D(FVector(0.5f));
		SpriteComponent->bIsScreenSizeScaled = true;
		
		// Try to load a default sprite
		static ConstructorHelpers::FObjectFinder<UTexture2D> SpriteFinder(
			TEXT("/Engine/EditorResources/S_Note"));
		if (SpriteFinder.Succeeded())
		{
			SpriteComponent->SetSprite(SpriteFinder.Object);
		}
	}

	// Create arrow component for facing direction
	ArrowComponent = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (ArrowComponent)
	{
		ArrowComponent->SetupAttachment(Root);
		ArrowComponent->SetArrowColor(FColor::Green);
		ArrowComponent->ArrowSize = 0.5f;
		ArrowComponent->bIsScreenSizeScaled = false;
	}

	// Create sphere component for arrival radius visualization
	RadiusComponent = CreateEditorOnlyDefaultSubobject<USphereComponent>(TEXT("Radius"));
	if (RadiusComponent)
	{
		RadiusComponent->SetupAttachment(Root);
		RadiusComponent->SetSphereRadius(ArrivalRadius);
		RadiusComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RadiusComponent->SetGenerateOverlapEvents(false);
		RadiusComponent->ShapeColor = FColor::Cyan;
		RadiusComponent->bDrawOnlyIfSelected = true;
	}
#endif
}

void ANPCAnchorActor::BeginPlay()
{
	Super::BeginPlay();

	if (bIsActive)
	{
		RegisterWithSubsystem();
	}
}

void ANPCAnchorActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterFromSubsystem();
	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void ANPCAnchorActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// Update radius visualization
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ANPCAnchorActor, ArrivalRadius))
	{
		if (RadiusComponent)
		{
			RadiusComponent->SetSphereRadius(ArrivalRadius);
		}
	}

	// Update arrow visibility based on facing direction setting
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ANPCAnchorActor, bUseFacingDirection))
	{
		if (ArrowComponent)
		{
			ArrowComponent->SetVisibility(bUseFacingDirection);
		}
	}

	// Update arrow rotation
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ANPCAnchorActor, FacingDirection))
	{
		if (ArrowComponent)
		{
			ArrowComponent->SetRelativeRotation(FacingDirection);
		}
	}

	// Update debug color
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ANPCAnchorActor, DebugColor))
	{
		UpdateDebugVisualization();
	}

	// Update visibility
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ANPCAnchorActor, bShowDebugVisualization))
	{
		UpdateDebugVisualization();
	}
}

void ANPCAnchorActor::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);

	// Could update subsystem registration here if needed
}

void ANPCAnchorActor::UpdateDebugVisualization()
{
#if WITH_EDITORONLY_DATA
	if (SpriteComponent)
	{
		SpriteComponent->SetVisibility(bShowDebugVisualization);
	}

	if (ArrowComponent)
	{
		ArrowComponent->SetVisibility(bShowDebugVisualization && bUseFacingDirection);
		ArrowComponent->SetArrowColor(DebugColor);
	}

	if (RadiusComponent)
	{
		RadiusComponent->ShapeColor = DebugColor;
	}
#endif
}
#endif

FTransform ANPCAnchorActor::GetAnchorTransform() const
{
	FTransform Transform = GetActorTransform();

	// Override rotation with facing direction if specified
	if (bUseFacingDirection)
	{
		Transform.SetRotation(FacingDirection.Quaternion());
	}

	return Transform;
}

bool ANPCAnchorActor::IsLocationAtAnchor(const FVector& Location) const
{
	const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Location);
	return DistanceSquared <= FMath::Square(ArrivalRadius);
}

FVector ANPCAnchorActor::GetRandomPositionAtAnchor(FRandomStream& RandomStream) const
{
	if (ArrivalRadius <= KINDA_SMALL_NUMBER)
	{
		return GetActorLocation();
	}

	// Generate random point within circle
	const float Angle = RandomStream.FRand() * 2.0f * PI;
	const float Distance = FMath::Sqrt(RandomStream.FRand()) * ArrivalRadius;

	FVector Offset;
	Offset.X = FMath::Cos(Angle) * Distance;
	Offset.Y = FMath::Sin(Angle) * Distance;
	Offset.Z = 0.0f;

	return GetActorLocation() + Offset;
}

bool ANPCAnchorActor::HasTag(FGameplayTag Tag) const
{
	return AnchorTags.HasTag(Tag);
}

bool ANPCAnchorActor::HasAnyTags(const FGameplayTagContainer& TagContainer) const
{
	return AnchorTags.HasAny(TagContainer);
}

bool ANPCAnchorActor::HasAllTags(const FGameplayTagContainer& TagContainer) const
{
	return AnchorTags.HasAll(TagContainer);
}

void ANPCAnchorActor::RegisterWithSubsystem()
{
	// Will be implemented when UNPCExistenceSubsystem is created
	// For now, just log registration
	UE_LOG(LogTemp, Verbose, TEXT("NPC Anchor [%s] registered at %s"), 
		*AnchorId.ToString(), *GetActorLocation().ToString());
}

void ANPCAnchorActor::UnregisterFromSubsystem()
{
	// Will be implemented when UNPCExistenceSubsystem is created
	// For now, just log unregistration
	UE_LOG(LogTemp, Verbose, TEXT("NPC Anchor [%s] unregistered"), *AnchorId.ToString());
}
