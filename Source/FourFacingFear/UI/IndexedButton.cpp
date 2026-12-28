// Four Facing Fear

#include "IndexedButton.h"

void UIndexedButton::Setup(int32 InIndex, FOnIndexedButtonClicked InOnIndexClicked)
{
	Index = InIndex;
	OnIndexClicked = InOnIndexClicked;
	OnClicked.AddDynamic(this, &UIndexedButton::HandleClicked);
}

void UIndexedButton::HandleClicked()
{
	OnIndexClicked.ExecuteIfBound(Index);
}
