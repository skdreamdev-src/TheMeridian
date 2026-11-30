#include "Game/MeridianDialogueSubsystem.h"
#include "Core/MeridianProfileAccess.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Save/MeridianSaveTypes.h"

namespace
{
	FMeridianResult ReportDialogue(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("Dialogue"), Operation, Result);
	}
}

FMeridianResult UMeridianDialogueSubsystem::StartDialogue(UMeridianDialogueDefinition* Dialogue)
{
	if (!Dialogue)
	{
		return ReportDialogue(TEXT("Start"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null dialogue")));
	}
	FMeridianDialogueSession NewSession;
	const FMeridianResult Result = MeridianDialogue::Start(NewSession, *Dialogue);
	if (!Result.IsOk())
	{
		return ReportDialogue(TEXT("Start"), Result);
	}
	Current = Dialogue;
	Session = NewSession;
	OnLineShown.Broadcast(Dialogue->DialogueId, Session.CurrentNodeId);
	return Result;
}

FMeridianResult UMeridianDialogueSubsystem::Advance()
{
	if (!IsRunning())
	{
		return ReportDialogue(TEXT("Advance"), FMeridianResult::Fail(EMeridianReason::DialogueNotRunning));
	}
	return AfterStep(MeridianDialogue::Advance(Session, *Current));
}

FMeridianResult UMeridianDialogueSubsystem::Choose(FName ChoiceId)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!IsRunning() || !Profile)
	{
		return ReportDialogue(TEXT("Choose"), FMeridianResult::Fail(Profile ? EMeridianReason::DialogueNotRunning : EMeridianReason::NoActiveProfile));
	}
	return AfterStep(MeridianDialogue::Choose(Session, *Current, ChoiceId, *Profile, FMeridianWorldStateRegistry::Project()));
}

FMeridianResult UMeridianDialogueSubsystem::ChooseIndex(int32 Index)
{
	const TArray<FName> Choices = GetAvailableChoices();
	if (!Choices.IsValidIndex(Index))
	{
		return ReportDialogue(TEXT("ChooseIndex"), FMeridianResult::Fail(EMeridianReason::DialogueChoiceUnavailable,
			FString::Printf(TEXT("choice %d of %d"), Index, Choices.Num())));
	}
	return Choose(Choices[Index]);
}

TArray<FName> UMeridianDialogueSubsystem::GetAvailableChoices() const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!IsRunning() || !Profile)
	{
		return {};
	}
	return MeridianDialogue::GetAvailableChoices(Session, *Current, *Profile, FMeridianWorldStateRegistry::Project());
}

const FMeridianDialogueNode* UMeridianDialogueSubsystem::GetCurrentNode() const
{
	return IsRunning() ? MeridianDialogue::GetCurrentNode(Session, *Current) : nullptr;
}

FMeridianSubtitle UMeridianDialogueSubsystem::GetCurrentSubtitle() const
{
	const FMeridianDialogueNode* Node = GetCurrentNode();
	if (!Node)
	{
		FMeridianSubtitle None;
		None.bVisible = false;
		return None;
	}
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return MeridianDialogue::MakeSubtitle(*Node, Profile ? Profile->Settings.Accessibility : FMeridianAccessibilitySettings());
}

FMeridianResult UMeridianDialogueSubsystem::AfterStep(const FMeridianResult& Result)
{
	if (!Result.IsOk())
	{
		return ReportDialogue(TEXT("Step"), Result);
	}
	const FName DialogueId = Current ? Current->DialogueId : NAME_None;
	if (Session.bRunning)
	{
		OnLineShown.Broadcast(DialogueId, Session.CurrentNodeId);
	}
	else
	{
		Current = nullptr;
		OnDialogueEnded.Broadcast(DialogueId);
	}
	return Result;
}
