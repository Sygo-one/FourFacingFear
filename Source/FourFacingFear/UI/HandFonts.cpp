// Four Facing Fear

#include "HandFonts.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "FourFacingFear.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

namespace FourFacingFearFonts
{
	UFont* Load(const TCHAR* FileName)
	{
		TArray<uint8> Data;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Fonts") / FileName;
		if (!FFileHelper::LoadFileToArray(Data, *Path))
		{
			UE_LOG(LogFourFacingFear, Warning, TEXT("Missing font: %s"), *Path);
			return nullptr;
		}

		UFontFace* Face = NewObject<UFontFace>(GetTransientPackage());
		Face->LoadingPolicy = EFontLoadingPolicy::Inline;
		Face->FontFaceData = FFontFaceData::MakeFontFaceData(MoveTemp(Data));

		// The renderer of the texts remembers the fonts: they must never be destroyed
		UFont* Font = NewObject<UFont>(GetTransientPackage());
		Font->FontCacheType = EFontCacheType::Runtime;
		FTypefaceEntry& Entry = Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = TEXT("Default");
		Entry.Font = FFontData(Face);
		Face->AddToRoot();
		Font->AddToRoot();
		return Font;
	}
}

UFont* FHandFonts::GetText()
{
	static UFont* Font = FourFacingFearFonts::Load(TEXT("CaveatBrush.font"));
	return Font;
}

UFont* FHandFonts::GetTitle()
{
	static UFont* Font = FourFacingFearFonts::Load(TEXT("PermanentMarker.font"));
	return Font;
}

UFont* FHandFonts::GetSign()
{
	static UFont* Font = FourFacingFearFonts::Load(TEXT("DejaVuSerifBold.font"));
	return Font;
}
