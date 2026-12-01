#include "Game/MeridianEpilogue.h"
#include "Save/MeridianSaveTypes.h"
#include "World/MeridianWorldStateTypes.h"

namespace MeridianEpilogue
{
	namespace
	{
		FName EnumState(const FMeridianSaveData& Profile, const TCHAR* Key)
		{
			FName Value;
			Profile.WorldProgress.WorldState.GetEnum(FMeridianWorldStateRegistry::Project(), Key, Value);
			return Value;
		}

		bool BoolState(const FMeridianSaveData& Profile, const TCHAR* Key)
		{
			bool bValue = false;
			Profile.WorldProgress.WorldState.GetBool(FMeridianWorldStateRegistry::Project(), Key, bValue);
			return bValue;
		}

		int32 IntState(const FMeridianSaveData& Profile, const TCHAR* Key, int32 Default)
		{
			int32 Value = Default;
			return Profile.WorldProgress.WorldState.GetInt(FMeridianWorldStateRegistry::Project(), Key, Value).IsOk() ? Value : Default;
		}

		FName Choice(const FMeridianSaveData& Profile, const TCHAR* Key)
		{
			const FName* Value = Profile.Narrative.ChoiceFlags.Find(Key);
			return Value ? *Value : NAME_None;
		}

		FText Line(const TCHAR* Text)
		{
			return FText::FromString(Text);
		}
	}

	const TArray<FName>& EndingFamilies()
	{
		static const TArray<FName> Families = { TEXT("SeparatePaths"), TEXT("SharedThreshold"), TEXT("UnifiedControl") };
		return Families;
	}

	TArray<FText> Compose(const FMeridianSaveData& Profile)
	{
		TArray<FText> Lines;
		const FName Ending = EnumState(Profile, TEXT("Convergence_Choice"));
		// The ending family. Each costs something; none is presented as the single right answer.
		if (Ending == TEXT("SeparatePaths"))
		{
			Lines.Add(Line(TEXT("Separate Paths. The gates go quiet one by one. Each world keeps its own shape, its own dangers and its own songs. Travel is still possible, but rare and careful, and the Meridian becomes a lighthouse more than a crossroads.")));
		}
		else if (Ending == TEXT("SharedThreshold"))
		{
			Lines.Add(Line(TEXT("Shared Threshold. A door opens between the worlds, but only where both sides agree to it. It is slower than anyone hoped and it needs constant tending, but no world is made smaller to fit through it.")));
		}
		else if (Ending == TEXT("UnifiedControl"))
		{
			Lines.Add(Line(TEXT("Unified Control. The network holds steady, steered from the Meridian as the Cartographer intended. The fractures close and travel is safe, and every world now feels a hand on the wheel that is not its own.")));
		}
		else
		{
			return Lines; // undecided: no epilogue yet
		}

		// What the player changed, world by world (main-path outcomes and their own choices; no collectibles).
		if (BoolState(Profile, TEXT("Anchor_Echoes_Restored")) && BoolState(Profile, TEXT("Anchor_LastSignal_Restored")))
		{
			Lines.Add(Line(TEXT("The canopy city's Anchor still glows under its roots, and the rain-dark city keeps its trains running on a route no map shows.")));
		}
		// The chapter outcomes (decision 0016): what was protected in Echoes, where Last Signal's power went, the House's memory.
		const FName Archive = Choice(Profile, TEXT("Choice.W01.ArchivePriority"));
		if (Archive == TEXT("Preserved"))
		{
			Lines.Add(Line(TEXT("In Echoes, the sealed vaults stay dry, and the records wait where their people left them.")));
		}
		else if (Archive == TEXT("Extracted"))
		{
			Lines.Add(Line(TEXT("The star plate from Echoes' observatory rests in the Meridian's archive wing, and visitors come a long way to see it.")));
		}
		else if (Archive == TEXT("Stabilized"))
		{
			Lines.Add(Line(TEXT("Echoes' flooded chamber holds. One day the forest city's own descendants may walk its galleries again.")));
		}
		const FName District = Choice(Profile, TEXT("Choice.W02.DistrictPower"));
		if (District == TEXT("Survivors"))
		{
			Lines.Add(Line(TEXT("In Last Signal, lamps still hang between the market balconies, and the survivors' channel is never quiet.")));
		}
		else if (District == TEXT("Gate"))
		{
			Lines.Add(Line(TEXT("Last Signal's district stayed dark so the Meridian's gate could hold, and its survivors learned to live by the relay's light.")));
		}
		if (EnumState(Profile, TEXT("House_MemoryThread_Resolved")) == TEXT("Resolved"))
		{
			Lines.Add(Choice(Profile, TEXT("Choice.W03.MemoryThread")) == TEXT("Preserved")
				? Line(TEXT("The House keeps its last memory. Its rooms hold their shape for the one who stayed, and a music box still plays upstairs."))
				: Line(TEXT("The House lets its last memory rest. Its rooms stay where you leave them now.")));
		}
		if (EnumState(Profile, TEXT("WildEarth_Corridor_Status")) == TEXT("Restored"))
		{
			Lines.Add(Line(TEXT("In Wild Earth the migration corridor stays open, and the herds use it every spring.")));
		}
		if (EnumState(Profile, TEXT("DeepBlue_Station_Status")) == TEXT("Restored"))
		{
			Lines.Add(Line(TEXT("Deep Blue's station keeps listening to the singing in the trench.")));
		}
		Lines.Add(IntState(Profile, TEXT("Train_Crew_Trust"), 3) >= 6
			? Line(TEXT("Mara's passengers run the last train as a crew, not as cargo."))
			: Line(TEXT("The last train still runs, though its passengers keep to themselves.")));
		const FName Reflection = Choice(Profile, TEXT("Choice.W07.Reflection"));
		if (Reflection == TEXT("Kept"))
		{
			Lines.Add(Line(TEXT("In Dreamwalker, the Cartographer's reflection keeps a door open for anyone who gets lost.")));
		}
		else if (Reflection == TEXT("Released"))
		{
			Lines.Add(Line(TEXT("In Dreamwalker, the Cartographer's reflection is at rest, and the mirror city shows only one sky.")));
		}
		const FName Basin = Choice(Profile, TEXT("Choice.W08.BasinPriority"));
		if (Basin == TEXT("Nests"))
		{
			Lines.Add(Line(TEXT("In the basin, the nests hatch behind the cordon you asked for.")));
		}
		else if (Basin == TEXT("Station"))
		{
			Lines.Add(Line(TEXT("In the basin, the field station sits on the ridge now, out of the herd's way.")));
		}
		else if (Basin == TEXT("Artifact"))
		{
			Lines.Add(Line(TEXT("In the basin, the time instrument sleeps under a shield, no longer drawing on the world around it.")));
		}
		if (Profile.Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.FirstFracture"))))
		{
			Lines.Add(Line(TEXT("And the oldest fracture, older than anyone's experiment, is finally on the map.")));
		}

		// The Meridian itself.
		if (Ending == TEXT("SeparatePaths"))
		{
			Lines.Add(Line(TEXT("The Meridian keeps one light burning in each gate, in case anyone ever needs to come home.")));
		}
		else if (Ending == TEXT("SharedThreshold"))
		{
			Lines.Add(Line(TEXT("The Meridian becomes a meeting place: a station between worlds, with a kettle always warm.")));
		}
		else
		{
			Lines.Add(Line(TEXT("The Meridian hums with the whole network's weight. Someone will always have to sit at its table.")));
		}
		return Lines;
	}
}
