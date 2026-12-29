// A racer's list of services. Up to 48 service items of 0x2C bytes (the service, the hash of its name, the name (32
// characters) and its callback flags; the count after them), then eight callback lists of 200 bytes (the list's type, 48
// items, the count), the lists to clean, and the service factory right after the list. A callback flag selects a list: 1
// pre update, 2 pre integrate, 4 post integrate, 8 update, 0x10 post update, 0x20 synchronised update, 0x40 messages, 0x80
// render. CleanCallbackLists is part of each update; the CallbackType enum is passed as int. The k* names are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "ServiceBase.h"
#include "ServiceFactory.h"
#include "ServiceList.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include <string.h>

class Message;

namespace
{
	const unsigned int kMaxItems = 48;
	const unsigned int kMaxListItems = 48;
	const unsigned int kNumLists = 8;
	const unsigned int kFlag_Activate = 0x100;

	// the callback lists
	// Guessed: the names.
	enum
	{
		kList_PreIntegrate = 0,
		kList_PostIntegrate = 1,
		kList_PreUpdate = 2,
		kList_Message = 3,
		kList_Update = 4,
		kList_PostUpdate = 5,
		kList_Render = 6,
		kList_SynchronisedUpdate = 7
	};
}

// the lists that unregistering left gaps in
void ServiceList::CleanCallbackLists()
{
	if (m_listsToClean == 0)
	{
		return;
	}
	if ((m_listsToClean & service_item::kCallback_PreUpdate) != 0)
	{
		CleanCallbackList(kList_PreUpdate);
	}
	if ((m_listsToClean & service_item::kCallback_PreIntegrate) != 0)
	{
		CleanCallbackList(kList_PreIntegrate);
	}
	if ((m_listsToClean & service_item::kCallback_PostIntegrate) != 0)
	{
		CleanCallbackList(kList_PostIntegrate);
	}
	if ((m_listsToClean & service_item::kCallback_Update) != 0)
	{
		CleanCallbackList(kList_Update);
	}
	if ((m_listsToClean & service_item::kCallback_PostUpdate) != 0)
	{
		CleanCallbackList(kList_PostUpdate);
	}
	if ((m_listsToClean & service_item::kCallback_SynchronisedUpdate) != 0)
	{
		CleanCallbackList(kList_SynchronisedUpdate);
	}
	if ((m_listsToClean & service_item::kCallback_Message) != 0)
	{
		CleanCallbackList(kList_Message);
	}
	if ((m_listsToClean & service_item::kCallback_Render) != 0)
	{
		CleanCallbackList(kList_Render);
	}
	m_listsToClean = 0;
}

// no services, every list empty and knowing its type
ServiceList::ServiceList()
{
	m_numItems = 0;
	for (unsigned int i = 0; i < kMaxItems; ++i)
	{
		m_items[i].m_pService = 0;
		m_items[i].m_hash = 0;
		m_items[i].m_name[0] = 0;
		m_items[i].m_flags = 0;
	}
	for (unsigned int type = 0; type < kNumLists; ++type)
	{
		m_lists[type].m_type = static_cast<int>(type);
		m_lists[type].m_count = 0;
		for (int i = 0; i < 48; ++i)
		{
			m_lists[type].m_items[i] = 0;
		}
	}
	m_listsToClean = 0;
}

// adds the item to a callback list (once, while there is room)
void ServiceList::RegisterServiceCallback(service_item& item, int type)
{
	const unsigned int count = m_lists[type].m_count;
	if (count >= kMaxListItems)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_lists[type].m_items[i] == &item)
		{
			return;
		}
	}
	m_lists[type].m_items[count] = &item;
	m_lists[type].m_count = count + 1;
}

void ServiceList::UnregisterServiceCallback(service_item& item, int type)
{
	for (unsigned int i = 0; i < m_lists[type].m_count; ++i)
	{
		if (m_lists[type].m_items[i] == &item)
		{
			m_lists[type].m_items[i] = 0;
			return;
		}
	}
}

