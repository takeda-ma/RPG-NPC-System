// Copyright Epic Games, Inc. All Rights Reserved.

#include "Visuals/NPCVisualArchetype.h"
#include "Visuals/NPCVisualInterface.h"

UNPCVisualArchetype::UNPCVisualArchetype()
{
	DisplayName = FText::FromString(TEXT("Default Archetype"));
	DefaultAnimationState = ENPCAnimationState::Idle;
	DefaultWalkSpeed = 200.0f;
	DefaultRunSpeed = 400.0f;
	SpawnPriority = 50;
	SpawnCooldown = 0.5f;
}

bool UNPCVisualArchetype::IsValid() const
{
	// Must have an actor class
	if (NPCActorClass.IsNull())
	{
		return false;
	}

	// Distance config must be valid
	if (!DistanceConfig.IsValid())
	{
		return false;
	}

	// Archetype ID should be set
	if (ArchetypeId.IsNone())
	{
		return false;
	}

	return true;
}

UClass* UNPCVisualArchetype::GetActorClass(bool bForInteractive) const
{
	if (bForInteractive && !InteractiveActorClass.IsNull())
	{
		return InteractiveActorClass.LoadSynchronous();
	}
	return NPCActorClass.LoadSynchronous();
}

bool UNPCVisualArchetype::IsActorClassLoaded() const
{
	return NPCActorClass.IsValid();
}

#if WITH_EDITOR
void UNPCVisualArchetype::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// Auto-validate distance config
	if (PropertyName == GET_MEMBER_NAME_CHECKED(FNPCVisualDistanceConfig, SpawnDistance) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(FNPCVisualDistanceConfig, DespawnDistance))
	{
		// Ensure despawn > spawn for hysteresis
		if (DistanceConfig.DespawnDistance <= DistanceConfig.SpawnDistance)
		{
			DistanceConfig.DespawnDistance = DistanceConfig.SpawnDistance + 1000.0f;
			UE_LOG(LogTemp, Warning, TEXT("Visual Archetype [%s]: Adjusted DespawnDistance to maintain hysteresis"), *GetName());
		}
	}

	// Auto-generate archetype ID from display name if empty
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UNPCVisualArchetype, DisplayName))
	{
		if (ArchetypeId.IsNone())
		{
			ArchetypeId = FName(*DisplayName.ToString().Replace(TEXT(" "), TEXT("_")));
		}
	}
}

void UNPCVisualArchetype::ValidateArchetype()
{
	TArray<FString> Warnings;
	TArray<FString> Errors;

	// Check archetype ID
	if (ArchetypeId.IsNone())
	{
		Errors.Add(TEXT("Archetype ID is not set."));
	}

	// Check actor class
	if (NPCActorClass.IsNull())
	{
		Errors.Add(TEXT("NPC Actor Class is not set. This archetype cannot spawn visuals."));
	}
	else
	{
		// Try to load and check if it implements the interface
		UClass* ActorClass = NPCActorClass.LoadSynchronous();
		if (!ActorClass)
		{
			Errors.Add(TEXT("Failed to load NPC Actor Class."));
		}
		else if (!ActorClass->ImplementsInterface(UNPCVisualInterface::StaticClass()))
		{
			Warnings.Add(TEXT("NPC Actor Class does not implement INPCVisualInterface. Some features may not work."));
		}
	}

	// Check distance config
	if (!DistanceConfig.IsValid())
	{
		if (DistanceConfig.DespawnDistance <= DistanceConfig.SpawnDistance)
		{
			Errors.Add(TEXT("DespawnDistance must be greater than SpawnDistance for hysteresis."));
		}
		if (DistanceConfig.InteractiveDistance >= DistanceConfig.SpawnDistance)
		{
			Warnings.Add(TEXT("InteractiveDistance should be less than SpawnDistance."));
		}
	}

	// Check pooling config
	if (bUsePooling && PoolSize == 0)
	{
		Warnings.Add(TEXT("Pooling is enabled but PoolSize is 0. No actors will be pre-spawned."));
	}

	// Log results
	for (const FString& Warning : Warnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("Visual Archetype Validation [%s]: %s"), *GetName(), *Warning);
	}

	for (const FString& Error : Errors)
	{
		UE_LOG(LogTemp, Error, TEXT("Visual Archetype Validation [%s]: %s"), *GetName(), *Error);
	}

	if (Warnings.Num() == 0 && Errors.Num() == 0)
	{
		UE_LOG(LogTemp, Log, TEXT("Visual Archetype Validation [%s]: No issues found."), *GetName());
	}
}
#endif
