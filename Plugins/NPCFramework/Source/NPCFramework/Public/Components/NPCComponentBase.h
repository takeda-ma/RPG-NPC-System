// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NPCComponentBase.generated.h"

/**
 * UNPCComponentBase
 * 
 * Base class for NPC-related components.
 * Placeholder for Phase 3 implementation.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, ClassGroup=(NPC), meta=(BlueprintSpawnableComponent))
class NPCFRAMEWORK_API UNPCComponentBase : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPCComponentBase();

	/** The NPC ID this component is associated with */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FGuid NPCId;
};
