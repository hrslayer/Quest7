// Copyright Epic Games, Inc. All Rights Reserved.

#include "Quest7GameMode.h"
#include "Quest7Character.h"
#include "UObject/ConstructorHelpers.h"

AQuest7GameMode::AQuest7GameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
