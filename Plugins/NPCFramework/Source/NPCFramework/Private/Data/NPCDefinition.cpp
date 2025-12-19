// Copyright Epic Games, Inc. All Rights Reserved.

#include "Data/NPCDefinition.h"
#include "Data/NPCScheduleAsset.h"

UNPCDefinition::UNPCDefinition()
{
	DisplayName = FText::FromString(TEXT("New NPC"));
}

FPrimaryAssetId UNPCDefinition::GetPrimaryAssetId() const
{
	// Use "NPCDefinition" as the asset type and the internal name as the asset name
	// This allows the Asset Manager to discover and load these assets
	FName AssetName = InternalName.IsNone() ? GetFName() : InternalName;
	return FPrimaryAssetId(TEXT("NPCDefinition"), AssetName);
}

FGuid UNPCDefinition::GetOrGenerateNPCId()
{
	if (!NPCId.IsValid())
	{
		NPCId = FGuid::NewGuid();
#if WITH_EDITOR
		MarkPackageDirty();
#endif
	}
	return NPCId;
}

bool UNPCDefinition::HasDialogue() const
{
	return !DialogueHandle.IsNull() && DialogueHandle.DataTable != nullptr;
}

bool UNPCDefinition::HasQuest() const
{
	return !QuestHandle.IsNull() && QuestHandle.DataTable != nullptr;
}

bool UNPCDefinition::HasShop() const
{
	// Check either DataTable handle or soft asset reference
	if (!ShopHandle.IsNull() && ShopHandle.DataTable != nullptr)
	{
		return true;
	}
	return ShopAsset.IsValid() || !ShopAsset.IsNull();
}

bool UNPCDefinition::HasSchedule() const
{
	return ScheduleAsset.IsValid() || !ScheduleAsset.IsNull();
}

bool UNPCDefinition::HasVisualArchetype() const
{
	return !VisualArchetypeId.IsNone() || VisualArchetype.IsValid() || !VisualArchetype.IsNull();
}

#if WITH_EDITOR
void UNPCDefinition::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	// Auto-generate NPC ID if it becomes invalid
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UNPCDefinition, NPCId))
	{
		if (!NPCId.IsValid())
		{
			// Don't auto-generate here - let the user explicitly generate if needed
		}
	}

	// Sync internal name with display name if internal name is empty
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UNPCDefinition, DisplayName))
	{
		if (InternalName.IsNone())
		{
			InternalName = FName(*DisplayName.ToString().Replace(TEXT(" "), TEXT("_")));
		}
	}
}

void UNPCDefinition::GenerateNPCId()
{
	NPCId = FGuid::NewGuid();
	MarkPackageDirty();
	UE_LOG(LogTemp, Log, TEXT("NPC Definition [%s]: Generated new NPC ID: %s"), 
		*GetName(), *NPCId.ToString());
}

void UNPCDefinition::ValidateDefinition()
{
	TArray<FString> Warnings;
	TArray<FString> Errors;

	// Check for valid NPC ID
	if (!NPCId.IsValid())
	{
		Errors.Add(TEXT("NPC ID is not valid. Use 'Generate NPC Id' to create one."));
	}

	// Check for display name
	if (DisplayName.IsEmpty())
	{
		Warnings.Add(TEXT("Display name is empty."));
	}

	// Check for internal name
	if (InternalName.IsNone())
	{
		Warnings.Add(TEXT("Internal name is not set."));
	}

	// Check schedule if NPC is supposed to have one
	if (!HasSchedule())
	{
		Warnings.Add(TEXT("No schedule asset assigned. NPC will use default behavior."));
	}

	// Check visual archetype
	if (!HasVisualArchetype())
	{
		Warnings.Add(TEXT("No visual archetype assigned. NPC may not spawn correctly."));
	}

	// Check home anchor
	if (HomeAnchorId.IsNone())
	{
		Warnings.Add(TEXT("No home anchor ID set."));
	}

	// Check talkable NPC has dialogue
	if (bIsTalkable && !HasDialogue())
	{
		Warnings.Add(TEXT("NPC is marked as talkable but has no dialogue data."));
	}

	// Check shop NPC has shop data
	if (bHasShop && !HasShop())
	{
		Errors.Add(TEXT("NPC is marked as having a shop but has no shop data."));
	}

	// Check quest NPC has quest data
	if (bCanGiveQuests && !HasQuest())
	{
		Warnings.Add(TEXT("NPC is marked as quest giver but has no quest data."));
	}

	// Log results
	for (const FString& Warning : Warnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("NPC Validation [%s]: %s"), *GetName(), *Warning);
	}

	for (const FString& Error : Errors)
	{
		UE_LOG(LogTemp, Error, TEXT("NPC Validation [%s]: %s"), *GetName(), *Error);
	}

	if (Warnings.Num() == 0 && Errors.Num() == 0)
	{
		UE_LOG(LogTemp, Log, TEXT("NPC Validation [%s]: No issues found."), *GetName());
	}
}
#endif
