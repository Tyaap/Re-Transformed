// The object chunk is an object definition library: linking registers it with the load set's
// object definition manager (when there is a load set); unlinking takes it out again.
#include "ObjectLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectDefManager.h"

void ObjectLoader::Link(char* data, unsigned int, bool, void* loadSet, const char*) const
{
	if (loadSet != 0)
	{
		static_cast<SiffLoadSet*>(loadSet)->m_objectDefs.RegisterObjectDefLibrary(reinterpret_cast<Siff::Object::Header*>(data), static_cast<SiffLoadSet*>(loadSet));
	}
}

void ObjectLoader::Unlink(char* data, unsigned int, void* loadSet) const
{
	if (loadSet == 0)
	{
		return;
	}
	static_cast<SiffLoadSet*>(loadSet)->m_objectDefs.UnregisterObjectDefLibrary(reinterpret_cast<Siff::Object::Header*>(data));
}
