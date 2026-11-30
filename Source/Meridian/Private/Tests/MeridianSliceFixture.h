#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/MeridianTestHelpers.h"
#include "Dev/MeridianSliceSpec.h"
#include "UObject/StrongObjectPtr.h"

/**
 * The Echoes vertical slice (Dev/MeridianSliceSpec.h, the same code that generates the real data
 * assets) built as transient objects and kept alive for the duration of a test.
 */
struct FMeridianSliceFixture : public FMeridianSliceContent
{
	FMeridianSliceFixture()
	{
		static_cast<FMeridianSliceContent&>(*this) = MeridianSlice::BuildSlice(nullptr, /*bIncludeAudio*/ true);
		for (UObject* Object : AllObjects())
		{
			KeepAlive.Emplace(Object);
		}
	}

	/** Keeps a test-created object alive across anything that might collect garbage. */
	template <typename T>
	T* Keep(T* Object)
	{
		KeepAlive.Emplace(Object);
		return Object;
	}

private:
	TArray<TStrongObjectPtr<UObject>> KeepAlive;
};

#endif // WITH_DEV_AUTOMATION_TESTS
