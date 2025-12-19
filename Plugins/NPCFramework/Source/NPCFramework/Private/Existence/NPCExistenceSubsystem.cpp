// Copyright Epic Games, Inc. All Rights Reserved.

#include "Existence/NPCExistenceSubsystem.h"
#include "Existence/NPCAnchorActor.h"
#include "Data/NPCDefinition.h"
#include "Data/NPCScheduleAsset.h"
#include "Data/NPCRouteAsset.h"
#include "Time/GameClockSubsystem.h"
#include "Settings/NPCFrameworkSettings.h"
#include "Engine/AssetManager.h"

UNPCExistenceSubsystem::UNPCExistenceSubsystem()
{
}

void UNPCExistenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Get reference to game clock
	GameClock = GetWorld()->GetSubsystem<UGameClockSubsystem>();

	// Bind to clock events
	if (GameClock)
	{
		GameClock->OnHourChanged().AddDynamic(this, &UNPCExistenceSubsystem::OnHourChanged);
		GameClock->OnDayChanged().AddDynamic(this, &UNPCExistenceSubsystem::OnDayChanged);
	}

	// Load tier configuration from settings
	if (const UNPCFrameworkSettings* Settings = GetDefault<UNPCFrameworkSettings>())
	{
		TierConfig = Settings->ExistenceTierConfig;
	}

	// Load NPC definitions from asset manager
	LoadNPCDefinitions();

	UE_LOG(LogTemp, Log, TEXT("NPCExistenceSubsystem initialized with %d NPCs"), NPCRecords.Num());
}

void UNPCExistenceSubsystem::Deinitialize()
{
	// Unbind from clock events
	if (GameClock)
	{
		GameClock->OnHourChanged().RemoveAll(this);
		GameClock->OnDayChanged().RemoveAll(this);
	}

	NPCRecords.Empty();
	NPCDefinitions.Empty();
	AnchorRegistry.Empty();
	EventHeap.Empty();

	Super::Deinitialize();
}

bool UNPCExistenceSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Create in game worlds only
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		return World->IsGameWorld();
	}
	return false;
}

bool UNPCExistenceSubsystem::RegisterNPCDefinition(UNPCDefinition* Definition)
{
	if (!Definition)
	{
		return false;
	}

	const FGuid NPCId = Definition->GetOrGenerateNPCId();
	if (!NPCId.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to register NPC: Invalid ID"));
		return false;
	}

	// Check for duplicate
	if (NPCRecords.Contains(NPCId))
	{
		UE_LOG(LogTemp, Warning, TEXT("NPC %s already registered"), *NPCId.ToString());
		return false;
	}

	// Store definition
	NPCDefinitions.Add(NPCId, Definition);

	// Create runtime record
	FNPCRecord Record;
	Record.NPCId = NPCId;
	Record.DistrictId = Definition->DistrictId;
	Record.bIsActive = Definition->bStartsActive;
	Record.Seed = FMath::Rand();

	// Build initial plan
	if (GameClock)
	{
		Record.CurrentPlan = BuildPlanForNPC(NPCId, GameClock->GetCurrentSeason(), 
			GameClock->GetCurrentDay() % 7);
		Record.SegmentStartTime = GetCurrentGameTime();
		
		// Find current segment
		const int32 MinuteOfDay = GetCurrentMinuteOfDay();
		Record.SegmentIndex = Record.CurrentPlan.FindSegmentIndexAtMinute(MinuteOfDay);
		if (Record.SegmentIndex == INDEX_NONE)
		{
			Record.SegmentIndex = 0;
		}
	}

	// Set initial transform from home anchor
	if (!Definition->HomeAnchorId.IsNone())
	{
		FTransform HomeTransform;
		if (GetAnchorTransform(Definition->HomeAnchorId, HomeTransform))
		{
			Record.LastCommittedTransform = HomeTransform;
		}
	}

	NPCRecords.Add(NPCId, Record);

	// Schedule first event
	ScheduleNextEvent(NPCId);

	UE_LOG(LogTemp, Verbose, TEXT("Registered NPC: %s (%s)"), 
		*Definition->DisplayName.ToString(), *NPCId.ToString());

	return true;
}

void UNPCExistenceSubsystem::UnregisterNPC(const FGuid& NPCId)
{
	NPCRecords.Remove(NPCId);
	NPCDefinitions.Remove(NPCId);

	// Remove events for this NPC from heap
	EventHeap.RemoveAll([&NPCId](const FNPCEvent& Event) { return Event.NPCId == NPCId; });
	EventHeap.Heapify(FNPCEventHeapPredicate());
}

