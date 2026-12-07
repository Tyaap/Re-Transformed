#include "SePrimManager.h"
#include "SlRuntimePrim/Common/SlRuntimePrim.h"

#include "SeRender/Common/SeMaterial.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

class SlPrimPacket_PosCol;
class SlPrimPacket_PosColTex;

unsigned int g_SePrimManager_MaxIndices = 0xF4240u;                             // 0x00BC18D8
unsigned int g_SePrimManager_MaxVertices = 0xF4240u;                            // 0x00BC18DC
unsigned int g_SePrimManager_BufferCount0 = 1u;                           // 0x00BC18E0
unsigned int g_SePrimManager_BufferCount1 = 0x80u;                           // 0x00BC18E4

SePrimManager* SePrimManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A0

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SePrimManager::SePrimManager()
{
}

// creating the manager's objects: the runtime primitives take the engine's limits (the same vertex
// and index limit for both packet kinds) and their buffers are set up on the render thread.
// Guessed: the names of the four settings (only this function reads them; images: 1000000, 1000000,
// 1, 0x80).
int SePrimManager::OnCreateObjects()
{
	SlRuntimePrim::ms_Prefs.m_maxPosColIndices = g_SePrimManager_MaxIndices;
	SlRuntimePrim::ms_Prefs.m_maxPosColVertices = g_SePrimManager_MaxVertices;
	SlRuntimePrim::ms_Prefs.m_maxPosColTexIndices = g_SePrimManager_MaxIndices;
	SlRuntimePrim::ms_Prefs.m_maxPosColTexVertices = g_SePrimManager_MaxVertices;
	SlRuntimePrim::ms_Prefs.m_bufferCounts[0] = g_SePrimManager_BufferCount0;
	SlRuntimePrim::ms_Prefs.m_bufferCounts[1] = g_SePrimManager_BufferCount1;
	SlRuntimePrim::Init();
	return 1;
}

void SePrimManager::OnDeleteObjects()
{
	SlRuntimePrim::Shutdown();
}

SE_RTTI* SePrimManager::GetSE_RTTI() const  // 0x0053C110
{
	return &SePrimManager::m_SE_RTTI;
}

SE_RTTI* SePrimManager::GetSE_RTTIPtr() const
{
	return &SePrimManager::m_SE_RTTI;
}

SeManagerBase* SePrimManager::GetManager() const  // 0x0053C120
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SePrimManager::GetManagerListVisible()  // 0x0053C140
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SePrimManager::GetMetaFileSerialise() const  // 0x0053C150
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SePrimManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053C160
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SePrimManager::OnOpen()
{
	return 1;
}

void SePrimManager::OnClose()
{
}

int SePrimManager::GetPosColBuffer(SeDefinitionMaterialNode* material, SlPrimitiveType type, unsigned int indices, unsigned int vertices,
	SlPrimPacket_PosCol& packet, unsigned int flags,
	void (*callback)(const SlPrimitiveCreationParams*, SlRenderContext&, bool), void* data)
{
	const unsigned int view = SeWindowManager::ms_pActiveWindow != 0 ? SeWindowManager::ms_pActiveWindow->m_uid : 0;
	return SlRuntimePrim::GetPosColBuffer(material->m_material.Get(), type, indices, vertices, packet, view, flags, callback, data);
}

int SePrimManager::GetPosColTexBuffer(SeDefinitionMaterialNode* material, SlPrimitiveType type, unsigned int indices, unsigned int vertices,
	SlPrimPacket_PosColTex& packet, unsigned int flags,
	void (*callback)(const SlPrimitiveCreationParams*, SlRenderContext&, bool), void* data)
{
	const unsigned int view = SeWindowManager::ms_pActiveWindow != 0 ? SeWindowManager::ms_pActiveWindow->m_uid : 0;
	return SlRuntimePrim::GetPosColTexBuffer(material->m_material.Get(), type, indices, vertices, packet, view, flags, callback, data);
}
