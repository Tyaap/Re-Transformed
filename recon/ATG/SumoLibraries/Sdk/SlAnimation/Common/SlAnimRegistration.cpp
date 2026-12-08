// The animation library's resource handlers: an animation needs
// nothing done when it loads or unloads.
#include "SlMemory/Common/SlMemory.h"
#include "SlAnimRegistration.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/FnvHashLiteral.h"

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
