#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeMessageManagerTypes.h"
#include "SeMessageBase.h"
#include "SeManagerBase.h"
#include "SePtr.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

#undef SendMessage  // <windows.h> A/W macros; here member names
#undef PostMessage
class SeMessageManager : public SeManagerBase
{
public:
	virtual ~SeMessageManager(); // 0x0050EDF0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0050CB50
	virtual void OnDelete() override; // 0x0050CA90
	virtual void OnUpdate() override; // 0x0050DEC0
	virtual int OnReset() override; // 0x0050DCC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0050E330
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0050E330
	virtual SeManagerBase* GetManager() const; // 0x0050E340
	virtual int GetManagerListVisible(); // 0x0050E360
	virtual unsigned int GetMetaFileSerialise() const; // 0x0050E370
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0050E380
	virtual int OnOpen() override; // 0x0050EEC0
	virtual void OnClose() override; // 0x0050F080
	virtual bool SendMessageToManager(unsigned int key, const SlStringT<char>* text, int value); // 0x0050D5B0
	// overloads of one virtual name take their vtable slots in reverse order
	virtual void SendMessage(SeMessageBase* message); // 0x0050D4B0
	virtual bool SendMessage(int first, int second, int third, const int* value, void* callback, SeNodeBase* receiver); // 0x0050D710
	virtual bool SendMessage(int first, int second, int third, const int* value, SeNodeBase* sender, SeNodeBase* receiver); // 0x0050D880
	virtual void PostMessageToEngineThread(SeMessageBase* message); // 0x0050D9F0
	virtual void PostMessage(SeMessageBase* message); // 0x0050E130

	static SeMessageManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A360
	static SE_RTTI m_SE_RTTI;  // 0x00EA6018

	void* AllocMessage(unsigned int size, unsigned int extra);  // 0x00503670
	SeMessageManager();  // 0x0050ECF0

	SeMessageBaseInHandler m_inHandler; // +0xD0
	SeMessageBaseOutHandler m_outHandler; // +0x118
	SeMessageBaseCallbackHandler m_callbackHandler; // +0x160
	SlMutex m_listenerMutex; // +0x1A8
	SlMutex m_queueMutex; // +0x1C4
	SeMessageListenerMap* m_pListeners; // +0x1E0
	SeTimedQueue m_queue; // +0x1E4
	SlHeapBasicSingle* m_pHeap; // +0x204
	char m_unknown208[0x10];
	unsigned char* m_pMemory; // +0x218
};
