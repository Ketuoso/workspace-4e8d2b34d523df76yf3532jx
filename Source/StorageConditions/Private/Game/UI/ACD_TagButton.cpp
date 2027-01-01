// Ketuoso Games

#include "Game/UI/ACD_TagButton.h"

void UACD_TagButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OnClicked.AddDynamic(this, &UACD_TagButton::HandleNativeClick);
}

void UACD_TagButton::HandleNativeClick()
{
	OnTagClicked.Broadcast(Tag);
}
