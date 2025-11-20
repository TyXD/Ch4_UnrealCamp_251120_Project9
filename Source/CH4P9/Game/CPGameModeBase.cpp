// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/CPGameModeBase.h"
#include "CPGameStateBase.h"
#include "Player/CPPlayerController.h"
#include "Player/CPPlayerState.h"
#include "EngineUtils.h"


void ACPGameModeBase::OnPostLogin(AController* NewPlayer)
{
	Super::OnPostLogin(NewPlayer);
	
	ACPPlayerController* CPPlayerController = Cast<ACPPlayerController>(NewPlayer);
	if (IsValid(CPPlayerController) == true)
	{
		CPPlayerController->NotificationText = FText::FromString(TEXT("connected to the game server."));
		AllPlayerControllers.Add(CPPlayerController);	
		
		 ACPPlayerState* CPPS = CPPlayerController->GetPlayerState<ACPPlayerState>();
		if (IsValid(CPPS) == true)
		{
			CPPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());
		}
		ACPGameStateBase* CPGameStateBase = GetGameState<ACPGameStateBase>();
		if (IsValid(CPGameStateBase) == true)
		{
			CPGameStateBase->MulticastRPCBroadcastLoginMessage(CPPS->PlayerNameString);
		}
	}
}

FString ACPGameModeBase::GenerateSecretNumber()
{
	TArray<int32> Numbers;
	
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}
	
	FMath::RandInit(FDateTime::Now().GetTicks());
	Numbers = Numbers.FilterByPredicate([](int32 Num) { return Num > 0; });
	
	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);
		Result.Append(FString::FromInt(Numbers[Index]));
		Numbers.RemoveAt(Index);
	}
	
	return Result;
}

bool ACPGameModeBase::IsGuessNumberString(const FString& InNumberString)
{
	bool bCanPlay =false;
	
	do
	{
		if (InNumberString.Len() != 3)
		{
			break;
		}
		
		bool bIsUnique = true;
		TSet<TCHAR> UniqueDigits;
		for (TCHAR C : InNumberString)
		{
			if (FChar::IsDigit(C) == false || C == '0')
			{
				bIsUnique = false;
				break;
			}
			
			UniqueDigits.Add(C);
		}
		
		if (bIsUnique == false)
		{
			break;
		}
		
		bCanPlay = true;
	}while (false);
	
	return bCanPlay;
}

FString ACPGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	int32 StrikeCount = 0, BallCount = 0;
	
	for (int32 i = 0; i < 3; ++i)
	{
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else 
		{
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;				
			}
		}
	}

	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), StrikeCount, BallCount);
}

void ACPGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	
	SecretNumberString = GenerateSecretNumber();
}

void ACPGameModeBase::PrintChatMessageString(ACPPlayerController* InChattingPlayerController,
	const FString& InChatMessageString)
{
	ACPGameStateBase* CPGS = GetGameState<ACPGameStateBase>();
	if (IsValid(CPGS) == false)
	{
		return;
	}
	int Index = InChatMessageString.Len() - 3;
	FString GuestNameString = (Index >= 0) ? InChatMessageString.RightChop(Index) : TEXT("");
	
	bool bIsNumberString = IsGuessNumberString(GuestNameString);
	
	if (CPGS->bIsGameActive == false)
	{
		if (bIsNumberString == true)
		{
			StartGame(InChattingPlayerController);
			FString JudgeResultString = JudgeResult(SecretNumberString, GuestNameString);
			IncreaseGuessCount(InChattingPlayerController);

			for (const auto& CPPlayerController : AllPlayerControllers)
			{
				FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString;
				CPPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);
			}
			int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
			JudgeGame(InChattingPlayerController, StrikeCount);
            
			if (CPGS->bIsGameActive)
			{
				NextTurn();
			}
			return;
		}
		else
		{
			for (const auto& CPPlayerController : AllPlayerControllers)
			{
				CPPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
			}
			return;
		}
	}
	if (GamePlayers.Contains(InChattingPlayerController) == false)
	{
		for (const auto& CPPlayerController : AllPlayerControllers)
		{
			CPPlayerController->ClientRPCPrintChatMessageString(TEXT("[Spectator] ") + InChatMessageString);
		}
		return;
	}

	if (bIsNumberString == true)
	{
		ACPPlayerController* CurrentTurnPlayer = GamePlayers.IsValidIndex(CurrentTurnIndex) ? GamePlayers[CurrentTurnIndex] : nullptr;
        
		if (InChattingPlayerController == CurrentTurnPlayer)
		{
			FString JudgeResultString = JudgeResult(SecretNumberString, GuestNameString);
			IncreaseGuessCount(InChattingPlayerController);

			for (const auto& CPPlayerController : AllPlayerControllers)
			{
				FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString;
				CPPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);
			}

			int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
			JudgeGame(InChattingPlayerController, StrikeCount);

			if (CPGS->bIsGameActive)
			{
				NextTurn();
			}
		}
		else
		{

			for (const auto& CPPlayerController : AllPlayerControllers)
			{
				CPPlayerController->ClientRPCPrintChatMessageString(InChatMessageString + TEXT(" (Turn Ignored)"));
			}
		}
	}
	else
	{
		// 숫자가 아닌 일반 채팅 -> 그냥 보여줌
		for (const auto& CPPlayerController : AllPlayerControllers)
		{
			CPPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
		}
	}
}

