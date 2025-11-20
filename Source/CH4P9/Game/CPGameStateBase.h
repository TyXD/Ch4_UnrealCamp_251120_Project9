// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CPGameStateBase.generated.h"

/**
 * 
 */
UCLASS()
class CH4P9_API ACPGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastLoginMessage(const FString& InNameString = FString(TEXT("XXXXXXX")));
	
	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
public:
	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bIsGameActive = false;
	
	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 RemainingTime;
	
	UPROPERTY(Replicated, BlueprintReadOnly)
	FString CurrentTurnPlayerName;
	
};