UNPCDefinition* UNPCExistenceSubsystem::GetNPCDefinition(const FGuid& NPCId) const
{
	const TObjectPtr<UNPCDefinition>* Found = NPCDefinitions.Find(NPCId);
	return Found ? Found->Get() : nullptr;
}

const FNPCRecord* UNPCExistenceSubsystem::GetNPCRecord(const FGuid& NPCId) const
{
	return NPCRecords.Find(NPCId);
}

FNPCRecord* UNPCExistenceSubsystem::GetNPCRecordMutable(const FGuid& NPCId)
{
	return NPCRecords.Find(NPCId);
}

TArray<FGuid> UNPCExistenceSubsystem::GetAllNPCIds() const
{
	TArray<FGuid> Ids;
	NPCRecords.GetKeys(Ids);
	return Ids;
}

FTransform UNPCExistenceSubsystem::EvaluateTransformAtTime(const FGuid& NPCId, double GameTimeSeconds) const
{
	const FNPCRecord* Record = GetNPCRecord(NPCId);
	if (!Record || !Record->bIsActive)
	{
		return FTransform::Identity;
	}

	const FNPCPlanSegment* Segment = Record->GetCurrentSegment();
	if (!Segment)
	{
		return Record->LastCommittedTransform;
	}

	switch (Segment->SegmentType)
	{
	case ENPCSegmentType::IdleAtAnchor:
	case ENPCSegmentType::Sleep:
	case ENPCSegmentType::ShopKeeping:
		return EvaluateIdleTransform(*Record, *Segment);

	case ENPCSegmentType::WalkRoute:
		return EvaluateWalkTransform(*Record, *Segment, GameTimeSeconds);

	case ENPCSegmentType::WorkLoop:
		return EvaluateWorkTransform(*Record, *Segment, GameTimeSeconds);

	default:
		return Record->LastCommittedTransform;
	}
}

FTransform UNPCExistenceSubsystem::EvaluateCurrentTransform(const FGuid& NPCId) const
{
	return EvaluateTransformAtTime(NPCId, GetCurrentGameTime());
}

ENPCSegmentType UNPCExistenceSubsystem::GetCurrentSegmentType(const FGuid& NPCId) const
{
	const FNPCRecord* Record = GetNPCRecord(NPCId);
	if (!Record)
	{
		return ENPCSegmentType::IdleAtAnchor;
	}

	const FNPCPlanSegment* Segment = Record->GetCurrentSegment();
	return Segment ? Segment->SegmentType : ENPCSegmentType::IdleAtAnchor;
}

void UNPCExistenceSubsystem::InvalidatePlanForNPC(const FGuid& NPCId)
{
	FNPCRecord* Record = GetNPCRecordMutable(NPCId);
	if (!Record)
	{
		return;
	}

	// Rebuild plan
	if (GameClock)
	{
		Record->CurrentPlan = BuildPlanForNPC(NPCId, GameClock->GetCurrentSeason(),
			GameClock->GetCurrentDay() % 7);
		
		// Find current segment
		const int32 MinuteOfDay = GetCurrentMinuteOfDay();
		Record->SegmentIndex = Record->CurrentPlan.FindSegmentIndexAtMinute(MinuteOfDay);
		if (Record->SegmentIndex == INDEX_NONE)
		{
			Record->SegmentIndex = 0;
		}
		Record->SegmentStartTime = GetCurrentGameTime();
	}

	// Reschedule events
	EventHeap.RemoveAll([&NPCId](const FNPCEvent& Event) { return Event.NPCId == NPCId; });
	EventHeap.Heapify(FNPCEventHeapPredicate());
	ScheduleNextEvent(NPCId);

	OnNPCStateChanged.Broadcast(NPCId, *Record);
}

void UNPCExistenceSubsystem::NotifyQuestStageChanged(FName QuestId)
{
	// For now, invalidate all NPCs
	// A more sophisticated implementation would track which NPCs care about which quests
	for (auto& Pair : NPCRecords)
	{
		InvalidatePlanForNPC(Pair.Key);
	}
}