void ACPGameModeBase::IncreaseGuessCount(ACPPlayerController* InChattingPlayerController)
{
	ACPPlayerState* CPPS = InChattingPlayerController->GetPlayerState<ACPPlayerState>();
	if (IsValid(CPPS) == true)
	{
		CPPS->CurrentGuessCount++;
	}
}

void ACPGameModeBase::ResetGame()
{
	ACPGameStateBase* CPGS = GetGameState<ACPGameStateBase>();
	if (IsValid(CPGS) == true)
	{
		CPGS->bIsGameActive = false;
		CPGS->CurrentTurnPlayerName = TEXT("");
		CPGS->RemainingTime = 0;
	}

	GetWorldTimerManager().ClearTimer(TurnTimerHandle);
	GamePlayers.Empty();
    
	SecretNumberString = GenerateSecretNumber();
    
	for (const auto& CPPlayerController : AllPlayerControllers)
	{
		ACPPlayerState* CPPS = CPPlayerController->GetPlayerState<ACPPlayerState>();
		if (IsValid(CPPS) == true)
		{
			CPPS->CurrentGuessCount = 0;
		}
	}
}

void ACPGameModeBase::JudgeGame(ACPPlayerController* InChattingPlayerController, int InStrikeCount)
{
	if (InStrikeCount == 3)
	{
		ACPPlayerState* CPPS = InChattingPlayerController->GetPlayerState<ACPPlayerState>();
		for (const auto& CPPlayerController : AllPlayerControllers)
		{
			if (IsValid(CPPS) == true)
			{
				FString CombinedMessageString = CPPS->PlayerNameString + TEXT(" has won the game");
				CPPlayerController->NotificationText = FText::FromString(CombinedMessageString);
				
				ResetGame();
			}
		}
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& CPPlayerController : AllPlayerControllers)
		{
			ACPPlayerState* CPPS = CPPlayerController->GetPlayerState<ACPPlayerState>();
			if (IsValid(CPPS) == true)
			{
				if (CPPS->CurrentGuessCount < CPPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}
		if (bIsDraw == true)
		{
			for (const auto& CPPlayerController : AllPlayerControllers)
			{
				CPPlayerController->NotificationText = FText::FromString(TEXT("Draw..."));
				
				ResetGame();
			}
		}
	}
	
}

void ACPGameModeBase::StartGame(ACPPlayerController* InGamePlayerControllers)
{
	ACPGameStateBase* CPGS = GetGameState<ACPGameStateBase>();
	if (IsValid(CPGS) == true)
	{
		GamePlayers = AllPlayerControllers;
		
		CPGS->bIsGameActive = true;
		
		for (auto& CPPlayerController : AllPlayerControllers)
		{
			CPPlayerController->NotificationText = FText::FromString(TEXT("Game started."));
			CPPlayerController->ClientRPCPrintChatMessageString(TEXT("[System] Game Started! Valid numbers will be judged."));
		}
		
		int32 FoundIndex = GamePlayers.Find(InGamePlayerControllers);
		CurrentTurnIndex = (FoundIndex != INDEX_NONE) ? FoundIndex : 0;
		
		StartTurn();
	}
}

void ACPGameModeBase::StartTurn()
{
	ACPGameStateBase* CPGS = GetGameState<ACPGameStateBase>();
	if (CPGS && GamePlayers.IsValidIndex(CurrentTurnIndex))
	{
		CPGS->RemainingTime = TurnTimeLimit;
        
		ACPPlayerState* CPPS = GamePlayers[CurrentTurnIndex]->GetPlayerState<ACPPlayerState>();
		if (CPPS)
		{
			CPGS->CurrentTurnPlayerName = CPPS->PlayerNameString;
			FString TurnMsg = FString::Printf(TEXT("--- [Turn Change] %s's Turn! (15 Sec) ---"), *CPPS->PlayerNameString);
			for(auto& CPPlayerController : AllPlayerControllers)
			{
				CPPlayerController->ClientRPCPrintChatMessageString(TurnMsg);
			}
		}
        
		GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ACPGameModeBase::OnTimerTick, 1.0f, true);
	}
}

void ACPGameModeBase::NextTurn()
{
	GetWorldTimerManager().ClearTimer(TurnTimerHandle);

	if (GamePlayers.Num() == 0) return;

	CurrentTurnIndex++;
	if (CurrentTurnIndex >= GamePlayers.Num())
	{
		CurrentTurnIndex = 0;
	}
    
	StartTurn();
}

void ACPGameModeBase::OnTimerTick()
{
	ACPGameStateBase* CPGS = GetGameState<ACPGameStateBase>();
	if (IsValid(CPGS) == true)
	{
		CPGS->RemainingTime--;

		if (CPGS->RemainingTime <= 0)
		{
			if (GamePlayers.IsValidIndex(CurrentTurnIndex))
			{
				IncreaseGuessCount(GamePlayers[CurrentTurnIndex]);
				
				JudgeGame(GamePlayers[CurrentTurnIndex], 0);
			}
			if (CPGS->bIsGameActive == true)
			{
				NextTurn();
			}
		}
	}
}
