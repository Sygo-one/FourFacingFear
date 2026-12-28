// Four Facing Fear

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "IndexedButton.generated.h"

DECLARE_DELEGATE_OneParam(FOnIndexedButtonClicked, int32);

/** Button of a list, which knows its position */
UCLASS()
class FOURFACINGFEAR_API UIndexedButton : public UButton
{
	GENERATED_BODY()

public:

	void Setup(int32 InIndex, FOnIndexedButtonClicked InOnIndexClicked);

private:

	UFUNCTION()
	void HandleClicked();

	int32 Index = INDEX_NONE;
	FOnIndexedButtonClicked OnIndexClicked;
};
