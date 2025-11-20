# 

# 

# \## 📋 1. 프로젝트 요구사항 및 구현 내역

# 

# | 구분 | 요구사항 (Requirements) | 실제 구현 내용 (Implementation) |

# | :--- | :--- | :--- |

# | \*\*기본 룰\*\* | 1~9 사이 중복 없는 3자리 숫자 생성 및 판정(S/B/Out). | `GenerateSecretNumber`로 난수 생성, `JudgeResult`로 문자열 비교 및 판정 로직 구현. |

# | \*\*멀티플레이\*\* | 다수의 플레이어가 접속하여 채팅 및 게임 진행. | `PlayerController`의 RPC(Server/Client)를 활용한 채팅 시스템 구축. |

# | \*\*턴 시스템\*\* | \*\*(도전)\*\* 각 플레이어는 자신의 턴에만 정답을 입력 가능. | `ActivePlayers` 배열로 순서를 관리하며, 턴이 아닌 경우 입력을 무시하거나 일반 채팅으로 처리. |

# | \*\*시간 제한\*\* | \*\*(도전)\*\* 턴마다 제한 시간(15초)을 부여. | `GameMode`에서 `TimerManager`를 사용해 시간을 관리하고, `GameState`를 통해 모든 클라이언트에 동기화. |

# | \*\*게임 흐름\*\* | \*\*(기획)\*\* 2명 이상 접속 시 대기, 유효한 숫자 입력 시 게임 시작. | `bIsGameActive` 플래그를 사용. 대기 상태(`Waiting...`)와 게임 중 상태를 구분하여 로직 분기 처리. |

# | \*\*난입 처리\*\* | \*\*(기획)\*\* 게임 도중 들어온 유저는 다음 판까지 대기. | 진행 중인 게임의 `ActivePlayers` 목록에 없는 유저는 \*\*관전자(Spectator)\*\*로 분류하여 채팅만 가능. |

# | \*\*UI 동기화\*\* | 남은 시간과 현재 턴 정보를 실시간 표시. | `GameState`의 Replicated 변수(`RemainingTime`, `CurrentTurn`)를 UMG 위젯에 바인딩하여 실시간 갱신. |

# 

# ---

# 

# \## 🛠 2. 핵심 기능 구현 코드



# \### ① 게임 모드 \& 턴 관리

# 

# 서버의 심판 역할을 하는 `GameMode`에서 타이머를 돌리고, 시간이 다 되면 패널티를 부여한 뒤 턴을 넘깁니다.

# 

# \*\*\[CPGameModeBase.cpp] - 타이머 및 자동 턴 넘김\*\*



# ```cpp

# void ACPGameModeBase::OnTimerTick()

# {

# &nbsp;   ACPGameStateBase\* CPGS = GetGameState<ACPGameStateBase>();

# &nbsp;   if (IsValid(CPGS))

# &nbsp;   {

# &nbsp;       CPGS->RemainingTime--; // 시간 차감 (Replicated 변수라 클라이언트 UI 자동 갱신)

# 

# &nbsp;       // 시간 초과 시 처리

# &nbsp;       if (CPGS->RemainingTime <= 0)

# &nbsp;       {

# &nbsp;           if (GamePlayers.IsValidIndex(CurrentTurnIndex))

# &nbsp;           {

# &nbsp;               // 1. 기회 차감 (패널티)

# &nbsp;               IncreaseGuessCount(GamePlayers\[CurrentTurnIndex]);

# &nbsp;               

# &nbsp;               // 2. 게임 종료 여부 판단 (시간 초과는 정답 시도 0회로 간주)

# &nbsp;               JudgeGame(GamePlayers\[CurrentTurnIndex], 0);

# &nbsp;           }

# 

# &nbsp;           // 게임이 끝나지 않았다면 다음 턴으로

# &nbsp;           if (CPGS->bIsGameActive)

# &nbsp;           {

# &nbsp;               NextTurn();

# &nbsp;           }

# &nbsp;       }

# &nbsp;   }

# }

# ```

# 

# \### ② 입력 필터링 및 게임 시작

# 

# 채팅 입력이 들어왔을 때 \*\*게임 시작 트리거\*\*, \*\*턴 유효성 검사\*\*, \*\*관전자 채팅\*\*을 구분하여 처리합니다.

# 

# \*\*\[CPGameModeBase.cpp] - 채팅 및 정답 처리\*\*

# ```cpp

