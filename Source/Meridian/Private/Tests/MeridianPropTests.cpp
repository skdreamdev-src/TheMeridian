#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "UI/MeridianCredits.h"

/**
 * The asset pipeline's first imports (decision 0020): the original Blender props and the first free (CC0) asset. The
 * calibration cube proves the Blender-to-Unreal scale (exactly 1 m); the Poly Haven vase proves it against a third
 * party's published dimensions. Each prop has collision and real materials. Visual review is still the owner's (D1).
 */
namespace MeridianPropTest
{
	const UStaticMesh* Load(const TCHAR* Path)
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	FVector Size(const UStaticMesh* Mesh)
	{
		return Mesh->GetBoundingBox().GetSize();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianImportedPropsTest, "Meridian.Content.ImportedProps", MERIDIAN_TEST_FLAGS)
bool FMeridianImportedPropsTest::RunTest(const FString& Parameters)
{
	using namespace MeridianPropTest;
	const UStaticMesh* Cube = Load(TEXT("/Game/Props/Calibration/SM_CalibrationCube_1m.SM_CalibrationCube_1m"));
	const UStaticMesh* Gate = Load(TEXT("/Game/Props/Meridian/SM_MeridianGateRing.SM_MeridianGateRing"));
	const UStaticMesh* Vase = Load(TEXT("/Game/Props/PolyHaven/SM_CeramicVase04.SM_CeramicVase04"));
	if (!TestNotNull(TEXT("calibration cube imported"), Cube) || !TestNotNull(TEXT("gate ring imported"), Gate) || !TestNotNull(TEXT("vase imported"), Vase))
	{
		return false;
	}

	// Scale: the calibration cube is exactly one metre (Blender metres -> Unreal centimetres), pivot on the floor.
	TestTrue(*FString::Printf(TEXT("calibration cube is 100 cm on every side (%s)"), *Size(Cube).ToString()), Size(Cube).Equals(FVector(100.0), 0.5));
	TestEqual(TEXT("calibration cube stands on its pivot"), Cube->GetBoundingBox().Min.Z, 0.0, 0.5);
	// The gate as modelled: a 4.6 m ring with studs, on a plinth.
	const FVector GateSize = Size(Gate);
	const double Wide = FMath::Max(GateSize.X, GateSize.Y);
	const double Deep = FMath::Min(GateSize.X, GateSize.Y);
	TestTrue(*FString::Printf(TEXT("gate ring about 456 wide, 80 deep, 473 tall (%s)"), *GateSize.ToString()),
		FMath::IsNearlyEqual(Wide, 456.0, 3.0) && FMath::IsNearlyEqual(Deep, 80.0, 3.0) && FMath::IsNearlyEqual(GateSize.Z, 473.0, 3.0));
	// Third-party scale check: Poly Haven lists the vase as 183 x 182 x 342 mm.
	const FVector VaseSize = Size(Vase);
	TestTrue(*FString::Printf(TEXT("vase matches its published 18.3 x 18.2 x 34.2 cm (%s)"), *VaseSize.ToString()),
		FMath::IsNearlyEqual(VaseSize.Z, 34.2, 1.0) && FMath::IsNearlyEqual(FMath::Max(VaseSize.X, VaseSize.Y), 18.3, 1.0));

	// Collision: the Blender props bring their UCX_ proxies; the vase gets a generated simple shape.
	for (const UStaticMesh* Mesh : { Cube, Gate, Vase })
	{
		const UBodySetup* Body = Mesh->GetBodySetup();
		TestTrue(*FString::Printf(TEXT("%s has simple collision"), *Mesh->GetName()), Body && Body->AggGeom.GetElementCount() > 0);
		TestTrue(*FString::Printf(TEXT("%s has triangles"), *Mesh->GetName()), Mesh->GetNumTriangles(0) > 0);
		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
		{
			TestNotNull(*FString::Printf(TEXT("%s slot %s has a material"), *Mesh->GetName(), *Slot.MaterialSlotName.ToString()), Slot.MaterialInterface.Get());
		}
	}
	TestTrue(TEXT("the gate's UCX proxies came through (plinth, struts, ring segments)"), Gate->GetBodySetup()->AggGeom.GetElementCount() >= 18);
	TestEqual(TEXT("the gate has its three materials (bronze, stone, glow)"), Gate->GetStaticMaterials().Num(), 3);

	// The vase's material samples its three CC0 maps with the right settings.
	const UMaterial* VaseMaterial = Cast<UMaterial>(Vase->GetMaterial(0));
#if WITH_EDITORONLY_DATA
	if (TestNotNull(TEXT("vase uses M_CeramicVase04"), VaseMaterial))
	{
		TestEqual(TEXT("the material holds exactly its three samples (no stale nodes from a rebuild)"), VaseMaterial->GetExpressions().Num(), 3);
		const UMaterialEditorOnlyData* Inputs = VaseMaterial->GetEditorOnlyData();
		auto SampledTexture = [](const UMaterialExpression* Expression) -> FString
		{
			const UMaterialExpressionTextureSample* Sample = Cast<UMaterialExpressionTextureSample>(Expression);
			return Sample && Sample->Texture ? Sample->Texture->GetName() : FString();
		};
		TestEqual(TEXT("base colour samples the colour map"), SampledTexture(Inputs->BaseColor.Expression), FString(TEXT("T_CeramicVase04_BC")));
		TestEqual(TEXT("normal samples the normal map"), SampledTexture(Inputs->Normal.Expression), FString(TEXT("T_CeramicVase04_N")));
		TestEqual(TEXT("roughness samples the roughness map"), SampledTexture(Inputs->Roughness.Expression), FString(TEXT("T_CeramicVase04_R")));
	}
#else
	TestNotNull(TEXT("vase uses M_CeramicVase04"), VaseMaterial);
#endif
	const UTexture2D* Normal = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Props/PolyHaven/T_CeramicVase04_N.T_CeramicVase04_N"));
	const UTexture2D* Rough = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Props/PolyHaven/T_CeramicVase04_R.T_CeramicVase04_R"));
	TestTrue(TEXT("the normal map is a linear normal map"), Normal && Normal->CompressionSettings == TC_Normalmap && !Normal->SRGB);
	TestTrue(TEXT("the roughness map is linear"), Rough && !Rough->SRGB);
	return true;
}

namespace MeridianPropTest
{
	/** One CSV line into fields (quoted fields may hold commas; doubled quotes are a literal quote). */
	TArray<FString> SplitCsv(const FString& Line)
	{
		TArray<FString> Fields;
		FString Field;
		bool bQuoted = false;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR Ch = Line[Index];
			if (Ch == TEXT('"'))
			{
				if (bQuoted && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
				{
					Field.AppendChar(TEXT('"'));
					++Index;
				}
				else
				{
					bQuoted = !bQuoted;
				}
			}
			else if (Ch == TEXT(',') && !bQuoted)
			{
				Fields.Add(Field);
				Field.Reset();
			}
			else
			{
				Field.AppendChar(Ch);
			}
		}
		Fields.Add(Field);
		return Fields;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianCreditsTest, "Meridian.Content.CreditsCoverThirdParty", MERIDIAN_TEST_FLAGS)
bool FMeridianCreditsTest::RunTest(const FString& Parameters)
{
	FString All;
	for (const FText& Line : MeridianCredits::Lines())
	{
		All += Line.ToString() + TEXT("\n");
	}
	TestTrue(TEXT("the engine copyright notice"), All.Contains(TEXT("Unreal\u00AE Engine, Copyright")) && All.Contains(TEXT("Epic Games, Inc.")));
	TestTrue(TEXT("the trademark notice"), All.Contains(TEXT("is a trademark or registered trademark of Epic Games")));

	// Every downloaded, third-party asset in the register is credited by its creator, with its licence family.
	TArray<FString> Lines;
	if (!TestTrue(TEXT("asset register readable"), FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectDir() / TEXT("Docs/ASSET_REGISTER.csv")))))
	{
		return false;
	}
	const TArray<FString> Header = MeridianPropTest::SplitCsv(Lines[0]);
	const int32 CreatorAt = Header.IndexOfByKey(TEXT("Creator"));
	const int32 LicenseAt = Header.IndexOfByKey(TEXT("License"));
	const int32 SourceAt = Header.IndexOfByKey(TEXT("SourceFile"));
	const int32 IdAt = Header.IndexOfByKey(TEXT("AssetID"));
	int32 ThirdParty = 0;
	for (int32 Row = 1; Row < Lines.Num(); ++Row)
	{
		const TArray<FString> Fields = MeridianPropTest::SplitCsv(Lines[Row]);
		if (Fields.Num() < Header.Num() || Fields[SourceAt].IsEmpty() || Fields[SourceAt] == TEXT("NOT_DOWNLOADED")
			|| Fields[LicenseAt].Equals(TEXT("Project-original"), ESearchCase::IgnoreCase))
		{
			continue;
		}
		++ThirdParty;
		FString Creator = Fields[CreatorAt];
		Creator.Split(TEXT(" ("), &Creator, nullptr); // "Name (Poly Haven)" -> "Name"
		TestTrue(*FString::Printf(TEXT("%s: %s is credited"), *Fields[IdAt], *Creator), All.Contains(Creator));
		TestTrue(*FString::Printf(TEXT("%s: its licence (%s) is named"), *Fields[IdAt], *Fields[LicenseAt]), All.Contains(Fields[LicenseAt].Left(3)));
	}
	TestTrue(TEXT("the register has at least one downloaded third-party asset"), ThirdParty >= 1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
