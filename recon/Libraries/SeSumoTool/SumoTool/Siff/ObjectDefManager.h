#pragma once
#include "SumoList.h"
#include "SiffKeyFrame.h"

class SiffObjectDefManager
{
public:
	void UnregisterObjectDefLibrary(Siff::Object::Header* library);  // no address of its own
	Siff::Object::TableEntry* GetObjectDef(unsigned int hash) const;  // 0x00496700
	~SiffObjectDefManager();  // 0x0075B850 (empty body; called by SiffLoadSet::~SiffLoadSet)
	void RegisterObjectDefLibrary(Siff::Object::Header* library, SiffLoadSet* loadSet);  // 0x004EF9E0

	SumoList<Siff::Object::Header, Siff::Object::Header::listHook> m_libraries; // +0x0
};
