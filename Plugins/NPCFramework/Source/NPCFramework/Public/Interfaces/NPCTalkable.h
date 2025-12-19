// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NPCTalkable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UNPCTalkable : public UInterface
{
	GENERATED_BODY()
};

/**
 * INPCTalkable
 * 
 * Interface for NPCs that can be talked to.
 * Implement this on your NPC actors to enable dialogue interaction.
 */
class NPCFRAMEWORK_API INPCTalkable
{
	GENERATED_BODY()

public:
	/**
	 * Check if this NPC can currently be talked to.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Interaction")
	bool CanTalk() const;

	/**
	 * Begin a conversation with this NPC.
	 * @param Instigator - The actor initiating the conversation
	 * @return True if conversation started successfully
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Interaction")
	bool StartConversation(AActor* Instigator);

	/**
	 * End the current conversation.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Interaction")
	void EndConversation();

	/**
	 * Get the NPC's display name for UI.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Interaction")
	FText GetNPCDisplayName() const;

	/**
	 * Get the NPC's unique identifier.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "NPC|Interaction")
	FGuid GetNPCId() const;
};