void UNPCExistenceSubsystem::FastForwardToNow(const FGuid& NPCId)
{
	FNPCRecord* Record = GetNPCRecordMutable(NPCId);
	if (!Record || !GameClock)
	{
		return;
	}

	const int32 MinuteOfDay = GetCurrentMinuteOfDay();
	const int32 NewSegmentIndex = Record->CurrentPlan.FindSegmentIndexAtMinute(MinuteOfDay);

	if (NewSegmentIndex != INDEX_NONE && NewSegmentIndex != Record->SegmentIndex)
	{
		const int32 OldIndex = Record->SegmentIndex;
		Record->SegmentIndex = NewSegmentIndex;
		Record->SegmentStartTime = GetCurrentGameTime();

		OnNPCSegmentChanged.Broadcast(NPCId, OldIndex, NewSegmentIndex);
	}

	// Reschedule next event
	EventHeap.RemoveAll([&NPCId](const FNPCEvent& Event) { return Event.NPCId == NPCId; });
	EventHeap.Heapify(FNPCEventHeapPredicate());
	ScheduleNextEvent(NPCId);
}

void UNPCExistenceSubsystem::SetNPCStateFlag(const FGuid& NPCId, FName FlagName, int32 Value)
{
	FNPCRecord* Record = GetNPCRecordMutable(NPCId);
	if (Record)
	{
		Record->SetStateFlag(FlagName, Value);
		OnNPCStateChanged.Broadcast(NPCId, *Record);
	}
}

int32 UNPCExistenceSubsystem::GetNPCStateFlag(const FGuid& NPCId, FName FlagName) const
{
	const FNPCRecord* Record = GetNPCRecord(NPCId);
	return Record ? Record->GetStateFlag(FlagName) : 0;
}

void UNPCExistenceSubsystem::SetNPCActive(const FGuid& NPCId, bool bActive)
{
	FNPCRecord* Record = GetNPCRecordMutable(NPCId);
	if (Record && Record->bIsActive != bActive)
	{
		Record->bIsActive = bActive;
		OnNPCStateChanged.Broadcast(NPCId, *Record);

		if (bActive)
		{
			FastForwardToNow(NPCId);
		}
	}
}

bool UNPCExistenceSubsystem::IsNPCActive(const FGuid& NPCId) const
{
	const FNPCRecord* Record = GetNPCRecord(NPCId);
	return Record ? Record->bIsActive : false;
}

void UNPCExistenceSubsystem::RegisterAnchor(ANPCAnchorActor* Anchor)
{
	if (!Anchor || Anchor->AnchorId.IsNone())
	{
		return;
	}

	FNPCAnchorData Data;
	Data.AnchorId = Anchor->AnchorId;
	Data.Transform = Anchor->GetAnchorTransform();
	Data.AnchorTags = Anchor->AnchorTags;
	Data.bIsValid = Anchor->bIsActive;

	AnchorRegistry.Add(Anchor->AnchorId, Data);

	UE_LOG(LogTemp, Verbose, TEXT("Registered anchor: %s"), *Anchor->AnchorId.ToString());
}

void UNPCExistenceSubsystem::UnregisterAnchor(FName AnchorId)
{
	AnchorRegistry.Remove(AnchorId);
}

bool UNPCExistenceSubsystem::GetAnchorTransform(FName AnchorId, FTransform& OutTransform) const
{
	const FNPCAnchorData* Data = AnchorRegistry.Find(AnchorId);
	if (Data && Data->bIsValid)
	{
		OutTransform = Data->Transform;
		return true;
	}
	return false;
}

TArray<FName> UNPCExistenceSubsystem::GetAllAnchorIds() const
{
	TArray<FName> Ids;
	AnchorRegistry.GetKeys(Ids);
	return Ids;
}

TArray<FNPCSpatialQueryResult> UNPCExistenceSubsystem::FindNPCsInRadius(const FVector& Location, float Radius, bool bActiveOnly) const
{
	TArray<FNPCSpatialQueryResult> Results;
	const float RadiusSquared = FMath::Square(Radius);
	const double CurrentTime = GetCurrentGameTime();

	for (const auto& Pair : NPCRecords)
	{
		const FNPCRecord& Record = Pair.Value;

		if (bActiveOnly && !Record.bIsActive)
		{
			continue;
		}

		const FTransform Transform = EvaluateTransformAtTime(Pair.Key, CurrentTime);
		const float DistanceSquared = FVector::DistSquared(Location, Transform.GetLocation());

		if (DistanceSquared <= RadiusSquared)
		{
			FNPCSpatialQueryResult Result;
			Result.NPCId = Pair.Key;
			Result.Distance = FMath::Sqrt(DistanceSquared);
			Result.Transform = Transform;
			Results.Add(Result);
		}
	}

	// Sort by distance
	Results.Sort([](const FNPCSpatialQueryResult& A, const FNPCSpatialQueryResult& B)
	{
		return A.Distance < B.Distance;
	});

	return Results;
}

