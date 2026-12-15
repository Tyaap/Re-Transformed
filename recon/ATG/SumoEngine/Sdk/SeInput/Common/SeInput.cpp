#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeInputManager.h"
#include "SeInputManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

int SlInput_GetMouseCount();  // 0x00515930

// the SE_RTTI singleton of SeInputManager (set by SE_RTTI when the manager is created; nothing reads it)
SeManagerBase* SeInputManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3BC

void SeInputManager::OnClose()
{
	SlInput::Shutdown();
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62; the class's own override)
void SeInputManager::OnDeleteObjects()
{
}

// Runs the input library's frame before the engine's update.
void SeInputManager::OnPreUpdate()
{
	// not in the original: at a fast rate, every fast tick (SeTickRate.h), the input's views made (SlInput.h)
	SlInput_SetViewsOn(SeTickRate::TicksPerBaseTick() > 1 && SeTickRate::g_tickLoop != 0 ? 1u : 0u);
	SlInput::Update();
	SlInput_EndRead(SeTickRate::IsFirstStepOfTick() ? 1u : 0u);
}

SE_RTTI* SeInputManager::GetSE_RTTI() const  // 0x005157D0
{
	return &SeInputManager::m_SE_RTTI;
}

SE_RTTI* SeInputManager::GetSE_RTTIPtr() const
{
	return &SeInputManager::m_SE_RTTI;
}

SeManagerBase* SeInputManager::GetManager() const  // 0x005157E0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInputManager::GetManagerListVisible()  // 0x00515800
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInputManager::GetMetaFileSerialise() const  // 0x00515810
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInputManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00515820
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeInputManager::SeInputManager()
	: m_tPlatform(this)
{
	m_iPriority = 100;
}

SeInputManager::~SeInputManager()
{
}

// the number of mice
int SlInput_GetMouseCount()
{
	if (g_pMouseDevices == 0)
	{
		return 0;
	}
	return static_cast<int>(g_pMouseDevices->size());
}

// Starts SlInput and lists every device it found (all devices, keyboards, mice and gamepads) with
// its name and whether it is connected.
int SeInputManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 0);
	// not in the original: the input read at every fast tick, its 60 Hz view for the managers still at the 60 Hz tick
	// (SeTickRate.h, SlInput.h)
	SeApp_SetManagerFast(this, 1);
	SeClockManager_AddViewHook(&SlInput_UseView);
	m_tPlatform.CacheWindow();
	SlInput::Init();
	SlDebugPrintfNoLevel("--------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("SeInput is Initialising SlInput...\n");
	SlDebugPrintfNoLevel("--------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("SlInput Found: %d input Devices.\n", SlInput::m_Device->size());
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	for (unsigned int index = 0; index < SlInput::m_Device->size(); ++index)
	{
		const SlInputDeviceVector& devices = *SlInput::m_Device;
		SlInputDevice* const device = devices.size() == 0 || index >= devices.size() ? 0 : devices[index];  // none past the end
		const char* const state = device->m_present != 0 ? "Connected" : "Disconnected";
		SlDebugPrintfNoLevel("Device[%02d] Name: %s (%s) State:%s\n", index, device->m_name.AsChar(), device->GetClassName(), state);
	}
	SlDebugPrintfNoLevel("\n-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("Found: %d Keyboard Devices.\n", g_pKeyboardDevices->size());
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	for (unsigned int index = 0; index < g_pKeyboardDevices->size(); ++index)
	{
		const SlInputDeviceVector& devices = *g_pKeyboardDevices;
		SlInputDevice* const device = devices.size() == 0 || index >= devices.size() ? 0 : devices[index];  // none past the end
		const char* const state = device->m_present != 0 ? "Connected" : "Disconnected";
		SlDebugPrintfNoLevel("Device[%02d] Name: %s State:%s\n", index, device->m_name.AsChar(), state);
	}
	SlDebugPrintfNoLevel("\n-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("Found: %d Mouse Devices.\n", g_pMouseDevices != 0 ? static_cast<unsigned int>(g_pMouseDevices->size()) : 0);
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	for (unsigned int index = 0; index < static_cast<unsigned int>(SlInput_GetMouseCount()); ++index)
	{
		const SlInputDeviceVector& devices = *g_pMouseDevices;
		SlInputDevice* const device = devices.size() == 0 || index >= devices.size() ? 0 : devices[index];  // none past the end
		const char* const state = device->m_present != 0 ? "Connected" : "Disconnected";
		SlDebugPrintfNoLevel("Device[%02d] Name: %s State:%s\n", index, device->m_name.AsChar(), state);
	}
	SlDebugPrintfNoLevel("\n-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("Found: %d Gamepad Devices.\n", SlInput::GetNumInputDevices());
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	for (unsigned int index = 0; index <SlInput::GetNumInputDevices(); ++index)
	{
		SlInputDevice* const device = SlInput::GetInputDevice(index);
		const char* const state = device->m_present != 0 ? "Connected" : "Disconnected";
		SlDebugPrintfNoLevel("Device[%02d] Name: %s State:%s\n", index, device->m_name.AsChar(), state);
	}
	SlDebugPrintfNoLevel("\n-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("Unit Test: SlInput: Init(). Done. \n");
	SlDebugPrintfNoLevel("-------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("--------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("SeInput is Initialising SlInput... Done\n");
	SlDebugPrintfNoLevel("--------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
	return 1;
}