// moves the remaining items down over the gaps and counts them again
void ServiceList::CleanCallbackList(int type)
{
	for (unsigned int i = 0; i < m_lists[type].m_count; ++i)
	{
		if (m_lists[type].m_items[i] != 0)
		{
			continue;
		}
		for (unsigned int next = i; next < m_lists[type].m_count; ++next)
		{
			if (m_lists[type].m_items[next] != 0)
			{
				m_lists[type].m_items[i] = m_lists[type].m_items[next];
				m_lists[type].m_items[next] = 0;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < m_lists[type].m_count; ++i)
	{
		if (m_lists[type].m_items[i] == 0)
		{
			m_lists[type].m_count = i;
			return;
		}
	}
}

ServiceBase* ServiceList::GetService(unsigned int hash) const
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		if (m_items[i].m_hash == hash)
		{
			return m_items[i].m_pService;
		}
	}
	return 0;
}

void ServiceList::InitialiseServices() const
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		m_items[i].m_pService->InitialiseService();
	}
}

void ServiceList::OnGameStop() const
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		if (m_items[i].m_pService != 0)
		{
			m_items[i].m_pService->OnGameStop();
		}
	}
}

void ServiceList::DestroyServices()
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		service_item& item = m_items[i];
		delete item.m_pService;
		item.m_pService = 0;
		item.m_hash = 0;
		item.m_name[0] = 0;
		item.m_flags = 0;
	}
	for (unsigned int type = 0; type < kNumLists; ++type)
	{
		m_lists[type].m_type = static_cast<int>(type);
		m_lists[type].m_count = 0;
		for (int i = 0; i < 48; ++i)
		{
			m_lists[type].m_items[i] = 0;
		}
	}
	m_numItems = 0;
	m_listsToClean = 0;
}

void ServiceList::RegisterServiceCallbacks(service_item& item)
{
	if (item.m_flags == 0)
	{
		return;
	}
	if ((item.m_flags & service_item::kCallback_PreUpdate) != 0)
	{
		RegisterServiceCallback(item, kList_PreUpdate);
	}
	if ((item.m_flags & service_item::kCallback_PreIntegrate) != 0)
	{
		RegisterServiceCallback(item, kList_PreIntegrate);
	}
	if ((item.m_flags & service_item::kCallback_PostIntegrate) != 0)
	{
		RegisterServiceCallback(item, kList_PostIntegrate);
	}
	if ((item.m_flags & service_item::kCallback_Update) != 0)
	{
		RegisterServiceCallback(item, kList_Update);
	}
	if ((item.m_flags & service_item::kCallback_PostUpdate) != 0)
	{
		RegisterServiceCallback(item, kList_PostUpdate);
	}
	if ((item.m_flags & service_item::kCallback_SynchronisedUpdate) != 0)
	{
		RegisterServiceCallback(item, kList_SynchronisedUpdate);
	}
	if ((item.m_flags & service_item::kCallback_Message) != 0)
	{
		RegisterServiceCallback(item, kList_Message);
	}
	if ((item.m_flags & service_item::kCallback_Render) != 0)
	{
		RegisterServiceCallback(item, kList_Render);
	}
}

void ServiceList::ActivateService(unsigned int hash)
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		if (m_items[i].m_hash == hash)
		{
			RegisterServiceCallbacks(m_items[i]);
			return;
		}
	}
}

// the service's callbacks go; its lists are cleaned later
void ServiceList::UnregisterServiceCallbacks(service_item& item)
{
	if (item.m_flags == 0)
	{
		return;
	}
	if ((item.m_flags & service_item::kCallback_PreUpdate) != 0)
	{
		UnregisterServiceCallback(item, kList_PreUpdate);
	}
	if ((item.m_flags & service_item::kCallback_PreIntegrate) != 0)
	{
		UnregisterServiceCallback(item, kList_PreIntegrate);
	}
	if ((item.m_flags & service_item::kCallback_PostIntegrate) != 0)
	{
		UnregisterServiceCallback(item, kList_PostIntegrate);
	}
	if ((item.m_flags & service_item::kCallback_Update) != 0)
	{
		UnregisterServiceCallback(item, kList_Update);
	}
	if ((item.m_flags & service_item::kCallback_PostUpdate) != 0)
	{
		UnregisterServiceCallback(item, kList_PostUpdate);
	}
	if ((item.m_flags & service_item::kCallback_SynchronisedUpdate) != 0)
	{
		UnregisterServiceCallback(item, kList_SynchronisedUpdate);
	}
	if ((item.m_flags & service_item::kCallback_Message) != 0)
	{
		UnregisterServiceCallback(item, kList_Message);
	}
	if ((item.m_flags & service_item::kCallback_Render) != 0)
	{
		UnregisterServiceCallback(item, kList_Render);
	}
	m_listsToClean |= item.m_flags;
}

