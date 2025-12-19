// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPCFrameworkEditor.h"

#define LOCTEXT_NAMESPACE "FNPCFrameworkEditorModule"

void FNPCFrameworkEditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory
	// The exact timing is specified in the .uplugin file per-module
	
	UE_LOG(LogTemp, Log, TEXT("NPCFrameworkEditor: Module started"));
	
	// TODO: Register custom property editors
	// TODO: Register asset validators
	// TODO: Register editor utilities
}

void FNPCFrameworkEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.
	// For modules that support dynamic reloading, we call this function before unloading the module.
	
	UE_LOG(LogTemp, Log, TEXT("NPCFrameworkEditor: Module shutdown"));
	
	// TODO: Unregister custom property editors
	// TODO: Unregister asset validators
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FNPCFrameworkEditorModule, NPCFrameworkEditor)
