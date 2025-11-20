// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CPGameModeBase.generated.h"

class ACPPlayerController;
/**
 * 
 */
UCLASS()
class CH4P9_API ACPGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual void OnPostLogin(AController* NewPlayer) override;
	
	FString GenerateSecretNumber();
	
	bool IsGuessNumberString(const FString& InNumberString);
	
	FString JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString);
	
	virtual void BeginPlay() override;
	
	void PrintChatMessageString(ACPPlayerController* InChattingPlayerController, const FString& InChatMessageString);
	
	void IncreaseGuessCount(ACPPlayerController* InChattingPlayerController);
	
	void ResetGame();
	
	void JudgeGame(ACPPlayerController* InChattingPlayerController, int InStrikeCount);
	
	void StartGame(ACPPlayerController* InGamePlayerControllers);
	
	void StartTurn();
	void NextTurn();
	void OnTimerTick();
	
protected:
	FString SecretNumberString;
	
	TArray<TObjectPtr<ACPPlayerController>> AllPlayerControllers;
	
	TArray<TObjectPtr<ACPPlayerController>> GamePlayers;
	
	int32 CurrentTurnIndex = 0;
	const int32 TurnTimeLimit = 15;
	FTimerHandle TurnTimerHandle;
	
	
};
