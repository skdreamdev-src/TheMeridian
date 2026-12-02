#include "Game/MeridianHUD.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Interaction/MeridianInteractable.h"
#include "Interaction/MeridianInteractionComponent.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveTypes.h"
#include "Dive/MeridianDiveActors.h"
#include "Vehicle/MeridianVehicle.h"
#include "Dream/MeridianGravityRoom.h"
#include "EngineUtils.h"
#include "Train/MeridianTrainTypes.h"
#include "Game/MeridianControls.h"
#include "Dream/MeridianDreamActors.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "Stealth/MeridianStealthSubsystem.h"
#include "UI/MeridianMenuSubsystem.h"

FString AMeridianHUD::SpeakerDisplayName(FName SpeakerId)
{
	FString Name = SpeakerId.ToString();
	Name.Split(TEXT("."), nullptr, &Name, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
	FString Spaced;
	for (int32 Index = 0; Index < Name.Len(); ++Index)
	{
		if (Index > 0 && FChar::IsUpper(Name[Index]) && !FChar::IsUpper(Name[Index - 1]))
		{
			Spaced.AppendChar(TEXT(' '));
		}
		Spaced.AppendChar(Name[Index]);
	}
	return Spaced;
}

float AMeridianHUD::DrawWrapped(const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale)
{
	const float Line = 22.0f * Scale;
	if (!Canvas || !GEngine)
	{
		return Y + Line;
	}
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "), true);
	FString Current;
	for (const FString& Word : Words)
	{
		const FString Candidate = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		Canvas->TextSize(GEngine->GetMediumFont(), Candidate, TextWidth, TextHeight, Scale, Scale);
		if (TextWidth > MaxWidth && !Current.IsEmpty())
		{
			DrawLine(Current, X, Y, Color, Scale);
			Y += Line;
			Current = Word;
		}
		else
		{
			Current = Candidate;
		}
	}
	if (!Current.IsEmpty())
	{
		DrawLine(Current, X, Y, Color, Scale);
		Y += Line;
	}
	return Y;
}

void AMeridianHUD::DrawLine(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	if (Canvas && GEngine)
	{
		// Every line sits on a dark plate so it reads over any floor (white text vanished on bright ground in the rendered
		// run); the high-contrast option makes the plate nearly opaque.
		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		Canvas->TextSize(GEngine->GetMediumFont(), Text, TextWidth, TextHeight, Scale, Scale);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, bHighContrast ? 0.85f : 0.4f), X - 6.0f, Y - 3.0f, TextWidth + 12.0f, TextHeight + 6.0f);
		DrawText(Text, Color, X, Y, GEngine->GetMediumFont(), Scale);
	}
}

void AMeridianHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const UGameInstance* GameInstance = GetGameInstance();
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!GameInstance || !Profile)
	{
		return;
	}
	// A menu (pause, settings, the epilogue) covers the game: the world HUD steps aside rather than bleeding through.
	if (const UMeridianMenuSubsystem* Menu = GameInstance->GetSubsystem<UMeridianMenuSubsystem>(); Menu && Menu->GetScreen() != EMeridianMenuScreen::None)
	{
		return;
	}
	const FMeridianAccessibilitySettings& Access = Profile->Settings.Accessibility;
	bHighContrast = Access.bHighContrastHud;
	auto Signal = [&Access](EMeridianHudSignal Kind) { return MeridianHudPalette::Signal(Kind, Access.ColourVision); };
	const FString InteractKey = MeridianControls::PromptFor(this, TEXT("Interact")).ToString();
	const FString AbilityKey = MeridianControls::PromptFor(this, TEXT("Ability")).ToString();
	const bool bPad = MeridianControls::IsGamepadInUse(this);
	const float Scale = FMath::Clamp(Access.TextScale, 0.5f, 2.0f);
	const float Line = 22.0f * Scale;
	const float Width = Canvas->ClipX;
	const float Height = Canvas->ClipY;

	// Tracked objective (top left).
	const UMeridianQuestSubsystem* Quests = GameInstance->GetSubsystem<UMeridianQuestSubsystem>();
	if (const UMeridianQuestDefinition* Quest = Quests->FindQuestDefinition(Profile->WorldProgress.TrackedQuestId))
	{
		float Y = 40.0f;
		DrawLine(Quest->Title.ToString(), 40.0f, Y, FLinearColor(1.0f, 0.85f, 0.4f), Scale);
		const FMeridianQuestRecord* Record = Profile->WorldProgress.QuestLog.Quests.Find(Quest->QuestId);
		if (Record && Quest->Stages.IsValidIndex(Record->StageIndex))
		{
			for (const FMeridianObjectiveDef& Objective : Quest->Stages[Record->StageIndex].Objectives)
			{
				const EMeridianObjectiveState State = Profile->WorldProgress.QuestLog.GetObjectiveState(Quest->QuestId, Objective.ObjectiveId);
				const bool bDone = State == EMeridianObjectiveState::Completed;
				Y += Line;
				DrawLine(FString::Printf(TEXT("%s %s%s"), bDone ? TEXT("[x]") : TEXT("[ ]"), *Objective.ObjectiveText.ToString(),
					Objective.bOptional ? TEXT(" (optional)") : TEXT("")), 52.0f, Y, bDone ? FLinearColor::Gray : FLinearColor::White, Scale);
			}
		}
	}

	const AMeridianCharacter* Character = Cast<AMeridianCharacter>(GetOwningPawn());
	// The top-right column: each readout goes under the one before (found overlapping on the first rendered run).
	const float RightX = Width - 380.0f * Scale;
	float RightY = 40.0f + Line * 1.5f;

	// Ability charges (top right).
	if (Character)
	{
		if (const UMeridianAbilityDefinition* Ability = Character->GetCurrentWorldAbility())
		{
			const FString Status = Ability->MaxCharges > 0
				? FString::Printf(TEXT("%s [%s]  charges %d/%d"), *Ability->DisplayName.ToString(), *AbilityKey, Character->Abilities->GetCharges(Ability->AbilityId), Ability->MaxCharges)
				: FString::Printf(TEXT("%s [%s]"), *Ability->DisplayName.ToString(), *AbilityKey);
			DrawLine(Status, Width - 380.0f * Scale, 40.0f, FLinearColor(0.6f, 0.85f, 1.0f), Scale);
		}
	}

	// Security readout (top right, under the ability): readable detection state, never hidden (02_Last_Signal.md).
	if (const UMeridianStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UMeridianStealthSubsystem>(); Stealth && Stealth->HasSecurity())
	{
		float Suspicion = 0.0f;
		const EMeridianAlertState Alert = Stealth->GetHighestAlert(Suspicion);
		const float X = RightX;
		float Y = RightY;
		const TCHAR* Label = Alert == EMeridianAlertState::Alerted ? TEXT("DETECTED") : Alert == EMeridianAlertState::Suspicious ? TEXT("Suspicious") : TEXT("Hidden");
		const FLinearColor Color = Alert == EMeridianAlertState::Alerted ? Signal(EMeridianHudSignal::Danger)
			: Alert == EMeridianAlertState::Suspicious ? Signal(EMeridianHudSignal::Caution) : Signal(EMeridianHudSignal::Calm);
		FString Readout = TEXT("Security");
		for (const TWeakObjectPtr<AMeridianSecurityDetector>& Detector : Stealth->GetDetectors())
		{
			if (Detector.IsValid() && !Detector->ReadoutLabel.IsEmpty())
			{
				Readout = Detector->ReadoutLabel.ToString();
				break;
			}
		}
		DrawLine(FString::Printf(TEXT("%s: %s"), *Readout, Label), X, Y, Color, Scale);
		Y += Line;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), X, Y, 200.0f * Scale, 8.0f * Scale);
		DrawRect(Color, X, Y, 200.0f * Scale * Suspicion, 8.0f * Scale);
		Y += Line * 0.8f;
		for (const TWeakObjectPtr<AMeridianSignalNode>& Node : Stealth->GetNodes())
		{
			if (Node.IsValid() && Node->IsHijackActive())
			{
				DrawLine(FString::Printf(TEXT("%s  %.0f s"), *Node->GetEffectName().ToString(), FMath::CeilToFloat(Node->GetHijackRemaining())),
					X, Y, Signal(EMeridianHudSignal::Accent), Scale);
				Y += Line;
			}
		}
		RightY = Y + Line * 0.4f;
	}

	// Diving readout (top right): air with an honest time-left estimate, depth against the suit rating.
	if (const UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>(); Dive && Dive->HasWater() && Dive->GetState().bUnderwater)
	{
		const FMeridianDiveState& DiveState = Dive->GetState();
		const FMeridianDiveParams& DiveParams = Dive->GetParams();
		const float Fraction = DiveState.OxygenSeconds / DiveParams.MaxOxygenSeconds;
		const FLinearColor AirColor = Fraction > 0.5f ? Signal(EMeridianHudSignal::Calm) : Fraction > 0.25f ? Signal(EMeridianHudSignal::Caution) : Signal(EMeridianHudSignal::Danger);
		const float X = RightX;
		float Y = RightY;
		DrawLine(FString::Printf(TEXT("Air: about %.0f s at this depth"), MeridianDive::SecondsLeftAtDepth(DiveState, DiveParams)), X, Y, AirColor, Scale);
		Y += Line;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), X, Y, 200.0f * Scale, 8.0f * Scale);
		DrawRect(AirColor, X, Y, 200.0f * Scale * Fraction, 8.0f * Scale);
		Y += Line * 0.8f;
		const bool bTooDeep = DiveState.DepthMetres > DiveParams.SafeDepthMetres;
		DrawLine(FString::Printf(TEXT("Depth: %.0f m (suit %.0f m)"), DiveState.DepthMetres, DiveParams.SafeDepthMetres), X, Y,
			bTooDeep ? Signal(EMeridianHudSignal::Danger) : FLinearColor::White, Scale);
		RightY = Y + Line * 1.4f;
	}

	// A running time trial (top centre): the clock against the limit and the next gate.
	for (TActorIterator<AMeridianTimeTrial> It(GetWorld()); It; ++It)
	{
		if (It->IsRunning())
		{
			DrawLine(It->GetStatusText().ToString(), Width * 0.40f, 40.0f, FLinearColor(1.0f, 0.9f, 0.5f), Scale);
		}
	}

	// Vehicle readout (lower left) while driving: speed, limits, depth, tether.
	if (const AMeridianVehicle* Ride = Character ? Character->GetVehicle() : nullptr)
	{
		DrawLine(Ride->GetStatusText().ToString(), 40.0f, Height * 0.88f, FLinearColor(0.7f, 0.95f, 0.8f), Scale);
	}

	// Train power plan (top right) while in the Last Train's world with the train running.
	if (Profile->Train.bUnlocked && Profile->Player.CurrentWorldId == MeridianTags::World_W06_LastTrain)
	{
		RightY = DrawWrapped(MeridianTrain::Describe(MeridianTrain::GetPreset(Profile->Train)).ToString(), RightX, RightY, Width - RightX - 20.0f,
			FLinearColor(1.0f, 0.75f, 0.45f), Scale) + Line * 0.4f;
	}

	// Dream field state (top right) while inside a rule field, so the current rule is never a guess.
	if (const UMeridianDreamSubsystem* Dream = GetWorld()->GetSubsystem<UMeridianDreamSubsystem>(); Dream && Dream->HasFields() && Character)
	{
		const FName FieldId = Dream->FieldAt(Character->GetActorLocation());
		if (const FMeridianDreamFieldState* Field = FieldId.IsNone() ? nullptr : Dream->GetField(FieldId))
		{
			RightY = DrawWrapped(FString::Printf(TEXT("Dream field: %s%s"), *MeridianDream::Describe(*Field).ToString(), Field->bStabilized ? TEXT(" (at rest)") : TEXT("")),
				RightX, RightY, Width - RightX - 20.0f, FLinearColor(0.8f, 0.7f, 1.0f), Scale) + Line * 0.4f;
		}
	}

	// Feedback messages (upper centre).
	// Messages wrap so they never run into the top-right column or off the screen.
	float MessageY = Height * 0.18f;
	const float MessageX = Width * 0.30f;
	const float MessageWidth = FMath::Max(200.0f, RightX - MessageX - 24.0f);
	// At most the newest six, and never down into the interaction prompt (found on a rendered run: a burst of messages ran
	// under the prompt and off the screen). Every message stays readable in the Field Book's hub console.
	const TArray<FText> Messages = GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>()->GetActiveMessages();
	for (int32 Index = FMath::Max(0, Messages.Num() - 6); Index < Messages.Num() && MessageY < Height * 0.72f; ++Index)
	{
		MessageY = DrawWrapped(Messages[Index].ToString(), MessageX, MessageY, MessageWidth, FLinearColor::White, Scale) + Line * 0.25f;
	}

	// Dialogue: subtitle (if enabled) and choices (always shown, never timed).
	const UMeridianDialogueSubsystem* Dialogue = GameInstance->GetSubsystem<UMeridianDialogueSubsystem>();
	if (Dialogue->IsRunning())
	{
		const FMeridianSubtitle Subtitle = Dialogue->GetCurrentSubtitle();
		float Y = Height * 0.72f;
		if (Subtitle.bVisible)
		{
			const FString Speaker = Subtitle.bShowSpeakerLabel ? SpeakerDisplayName(Subtitle.SpeakerId) + TEXT(": ") : FString();
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, Subtitle.BackgroundOpacity), Width * 0.15f, Y - 6.0f, Width * 0.7f, Line + 12.0f);
			DrawLine(Speaker + Subtitle.Text.ToString(), Width * 0.17f, Y, FLinearColor::White, Scale * 1.1f);
		}
		Y += Line * 1.8f;
		const TArray<FName> Choices = Dialogue->GetAvailableChoices();
		const FMeridianDialogueNode* Node = Dialogue->GetCurrentNode();
		for (int32 Index = 0; Node && Index < Choices.Num(); ++Index)
		{
			const FMeridianDialogueChoice* Choice = Node->Choices.FindByPredicate([&](const FMeridianDialogueChoice& Each) { return Each.ChoiceId == Choices[Index]; });
			static const FKey PadChoices[] = { EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left };
			const FString ChoiceKey = bPad && Index < 4 ? MeridianControls::PromptName(PadChoices[Index]).ToString() : FString::FromInt(Index + 1);
			DrawLine(FString::Printf(TEXT("[%s] %s"), *ChoiceKey, Choice ? *Choice->Text.ToString() : *Choices[Index].ToString()),
				Width * 0.20f, Y, FLinearColor(1.0f, 0.9f, 0.6f), Scale);
			Y += Line;
		}
		if (Choices.Num() == 0)
		{
			DrawLine(FString::Printf(TEXT("[%s] Continue"), *InteractKey), Width * 0.20f, Y, FLinearColor::Gray, Scale);
		}
		return; // no interaction prompt during dialogue
	}

	// The Field Book's key (lower left), so the journal, inventory and map are never a secret.
	if (Character && !Character->GetVehicle())
	{
		DrawLine(FString::Printf(TEXT("[%s] Field Book"), *MeridianControls::PromptFor(this, TEXT("FieldBook")).ToString()), 40.0f, Height * 0.95f,
			FLinearColor(0.75f, 0.78f, 0.82f), Scale * 0.85f);
	}

	// Interaction prompt (lower centre).
	if (Character)
	{
		AActor* Focus = Character->Interaction->GetFocusedActor();
		if (Focus && Focus->Implements<UMeridianInteractable>())
		{
			const FMeridianInteractionPrompt Prompt = IMeridianInteractable::Execute_GetInteractionPrompt(Focus, const_cast<AMeridianCharacter*>(Character));
			DrawLine(FString::Printf(TEXT("[%s] %s  %s"), *InteractKey, *Prompt.ActionText.ToString(), *Prompt.TargetName.ToString()),
				Width * 0.42f, Height * 0.80f, FLinearColor::White, Scale);
		}
	}
}
