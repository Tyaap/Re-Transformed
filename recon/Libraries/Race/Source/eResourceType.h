#pragma once
// Hand-written. The race code's resource types (ResourceManager::LoadResource and the resource
// tables/lists): the index into ResourceManager::s_loadFuncs / s_unloadFuncs, so each
// is named after its handler there (the names LoadBinaryResource, LoadTextResource,
// LoadSumoEngineResource, LoadSumoToolResource, LoadSoundBank, PrepareSoundBank). None (0) has no
// handler: LoadResource picks the type by the file's extension (slw/slp/dae SumoEngine, xml Binary,
// txt Text, bnk SoundBank, anything else Binary) and it ends the fixed resource tables.
// Known: the values (the handler tables and the extension table). Assumed: the
// enumerator names.
enum eResourceType
{
	eResourceType_None = 0,
	eResourceType_Binary = 1,
	eResourceType_Text = 2,
	eResourceType_SumoEngine = 3,
	eResourceType_SumoTool = 4,
	eResourceType_SoundBank = 5,
	eResourceType_PreparedSoundBank = 6,
};