# void ACPGameModeBase::PrintChatMessageString(ACPPlayerController\* PC, const FString\& Msg)

# {

# &nbsp;   // ...

# 

# &nbsp;   // \[상황 1] 게임 대기 상태일 때

# &nbsp;   if (CPGS->bIsGameActive == false)

# &nbsp;   {

# &nbsp;       if (bIsNumberString) // 누군가 유효한 숫자를 입력하면

# &nbsp;       {

# &nbsp;           StartGame(PC); // 게임 시작! (현재 접속한 인원들로 게임을 진행)

# &nbsp;           // 판정 로직 진행 ...

# &nbsp;       }

# &nbsp;   }

# &nbsp;   // \[상황 2] 게임 진행 중일 때

# &nbsp;   else 

# &nbsp;   {

# &nbsp;       // 관전 처리: 참여자가 아니면 채팅만 가능

# &nbsp;       if (GamePlayers.Contains(PC) == false)

# &nbsp;       {

# &nbsp;           PC->ClientRPCPrintChatMessageString(TEXT("\[Spectator] ") + Msg);

# &nbsp;           return;

# &nbsp;       }

# 

# &nbsp;       // 턴 확인 로직

# &nbsp;       if (bIsNumberString)

# &nbsp;       {

# &nbsp;           if (PC == CurrentTurnPlayer) // 내 턴일 때만 판정

# &nbsp;           {

# &nbsp;               // 판정 및 NextTurn() 호출 ...

# &nbsp;           }

# &nbsp;           else // 내 턴이 아니면 무시

# &nbsp;           {

# &nbsp;                PC->ClientRPCPrintChatMessageString(Msg + TEXT(" (Turn Ignored)"));

# &nbsp;           }

# &nbsp;       }

# &nbsp;   }

# }

# ```

# 

# \### ③ UI 데이터 동기화

# 

# 네트워크 대역폭 최적화를 위해 매초 RPC를 쏘는 대신, `Replicated` 변수를 사용해 클라이언트가 스스로 UI를 갱신하도록 설계했습니다.

# 

# \*\*\[CPGameStateBase.h]\*\*

# ```cpp

# UPROPERTY(Replicated, BlueprintReadOnly)

# int32 RemainingTime; // 남은 시간

# 

# UPROPERTY(Replicated, BlueprintReadOnly)

# FString CurrentTurnPlayerName; // 현재 턴 플레이어 이름

# 

# UPROPERTY(Replicated, BlueprintReadOnly)

# bool bIsGameActive; // 게임 진행 여부

# ```

# 

# \*\*\[WBP\_NotificationText] (Blueprint Logic)\*\*

# \*   \*\*Text Binding:\*\* `GameState->bIsGameActive`가 `false`면 \*\*"Waiting..."\*\* 출력.

# \*   \*\*Text Binding:\*\* `true`면 `CurrentTurnPlayerName`과 내 이름을 비교하여 \*\*"YOUR TURN!"\*\* 또는 \*\*"PlayerN's Turn"\*\* 출력.

# 

# ---

# 

# \## 🎮 3. 게임 규칙 (Game Rules)

# 

# 1\.  \*\*대기실 (Lobby):\*\* 

# &nbsp;   \*   접속 시 "Waiting..." 상태가 됩니다.

# &nbsp;   \*   아무나 중복되지 않는 3자리 숫자(예: "123")를 입력하면 즉시 게임이 시작됩니다.

# 2\.  \*\*게임 진행 (In-Game):\*\*

# &nbsp;   \*   참가자들은 순서대로 돌아가며 턴을 가집니다.

# &nbsp;   \*   제한 시간(15초) 내에 숫자를 입력해야 합니다.

# &nbsp;   \*   시간 초과 시 기회(Life)가 1 차감되고 다음 사람에게 턴이 넘어갑니다.

# &nbsp;   \*   내 턴이 아닐 때 숫자를 입력하면 게임에 반영되지 않습니다.

# 3\.  \*\*승리 조건 (Win/Draw):\*\*

# &nbsp;   \*   \*\*3 Strike\*\*를 먼저 달성하면 승리합니다.

# &nbsp;   \*   모든 플레이어가 기회(3회)를 소진하면 \*\*무승부(Draw)\*\* 처리됩니다.

# 4\.  \*\*관전 (Spectating):\*\*

# &nbsp;   \*   게임 도중 접속한 유저는 관전자가 되며, 다음 게임(Reset 후)부터 참여할 수 있습니다.

# 

# ---

