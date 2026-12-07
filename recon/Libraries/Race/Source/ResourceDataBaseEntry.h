#pragma once
// Hand-written (docs/Overrides.csv: hand). A resource of ResourceManager (Libraries/Race/
// ResourceManager.cpp): the manager's std::map<unsigned int, ResourceDataBaseEntry*> holds one per
// loaded name, counting its users.
// Known: the size (the manager allocates 0x6C), the constructor and destructor
// (same order: the file handle deleted,
// the scene released, the loader deleted through its virtual destructor), the full path (copied by SumoToolResourceLoadEvent::Reset), the hash, the type, the data and
// size, the ready word (set by SumoToolResourceLoadEvent::MarkFileAsLoaded),
// the scene, the open file and the loader (a file event handler).
// Assumed: the member names, what the second name holds, the failed word and the
// two unused words after the path. Not verified against the running game.
#include "SlFile/Common/SlFile.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"
#include "ResourceData.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"

#include "SeCore/Common/SeNodeBase.h"  // the inline constructor and destructor clear m_scene (SePtr assignment)

class SlFileHandle;
class SeResourceHandle;

class ResourceDataBaseEntry
{
public:
	ResourceDataBaseEntry()                            // 0x006FDF80
	{
		m_resource.m_data = 0;
		m_users = 0;
		m_scene = static_cast<SeResourceHandle*>(0);
		m_file = 0;
		m_loader = 0;
		m_failed = 0;
		m_ready = 0;
	}

	~ResourceDataBaseEntry()                           // 0x006FE010
	{
		SlFile::DeleteHandle(m_file);
		m_file = 0;
		m_scene = static_cast<SeResourceHandle*>(0);
		if (m_loader != 0)
		{
			delete m_loader;
			m_loader = 0;
		}
	}

	int m_users;                                        // +0x00
	SlStringT<char> m_path;                           // +0x04
	SlStringT<char> m_secondName;                     // +0x24
	unsigned int m_hash;                                // +0x44
	int m_type;                                         // +0x48
	ResourceData m_resource;                          // +0x4C the data and its size
	int m_ready;                                        // +0x54
	int m_failed;                                       // +0x58
	SePtr<SeResourceHandle> m_scene;                     // +0x5C
	SlFileHandle* m_file;                             // +0x64
	SlFileEventHandler* m_loader;                     // +0x68
};
