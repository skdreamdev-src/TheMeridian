#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Core/MeridianResult.h"
#include "Interaction/MeridianInteractionTypes.h"
#include "MeridianInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UMeridianInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can inspect, collect, activate, talk to, operate, open or repair
 * (ProjectBrief/TECHNICAL/02_System_Contracts.md "Interactable"). Implementable in C++ or Blueprint.
 *
 * Implementers must provide CanInteract, GetInteractionPrompt and Interact: the engine-generated
 * defaults return false / an empty prompt / a default result, so an unimplemented target is simply
 * never focusable. GetInteractionPriority may be left at its default (0).
 */
class MERIDIAN_API IMeridianInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Meridian|Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Meridian|Interaction")
	FMeridianInteractionPrompt GetInteractionPrompt(AActor* Interactor) const;

	/** Higher wins when several targets are eligible (e.g. a story object over a generic pickup). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Meridian|Interaction")
	int32 GetInteractionPriority() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Meridian|Interaction")
	FMeridianResult Interact(AActor* Interactor);
};