bool UNPCExistenceSubsystem::FindNearestNPC(const FVector& Location, float MaxRadius, bool bActiveOnly, FNPCSpatialQueryResult& OutResult) const
{
	TArray<FNPCSpatialQueryResult> Results = FindNPCsInRadius(Location, MaxRadius, bActiveOnly);
	if (Results.Num() > 0)
	{
		OutResult = Results[0];
		return true;
	}
	return false;
}

void UNPCExistenceSubsystem::ProcessPendingEvents()
{
	const double CurrentTime = GetCurrentGameTime();

	while (EventHeap.Num() > 0 && EventHeap[0].Time <= CurrentTime)
	{
		FNPCEvent Event = EventHeap[0];
		EventHeap.HeapPop(Event, FNPCEventHeapPredicate());
		ProcessNPCEvent(Event);
	}
}

TArray<FNPCRecord> UNPCExistenceSubsystem::GetAllRecordsForSave() const
{
	TArray<FNPCRecord> Records;
	NPCRecords.GenerateValueArray(Records);
	return Records;
}

void UNPCExistenceSubsystem::LoadRecordsFromSave(const TArray<FNPCRecord>& Records)
{
	for (const FNPCRecord& Record : Records)
	{
		if (NPCRecords.Contains(Record.NPCId))
		{
			NPCRecords[Record.NPCId] = Record;
			ScheduleNextEvent(Record.NPCId);
		}
	}
}

FNPCPlan UNPCExistenceSubsystem::BuildPlanForNPC(const FGuid& NPCId, int32 Season, int32 DayOfWeek) const
{
	const UNPCDefinition* Definition = GetNPCDefinition(NPCId);
	if (!Definition)
	{
		return FNPCPlan();
	}

	// Load schedule asset
	UNPCScheduleAsset* Schedule = Definition->ScheduleAsset.LoadSynchronous();
	if (!Schedule)
	{
		// Return default plan
		FNPCPlan DefaultPlan;
		FNPCPlanSegment DefaultSegment;
		DefaultSegment.SegmentType = ENPCSegmentType::IdleAtAnchor;
		DefaultSegment.StartMinute = 0;
		DefaultSegment.EndMinute = 1440;
		DefaultSegment.AnchorId = Definition->HomeAnchorId;
		DefaultPlan.Segments.Add(DefaultSegment);
		return DefaultPlan;
	}

	// Get NPC's current tags (could be expanded to include quest state, etc.)
	FGameplayTagContainer CurrentTags = Definition->Tags;

	return Schedule->BuildDailyPlan(CurrentTags, Season, DayOfWeek);
}

void UNPCExistenceSubsystem::ScheduleNextEvent(const FGuid& NPCId)
{
	const FNPCRecord* Record = GetNPCRecord(NPCId);
	if (!Record || !Record->bIsActive || !GameClock)
	{
		return;
	}

	const FNPCPlanSegment* Segment = Record->GetCurrentSegment();
	if (!Segment)
	{
		return;
	}

	// Calculate when this segment ends
	const int32 CurrentMinute = GetCurrentMinuteOfDay();
	int32 MinutesUntilEnd = Segment->EndMinute - CurrentMinute;
	if (MinutesUntilEnd <= 0)
	{
		MinutesUntilEnd += 1440; // Wrap to next day
	}

	// Convert to game time seconds
	// Assuming 1 game minute = 1 real second at TimeScale 1.0
	const double SecondsUntilEnd = MinutesUntilEnd * 60.0; // Game seconds
	const double EventTime = GetCurrentGameTime() + SecondsUntilEnd;

	FNPCEvent Event;
	Event.Time = EventTime;
	Event.NPCId = NPCId;
	Event.EventType = ENPCEventType::SegmentBoundary;

	EventHeap.HeapPush(Event, FNPCEventHeapPredicate());
}

void UNPCExistenceSubsystem::ProcessNPCEvent(const FNPCEvent& Event)
{
	switch (Event.EventType)
	{
	case ENPCEventType::SegmentBoundary:
		AdvanceToNextSegment(Event.NPCId);
		break;

	case ENPCEventType::ForcedReplan:
		InvalidatePlanForNPC(Event.NPCId);
		break;

	case ENPCEventType::MicroUpdate:
		// Handle micro-wander updates for near NPCs
		break;

	default:
		break;
	}
}

