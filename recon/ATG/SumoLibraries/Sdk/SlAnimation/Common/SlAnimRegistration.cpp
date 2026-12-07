// The animation library's resource handlers: an animation needs
// nothing done when it loads or unloads (both handlers are the same as the other
// "return 0" functions).
#include "SlMemory/Common/SlMemory.h"
#include "SlAnimRegistration.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

void SlAnimRegistration::Init()
{
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<7>::Calc("SlAnim", kFnvOffsetBasis) >> 4, &RegisterAnim);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<7>::Calc("SlAnim", kFnvOffsetBasis) >> 4, &UnRegisterAnim);
}

unsigned int SlAnimRegistration::RegisterAnim(void*, unsigned int, void*, unsigned int, void*)
{
	return 0;
}

unsigned int SlAnimRegistration::UnRegisterAnim(void*, unsigned int, void*, unsigned int, void*)
{
	return 0;
}
