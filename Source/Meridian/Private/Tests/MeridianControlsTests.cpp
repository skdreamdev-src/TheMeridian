#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Game/MeridianControls.h"
#include "Game/MeridianInputConfig.h"
#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianRebindTest, "Meridian.Controls.RebindingIsSafe", MERIDIAN_TEST_FLAGS)
bool FMeridianRebindTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianControls;
	FMeridianControlSettings Controls;
	FText Message;

	TestEqual(TEXT("defaults: interact is E"), KeyFor(Controls, TEXT("Interact")), EKeys::E);
	TestEqual(TEXT("defaults: gamepad jump is the bottom face button"), KeyFor(Controls, TEXT("PadJump")), EKeys::Gamepad_FaceButton_Bottom);
	ExpectResult(*this, TEXT("defaults are valid"), Validate(Controls), EMeridianReason::None);

	ExpectResult(*this, TEXT("interact to F"), Rebind(Controls, TEXT("Interact"), EKeys::F, Message), EMeridianReason::None);
	TestEqual(TEXT("interact is now F"), KeyFor(Controls, TEXT("Interact")), EKeys::F);
	TestTrue(TEXT("and says so"), Message.ToString().Contains(TEXT("Interact")));

	// Taking a key another action uses swaps them: nothing is ever left unbound.
	ExpectResult(*this, TEXT("jump to F (interact's key)"), Rebind(Controls, TEXT("Jump"), EKeys::F, Message), EMeridianReason::None);
	TestEqual(TEXT("jump is F"), KeyFor(Controls, TEXT("Jump")), EKeys::F);
	TestEqual(TEXT("interact took jump's old key"), KeyFor(Controls, TEXT("Interact")), EKeys::SpaceBar);
	TestTrue(TEXT("the swap is reported"), Message.ToString().Contains(TEXT("moved to")));
	ExpectResult(*this, TEXT("still valid: no key used twice"), Validate(Controls), EMeridianReason::None);

	// Refusals change nothing.
	ExpectResult(*this, TEXT("Escape is reserved for menus"), Rebind(Controls, TEXT("Interact"), EKeys::Escape, Message), EMeridianReason::InvalidArgument);
	ExpectResult(*this, TEXT("dialogue choice keys are reserved"), Rebind(Controls, TEXT("Interact"), EKeys::One, Message), EMeridianReason::InvalidArgument);
	ExpectResult(*this, TEXT("the mouse axis is reserved for looking"), Rebind(Controls, TEXT("Jump"), EKeys::MouseX, Message), EMeridianReason::InvalidArgument);
	ExpectResult(*this, TEXT("a gamepad button cannot drive a keyboard slot"), Rebind(Controls, TEXT("Jump"), EKeys::Gamepad_FaceButton_Top, Message), EMeridianReason::InvalidArgument);
	ExpectResult(*this, TEXT("a keyboard key cannot drive a gamepad slot"), Rebind(Controls, TEXT("PadJump"), EKeys::G, Message), EMeridianReason::InvalidArgument);
	ExpectResult(*this, TEXT("unknown slots are refused"), Rebind(Controls, TEXT("Pause"), EKeys::P, Message), EMeridianReason::InvalidArgument);
	TestEqual(TEXT("refusals left interact unchanged"), KeyFor(Controls, TEXT("Interact")), EKeys::SpaceBar);

	// A hand-edited save with a duplicate or reserved key is invalid.
	FMeridianControlSettings Broken;
	Broken.KeyBindings.Add(TEXT("Jump"), EKeys::E); // E is still Interact's default
	ExpectResult(*this, TEXT("duplicate key rejected"), Validate(Broken), EMeridianReason::SaveValidationFailed);
	Broken.KeyBindings.Reset();
	Broken.KeyBindings.Add(TEXT("Jump"), EKeys::Escape);
	ExpectResult(*this, TEXT("reserved key rejected"), Validate(Broken), EMeridianReason::SaveValidationFailed);

	// The mapping context follows the bindings.
	UMeridianInputConfig* Input = UMeridianInputConfig::Get();
	Input->ApplyBindings(Controls);
	TestTrue(TEXT("context: interact on Space Bar"), Input->KeysFor(Input->Interact).Contains(EKeys::SpaceBar));
	TestFalse(TEXT("context: E no longer interacts"), Input->KeysFor(Input->Interact).Contains(EKeys::E));
	TestTrue(TEXT("context: pause stays on Escape"), Input->KeysFor(Input->Pause).Contains(EKeys::Escape));
	ResetToDefaults(Controls);
	Input->ApplyBindings(Controls);
	TestTrue(TEXT("reset: interact back on E"), Input->KeysFor(Input->Interact).Contains(EKeys::E));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianPaletteTest, "Meridian.Controls.HudColoursStayDistinct", MERIDIAN_TEST_FLAGS)
