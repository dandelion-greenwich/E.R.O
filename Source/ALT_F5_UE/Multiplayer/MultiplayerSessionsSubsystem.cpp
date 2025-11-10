// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiplayerSessionsSubsystem.h"
#include "Online/OnlineSessionNames.h"

UMultiplayerSessionsSubsystem::UMultiplayerSessionsSubsystem()
{
	//PrintString("MSS Constructor");

	CreateServerAfterDestroy = false;
	DestroyServerName = "";
	ServerNameTofind = "";
	MySessionName = FName("ALT_F5_UE Session Name");
	
	OnlineSubSystem = nullptr;
}

void UMultiplayerSessionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	//Super::Initialize(Collection);
	//PrintString("MSS Initialize");

	OnlineSubSystem = IOnlineSubsystem::Get();
	if (OnlineSubSystem)
	{
#if 1
		FName SubsystemName = OnlineSubSystem->GetSubsystemName();
		PrintString("Subsystem name is " + SubsystemName.ToString());
#endif
		
		SessionInterface = OnlineSubSystem->GetSessionInterface();
		if (SessionInterface)
		{
			PrintString("Session Interface is valid");

			// Binds function for OnCreateSessionCompleteDelegates 
			SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this,
				&UMultiplayerSessionsSubsystem::OnCreateSessionComplete);

			// Binds function for OnCreateSessionCompleteDelegates
			SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this,
				&UMultiplayerSessionsSubsystem::OnDestroySessionComplete);

			SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(this,
				&UMultiplayerSessionsSubsystem::OnFindSessionsComplete);

			SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(this,
				&UMultiplayerSessionsSubsystem::OnJoinSessionsComplete);
		}
	}
}

void UMultiplayerSessionsSubsystem::Deinitialize()
{
	//UE_LOG(LogTemp, Warning, TEXT("MSS Deinitialize"));
	//Super::Deinitialize();
}

// A debugging supportive function
// to not write every single time AddOnScreenDebugMessage 
void UMultiplayerSessionsSubsystem::PrintString(const FString& String) 
{
	if(GEngine)
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Cyan, String);
}

void UMultiplayerSessionsSubsystem::CreateServer(FString ServerName)
{
	PrintString("Create Server");

	if (ServerName.IsEmpty())
	{
		PrintString("Server Name cannot be empty");
		ServerCreateDel.Broadcast(false);
		return;
	}
	
	// Checks if this session already exists, if it does then destroy it
	FNamedOnlineSession* ExistingSession = SessionInterface->GetNamedSession(MySessionName);
	if (ExistingSession)
	{
		FString Msg = FString::Printf(TEXT("Session with name %s already exists, destroying it"),
			* MySessionName.ToString());
		PrintString(Msg);
		CreateServerAfterDestroy = true;
		DestroyServerName = ServerName;
		SessionInterface->DestroySession(MySessionName);
		return;
	}

	// Sets up settings for session
	FOnlineSessionSettings SessionSettings;
	SessionSettings.bAllowJoinInProgress = true;
	SessionSettings.bIsDedicated = false;
	SessionSettings.bShouldAdvertise = true;
	SessionSettings.NumPublicConnections = 2;
	SessionSettings.bUseLobbiesIfAvailable = true;
	SessionSettings.bUsesPresence = true;
	SessionSettings.bAllowJoinViaPresence = true;
	
	bool IsLAN = false;
	if (OnlineSubSystem->GetSubsystemName() == "NULL")
	{
		IsLAN = true; 
	}
	SessionSettings.bIsLANMatch = IsLAN; // TRUE ONLY FOR NULL SUBSYSTEM!!! False for steam
	SessionSettings.Set(FName("SERVER_NAME"), ServerName,
		EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	
	SessionInterface->CreateSession(0, MySessionName, SessionSettings);
}

void UMultiplayerSessionsSubsystem::FindServer(FString ServerName)
{
	PrintString("Find Server");

	if (ServerName.IsEmpty())
	{
		PrintString("Server Name cannot be empty");
		ServerJoinDel.Broadcast(false);
		return;	
	}

	SessionSearch = MakeShareable(new FOnlineSessionSearch());
	bool IsLAN = false;
	if (OnlineSubSystem->GetSubsystemName() == "NULL")
	{
		IsLAN = true; 
	}
	SessionSearch->bIsLanQuery = IsLAN;
	SessionSearch->MaxSearchResults = 9999;
	SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, // Search presence works for 5.5 but will be deprecated!!! 
		true, EOnlineComparisonOp::Equals);

	ServerNameTofind = ServerName;
	
	SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
}