void ServiceList::DeactivateService(unsigned int hash)
{
	for (unsigned int i = 0; i < m_numItems; ++i)
	{
		if (m_items[i].m_hash == hash)
		{
			UnregisterServiceCallbacks(m_items[i]);
			return;
		}
	}
}

void ServiceList::PreUpdateServices(float dt)
{
	const ServiceCallbackList& list = m_lists[kList_PreUpdate];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->PreUpdateService(dt);
	}
	CleanCallbackLists();
}

void ServiceList::UpdateServices(float fastDt)
{
	// Not in the original: called at every tick (the whole update at the tick rate: Racer::Update), fastDt the
	// tick's. Every service updates at each; one that needs a slower tick (60 Hz) holds itself to it (RacerAudio).
	SeTickRate::TickPart part(SeTickRate::kPart_RacerServices, fastDt);
	if (part.m_runs == 0)
	{
		return;
	}
	const ServiceCallbackList& list = m_lists[kList_Update];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->UpdateService(part.m_dt);
	}
	CleanCallbackLists();
}

void ServiceList::PostUpdateServices(float dt)
{
	const ServiceCallbackList& list = m_lists[kList_PostUpdate];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->PostUpdateService(dt);
	}
	CleanCallbackLists();
}

void ServiceList::UpdateServicesPreIntegrate(float dt)
{
	const ServiceCallbackList& list = m_lists[kList_PreIntegrate];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->UpdateServicePreIntegrate(dt);
	}
	CleanCallbackLists();
}

void ServiceList::UpdateServicesPostIntegrate(float dt)
{
	const ServiceCallbackList& list = m_lists[kList_PostIntegrate];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->UpdateServicePostIntegrate(dt);
	}
	CleanCallbackLists();
}

// Not in the original: a physics step for the services in the update list (a service a step deactivates leaves a gap
// until the lists are cleaned)
void ServiceList::StepServices(float dt)
{
	const ServiceCallbackList& list = m_lists[kList_Update];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		if (list.m_items[i] != 0)
		{
			list.m_items[i]->m_pService->StepService(dt);
		}
	}
	CleanCallbackLists();
}

void ServiceList::SynchronisedUpdateServices()
{
	const ServiceCallbackList& list = m_lists[kList_SynchronisedUpdate];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->SynchronisedUpdateService();
	}
	CleanCallbackLists();
}

void ServiceList::OnMsg(Message* message)
{
	const ServiceCallbackList& list = m_lists[kList_Message];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->OnMsg(message);
	}
	CleanCallbackLists();
}

void ServiceList::Render()
{
	const ServiceCallbackList& list = m_lists[kList_Render];
	for (unsigned int i = 0; i < list.m_count; ++i)
	{
		list.m_items[i]->m_pService->Render();
	}
	CleanCallbackLists();
}

// a new item: the service (given its object), its name and hash and flags; with 0x100 its
// callbacks are registered at once
void ServiceList::AddService(ServiceBase* service, const char* name, void* object, unsigned int flags)
{
	if (service == 0)
	{
		return;
	}
	service_item item;
	item.m_pService = service;
	strcpy(item.m_name, name);
	item.m_hash = Hash(name);
	item.m_flags = flags;
	service->SetServiceObject(object);
	m_items[m_numItems] = item;
	if ((flags & kFlag_Activate) != 0)
	{
		RegisterServiceCallbacks(m_items[m_numItems]);
	}
	++m_numItems;
}

void ServiceList::CreateService(const char* name, void* object, unsigned int flags)
{
	AddService(m_factory.Create(Hash(name), 0), name, object, flags);
}
