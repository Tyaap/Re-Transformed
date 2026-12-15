#pragma once
#include "ServiceItem.h"
#include "ServiceFactory.h"

class Message;

class ServiceList
{
public:
	void RegisterServiceCallback(service_item& item, int type);  // 0x006CAA20
	void CleanCallbackLists();
	void UnregisterServiceCallbacks(service_item& item);
	ServiceList();  // 0x006CA9C0
	void UnregisterServiceCallback(service_item&, int);  // 0x006CAA80
	void CleanCallbackList(int);  // 0x006CAAD0
	ServiceBase* GetService(unsigned int) const;  // 0x006CAB80
	void InitialiseServices() const;  // 0x006CABC0
	void OnGameStop() const;  // 0x006CABF0
	void DestroyServices();  // 0x006CAC20
	void RegisterServiceCallbacks(service_item&);  // 0x006CACB0
	void ActivateService(unsigned int);  // 0x006CAD30
	void DeactivateService(unsigned int);  // 0x006CADF0
	void PreUpdateServices(float);  // 0x006CAEB0
	void UpdateServices(float);  // 0x006CAF90
	void PostUpdateServices(float);  // 0x006CB070
	void UpdateServicesPreIntegrate(float);  // 0x006CB150
	void UpdateServicesPostIntegrate(float);  // 0x006CB230
	void StepServices(float);  // not in the original: StepService for the services that update (ServiceBase)
	void SynchronisedUpdateServices();  // 0x006CB310
	void OnMsg(Message*);  // 0x006CB3F0
	void Render();  // 0x006CB4E0
	void AddService(ServiceBase*, const char*, void*, unsigned int);  // 0x006CB5C0
	void CreateService(const char*, void*, unsigned int);  // 0x006CB670

	service_item m_items[48]; // +0x0
	unsigned int m_numItems; // +0x840
	ServiceCallbackList m_lists[8]; // +0x844
	unsigned int m_listsToClean; // +0xE84
	ServiceFactory m_factory; // +0xE88
};