void UMultiplayerSessionsSubsystem::OnCreateSessionComplete(FName SessionName, bool WasSuccessful)
{
	PrintString(FString::Printf(TEXT("On Create Session Complete: %d"), WasSuccessful));
	ServerCreateDel.Broadcast(WasSuccessful);
	
	if (WasSuccessful)
	{
		GetWorld()->ServerTravel("/Game/FirstPerson/Maps/FirstPersonMap?listen"); // Later needs replacement for an actual map
	}
}

void UMultiplayerSessionsSubsystem::OnDestroySessionComplete(FName SessionName, bool WasSuccessful)
{
	FString Msg = FString::Printf(TEXT("On Destroy Session Name %s Complete: %d"),
		*SessionName.ToString(), WasSuccessful);
	PrintString(Msg);

	if (CreateServerAfterDestroy)
	{
		CreateServerAfterDestroy = false;
		CreateServer(DestroyServerName);  
	}
}

void UMultiplayerSessionsSubsystem::OnFindSessionsComplete(bool WasSuccessful)
{
	PrintString(FString::Printf(TEXT("On Find Session Complete: %d"), WasSuccessful));

	if (!WasSuccessful) return;
	if(ServerNameTofind.IsEmpty()) return;
	
	// Searches through all results of session search
	TArray<FOnlineSessionSearchResult> Results = SessionSearch->SearchResults;
	FOnlineSessionSearchResult* CorrectResult = 0;
	if (Results.Num() > 0)
	{
		FString Msg = FString::Printf(TEXT("%d sessions found"), Results.Num());
		PrintString(Msg);

		for (FOnlineSessionSearchResult Result : Results)
		{
			if (Result.IsValid())
			{
				FString ServerName = "No-name";
				Result.Session.SessionSettings.Get(FName("SERVER_NAME"), ServerName  );

				if (ServerName.Equals(ServerNameTofind))
				{
					CorrectResult = &Result;
					FString Msg2 = FString::Printf(TEXT("Found server with name: %s"), *ServerName);
					PrintString(Msg2);
					break;
				}
			}
		}
		if (CorrectResult)
		{
			CorrectResult->Session.SessionSettings.bUsesPresence = true;
			CorrectResult->Session.SessionSettings.bUseLobbiesIfAvailable = true;
			SessionInterface->JoinSession(0, MySessionName, *CorrectResult);
		}
		else
		{
			PrintString(FString::Printf(TEXT("Couldn't find server with name: %s"), *ServerNameTofind));
			ServerNameTofind = "";
			ServerJoinDel.Broadcast(false);
		}
	}
	else
	{
		PrintString("Zero sessions found");
		ServerJoinDel.Broadcast(false);
	}
}

void UMultiplayerSessionsSubsystem::OnJoinSessionsComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	ServerJoinDel.Broadcast(Result == EOnJoinSessionCompleteResult::Success);
	if (Result == EOnJoinSessionCompleteResult::Success)
	{
		FString Msg = FString::Printf(TEXT("Succsefully joined session %s"), *SessionName.ToString());
		PrintString(Msg);

		FString Adress = "";
		bool Success = SessionInterface->GetResolvedConnectString(SessionName, Adress);
		if (Success)
		{
			PrintString(FString::Printf(TEXT("Adress: %s"), *Adress));
			APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
			if (PlayerController)
			{
				PlayerController->ClientTravel(Adress, TRAVEL_Absolute);
			}
		}
		else
		{
			PrintString("GetResolvedConnectString returned false!");
		}
	}
	else
	{
		PrintString(FString::Printf(TEXT("On JoinSession Complete Failed, the state is: %s"),
			LexToString(Result)));
	}
}

