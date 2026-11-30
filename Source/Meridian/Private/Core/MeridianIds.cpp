#include "Core/MeridianIds.h"

namespace
{
	bool IsValidSegment(const FString& Segment)
	{
		if (Segment.IsEmpty())
		{
			return false;
		}
		for (const TCHAR Ch : Segment)
		{
			if (!FChar::IsAlnum(Ch) && Ch != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}
}

namespace MeridianIds
{
	bool IsValidNamespacedId(FName Id, const TCHAR* RequiredPrefix)
	{
		if (Id.IsNone())
		{
			return false;
		}

		TArray<FString> Segments;
		Id.ToString().ParseIntoArray(Segments, TEXT("."), /*CullEmpty*/ false);
		if (Segments.Num() < 2)
		{
			return false;
		}
		for (const FString& Segment : Segments)
		{
			if (!IsValidSegment(Segment))
			{
				return false;
			}
		}

		const FString Prefix(RequiredPrefix);
		return Prefix.IsEmpty() || Segments[0].Equals(Prefix, ESearchCase::CaseSensitive);
	}

	bool IsValidLocalId(FName Id)
	{
		return !Id.IsNone() && IsValidSegment(Id.ToString());
	}
}
