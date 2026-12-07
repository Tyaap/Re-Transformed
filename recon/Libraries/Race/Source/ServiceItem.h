#pragma once
// Hand-written: what a ServiceList holds. Every service has an item (its name, hash and callback
// flags); a callback list points at the items of the services it calls.
class ServiceBase;

class service_item
{
public:
	ServiceBase* m_pService;              // +0x00
	unsigned int m_hash;                    // +0x04 of the name
	char m_name[0x20];                      // +0x08
	unsigned int m_flags;                   // +0x28 the callback flags
};

struct ServiceCallbackList
{
	int m_type;                             // +0x00
	::service_item* m_items[0x30];          // +0x04
	unsigned int m_count;                   // +0xC4
};
