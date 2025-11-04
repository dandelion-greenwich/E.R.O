// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiplayerSessionsSubsystem.h"
#include "OnlineSessionSettings.h"

UMultiplayerSessionsSubsystem::UMultiplayerSessionsSubsystem()
{
	//PrintString("MSS Constructor");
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
			SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this,
				&UMultiplayerSessionsSubsystem::OnCreateSessionComplete);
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
		return;
	}

	FName MySessionName = FName("ALT_F5_UE Session Name");

	// Checks if this session already exists, if it does then destroy it
	FNamedOnlineSession* ExistingSession = SessionInterface->GetNamedSession(MySessionName);
	if (ExistingSession)
	{
		FString Msg = FString::Printf(TEXT("Session with name %s already exists, destroying it"),
			* MySessionName.ToString());
		PrintString(Msg);
		SessionInterface->DestroySession(MySessionName);
		return;
	}
	
	FOnlineSessionSettings SessionSettings;
	SessionSettings.bAllowJoinInProgress = true;
	SessionSettings.bIsDedicated = false;
	SessionSettings.bShouldAdvertise = true;
	SessionSettings.NumPublicConnections = 2;
	SessionSettings.bUseLobbiesIfAvailable = true;
	SessionSettings.bUsesPresence = true;
	SessionSettings.bAllowJoinViaPresence = true;
	bool IsLan = false;
	if (OnlineSubSystem->GetSubsystemName() == "NULL")
	{
		IsLan = true; 
	}
	SessionSettings.bIsLANMatch = IsLan; // TRUE ONLY FOR NULL SUBSYSTEM!!! False for steam
	
	SessionInterface->CreateSession(0, MySessionName, SessionSettings);
}

void UMultiplayerSessionsSubsystem::FindServer(FString ServerName)
{
	PrintString("Find Server");
}

void UMultiplayerSessionsSubsystem::OnCreateSessionComplete(FName SessionName, bool WasSuccessful)
{
	PrintString(FString::Printf(TEXT("On Create Session Complete: %d"), WasSuccessful));

	if (WasSuccessful)
	{
		GetWorld()->ServerTravel("/Game/FirstPerson/Maps/FirstPersonMap?listen");
	}
}