void UNPCExistenceSubsystem::AdvanceToNextSegment(const FGuid& NPCId)
{
	FNPCRecord* Record = GetNPCRecordMutable(NPCId);
	if (!Record)
	{
		return;
	}

	const int32 OldIndex = Record->SegmentIndex;
	Record->SegmentIndex = (Record->SegmentIndex + 1) % FMath::Max(1, Record->CurrentPlan.Segments.Num());
	Record->SegmentStartTime = GetCurrentGameTime();

	OnNPCSegmentChanged.Broadcast(NPCId, OldIndex, Record->SegmentIndex);

	// Schedule next event
	ScheduleNextEvent(NPCId);
}

FTransform UNPCExistenceSubsystem::EvaluateIdleTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment) const
{
	FTransform Transform;
	if (GetAnchorTransform(Segment.AnchorId, Transform))
	{
		// Add small deterministic offset based on seed
		FRandomStream Random(Record.Seed);
		const float OffsetX = Random.FRandRange(-20.0f, 20.0f);
		const float OffsetY = Random.FRandRange(-20.0f, 20.0f);
		Transform.AddToTranslation(FVector(OffsetX, OffsetY, 0.0f));
		return Transform;
	}
	return Record.LastCommittedTransform;
}

FTransform UNPCExistenceSubsystem::EvaluateWalkTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment, double GameTime) const
{
	// Load route asset
	UNPCRouteAsset* Route = Cast<UNPCRouteAsset>(Segment.RouteAssetPath.TryLoad());
	if (!Route || !Route->IsValid())
	{
		return EvaluateIdleTransform(Record, Segment);
	}

	// Calculate time elapsed in this segment
	const double ElapsedTime = GameTime - Record.SegmentStartTime;

	// Get distance traveled
	const float Distance = Route->GetDistanceAtTime(static_cast<float>(ElapsedTime), Segment.Speed);

	return Route->GetTransformAtDistance(Distance);
}

FTransform UNPCExistenceSubsystem::EvaluateWorkTransform(const FNPCRecord& Record, const FNPCPlanSegment& Segment, double GameTime) const
{
	// Work is similar to idle but with optional micro-wander
	FTransform BaseTransform;
	if (!GetAnchorTransform(Segment.AnchorId, BaseTransform))
	{
		return Record.LastCommittedTransform;
	}

	// Add deterministic micro-wander based on time and seed
	FRandomStream Random(Record.Seed + static_cast<int32>(GameTime / 10.0));
	const float OffsetX = Random.FRandRange(-30.0f, 30.0f);
	const float OffsetY = Random.FRandRange(-30.0f, 30.0f);
	BaseTransform.AddToTranslation(FVector(OffsetX, OffsetY, 0.0f));

	return BaseTransform;
}

double UNPCExistenceSubsystem::GetCurrentGameTime() const
{
	return GameClock ? GameClock->GetGameTimeSeconds() : 0.0;
}

int32 UNPCExistenceSubsystem::GetCurrentMinuteOfDay() const
{
	if (!GameClock)
	{
		return 0;
	}
	return GameClock->GetCurrentHour() * 60 + GameClock->GetCurrentMinute();
}

void UNPCExistenceSubsystem::OnHourChanged(int32 NewHour)
{
	// Process any pending events
	ProcessPendingEvents();
}

void UNPCExistenceSubsystem::OnDayChanged(int32 NewDay, int32 NewSeason)
{
	// Rebuild all plans for the new day
	for (auto& Pair : NPCRecords)
	{
		Pair.Value.CurrentPlan = BuildPlanForNPC(Pair.Key, NewSeason, NewDay % 7);
		Pair.Value.SegmentIndex = 0;
		Pair.Value.SegmentStartTime = GetCurrentGameTime();
		ScheduleNextEvent(Pair.Key);
	}
}

void UNPCExistenceSubsystem::LoadNPCDefinitions()
{
	// Load NPC definitions via Asset Manager
	UAssetManager& AssetManager = UAssetManager::Get();

	TArray<FPrimaryAssetId> AssetIds;
	AssetManager.GetPrimaryAssetIdList(FPrimaryAssetType(TEXT("NPCDefinition")), AssetIds);

	for (const FPrimaryAssetId& AssetId : AssetIds)
	{
		FSoftObjectPath AssetPath = AssetManager.GetPrimaryAssetPath(AssetId);
		if (UNPCDefinition* Definition = Cast<UNPCDefinition>(AssetPath.TryLoad()))
		{
			RegisterNPCDefinition(Definition);
		}
	}
}
