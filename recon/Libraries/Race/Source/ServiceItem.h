#pragma once
// What a ServiceList holds. Every service has an item (its name, hash and callback
// flags); a callback list points at the items of the services it calls.
class ServiceBase;

class service_item
{
public:
	// m_flags: the callbacks the service wants; kCallback_Registered puts it on their lists at once. Guessed: the names.
	enum
	{
		kCallback_PreUpdate = 1,
		kCallback_PreIntegrate = 2,
		kCallback_PostIntegrate = 4,
		kCallback_Update = 8,
		kCallback_PostUpdate = 0x10,
		kCallback_SynchronisedUpdate = 0x20,
		kCallback_Message = 0x40,
		kCallback_Render = 0x80,
		kCallback_Activate = 0x100
	};

	ServiceBase* m_pService; // +0x00
	unsigned int m_hash; // +0x04 of the name
	char m_name[32]; // +0x08
	unsigned int m_flags; // +0x28 the callback flags
};

struct ServiceCallbackList
{
	int m_type; // +0x00
	service_item* m_items[48]; // +0x04
	unsigned int m_count; // +0xC4
};