bool FMeridianPaletteTest::RunTest(const FString& Parameters)
{
	auto Luma = [](const FLinearColor& Colour) { return 0.2126f * Colour.R + 0.7152f * Colour.G + 0.0722f * Colour.B; };
	for (const EMeridianColourVision Vision : { EMeridianColourVision::Standard, EMeridianColourVision::RedGreen, EMeridianColourVision::BlueYellow })
	{
		const FString Name = StaticEnum<EMeridianColourVision>()->GetNameStringByValue(static_cast<int64>(Vision));
		const FLinearColor Calm = MeridianHudPalette::Signal(EMeridianHudSignal::Calm, Vision);
		const FLinearColor Caution = MeridianHudPalette::Signal(EMeridianHudSignal::Caution, Vision);
		const FLinearColor Danger = MeridianHudPalette::Signal(EMeridianHudSignal::Danger, Vision);
		TestFalse(*(Name + TEXT(": calm and danger differ")), Calm.Equals(Danger, 0.05f));
		TestFalse(*(Name + TEXT(": caution and danger differ")), Caution.Equals(Danger, 0.05f));
		if (Vision != EMeridianColourVision::Standard)
		{
			// Colour-vision sets also separate calm from danger by lightness, which survives any hue confusion.
			TestTrue(*(Name + TEXT(": calm and danger differ in lightness")), FMath::Abs(Luma(Calm) - Luma(Danger)) > 0.1f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveV3Test, "Meridian.Save.V2ToV3AddsControls", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveV3Test::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	FMeridianSaveData V2 = MeridianSave::MakeNewProfile(TEXT("Older"));
	V2.SchemaVersion = 2;
	V2.Settings.Accessibility.TextScale = 1.5f;                               // existed in v2 -> keep
	V2.Settings.Controls.KeyBindings.Add(TEXT("Jump"), EKeys::Escape);        // v3 field: junk -> defaults
	V2.Settings.Accessibility.ColourVision = EMeridianColourVision::BlueYellow; // v3 field -> default
	V2.Settings.Accessibility.bHighContrastHud = true;                         // v3 field -> default
	ExpectResult(*this, TEXT("v2 -> v3"), MeridianSave::Migrate(V2), EMeridianReason::None);
	TestEqual(TEXT("now current"), V2.SchemaVersion, MeridianSave::CurrentSchemaVersion);
	TestEqual(TEXT("current is 3"), MeridianSave::CurrentSchemaVersion, 3);
	TestEqual(TEXT("v2 text scale kept"), V2.Settings.Accessibility.TextScale, 1.5f);
	TestEqual(TEXT("controls start at the defaults"), V2.Settings.Controls.KeyBindings.Num(), 0);
	TestEqual(TEXT("standard colours"), V2.Settings.Accessibility.ColourVision, EMeridianColourVision::Standard);
	TestFalse(TEXT("high contrast off"), V2.Settings.Accessibility.bHighContrastHud);
	ExpectResult(*this, TEXT("the migrated save validates"), MeridianSave::Validate(V2), EMeridianReason::None);

	// Round trip: remapped controls and colour vision survive encode/decode.
	FMeridianSaveData V3 = MeridianSave::MakeNewProfile(TEXT("Current"));
	FText Message;
	MeridianControls::Rebind(V3.Settings.Controls, TEXT("Interact"), EKeys::F, Message);
	V3.Settings.Accessibility.ColourVision = EMeridianColourVision::RedGreen;
	TArray<uint8> Bytes;
	ExpectResult(*this, TEXT("encode"), MeridianSave::Encode(V3, Bytes), EMeridianReason::None);
	FMeridianSaveData Back;
	ExpectResult(*this, TEXT("decode"), MeridianSave::Decode(Bytes, Back), EMeridianReason::None);
	TestEqual(TEXT("interact remap kept"), MeridianControls::KeyFor(Back.Settings.Controls, TEXT("Interact")), EKeys::F);
	TestEqual(TEXT("colour vision kept"), Back.Settings.Accessibility.ColourVision, EMeridianColourVision::RedGreen);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
