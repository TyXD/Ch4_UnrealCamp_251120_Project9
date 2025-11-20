// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/CPGameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Player/CPPlayerController.h"
#include "Net/UnrealNetwork.h"



void ACPGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
	if (HasAuthority() == false)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (IsValid(PC) == true)
		{
			ACPPlayerController* CPPC = Cast<ACPPlayerController>(PC);
			if (IsValid(CPPC) == true)
			{
				FString NotificationString = InNameString + TEXT(" has joined the game.");
				CPPC->PrintChatMessageString(NotificationString);
			}
		}
	}
}

void ACPGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, bIsGameActive);
	DOREPLIFETIME(ThisClass, RemainingTime);
	DOREPLIFETIME(ThisClass, CurrentTurnPlayerName);
}
