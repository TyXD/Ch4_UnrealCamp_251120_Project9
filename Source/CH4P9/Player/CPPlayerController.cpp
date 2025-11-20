// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/CPPlayerController.h"
#include "UI/CPChatInput.h"
#include "kismet/KismetSystemLibrary.h"
#include "CH4P9.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Game/CPGameModeBase.h"
#include "CPPlayerState.h"
#include "Net/UnrealNetwork.h"

ACPPlayerController::ACPPlayerController()
{
	bReplicates = true;
}

void ACPPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (IsLocalController() == false)
	{
		return;
	}
	
	FInputModeUIOnly InputModeUIOnly;
	
	SetInputMode(InputModeUIOnly);
	
	if (IsValid(ChatInputWidgetClass) == true)
	{
		ChatInputWidgetInstance = CreateWidget<UCPChatInput>(this, ChatInputWidgetClass);
		if (IsValid(ChatInputWidgetInstance) == true)
		{
			ChatInputWidgetInstance->AddToViewport();
		}
	}
	
	if (IsValid(NotificationTextWidgetClass) == true)
	{
		NotificationTextWidgetInstance = CreateWidget<UUserWidget>(this, NotificationTextWidgetClass);
		if (IsValid(NotificationTextWidgetInstance) == true)
		{
			NotificationTextWidgetInstance->AddToViewport();
		}
	}
}

void ACPPlayerController::SetChatMessageString(const FString& InChatMessageString)
{
	ChatMessageString = InChatMessageString;

	if (IsLocalController() == true)
	{
		ACPPlayerState* CPPS = GetPlayerState<ACPPlayerState>();
		if (IsValid(CPPS) == true)
		{
			FString CombinedMessageString = CPPS->GetPlayerInfoString() + TEXT(": ") + InChatMessageString;
			ServerRPCPrintChatMessageString(CombinedMessageString);
		}
	}
}

void ACPPlayerController::PrintChatMessageString(const FString& InChatMessageString)
{
	CH4P9FunctionLibrary::MyPrintString(this, InChatMessageString, 10.f);
}

void ACPPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, NotificationText);
}

void ACPPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
	if (IsValid(GM) == true)
	{
		ACPGameModeBase* CPGM = Cast<ACPGameModeBase>(GM);
		if (IsValid(CPGM) == true)
		{
			CPGM->PrintChatMessageString(this, InChatMessageString);
		}
	}
}

void ACPPlayerController::ClientRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	PrintChatMessageString(InChatMessageString);
}
