#include "Libraries/Race/Source/DriftZoneMarker.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "DriftZoneMarkerManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

DriftZoneDefinitionNode::DriftZoneDefinitionNode()
{
}

SE_RTTI* DriftZoneDefinitionNode::GetSE_RTTI() const
{
	return &DriftZoneDefinitionNode::m_SE_RTTI;
}

SE_RTTI* DriftZoneDefinitionNode::GetSE_RTTIPtr() const
{
	return &DriftZoneDefinitionNode::m_SE_RTTI;
}

int DriftZoneDefinitionNode::OnReset()
{
	return 1;
}

void DriftZoneInstanceNode::OnDeserialised()
{
}

void DriftZoneDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int DriftZoneInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

int DriftZoneDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DriftZoneDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DriftZoneDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

DriftZoneDefinitionNode::~DriftZoneDefinitionNode()
{
}

// Created: the drift zone starts armed.
int DriftZoneInstanceNode::OnCreate()
{
	m_armed = 1;
	return 1;
}

// The drift zone instance's node pointer is dropped on deletion (the base OnDelete is not
// called) and when the node is destroyed; it is resolved once its base is.

int DriftZoneInstanceNode::OnPostLoadResolve()
{
	return SeInstanceTransformNode::OnPostLoadResolve() != 0;
}

SeManagerBase* DriftZoneDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// Reset: the drift zone is armed again and its timer cleared before
// SeGraphNode's reset.
int DriftZoneInstanceNode::OnReset()
{
	m_armed = 1;
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

void DriftZoneInstanceNode::OnDelete()
{
	m_pZoneNode = static_cast<SeNodeBase*>(0);
}

void DriftZoneInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("LaneWidth", SeDataType(7, 0, 0x7FFFFFFF), &m_laneWidth, 1, -1, -1, 0);
	attributes->AddChild("NumLanes", SeDataType(6, 0, 0x7FFFFFFF), &m_numLanes, 1, -1, -1, 0);
	attributes->AddChild("Lane1Colour", SeDataType(6, 0, 0x7FFFFFFF), &m_lane1Colour, 1, -1, -1, 0);
	attributes->AddChild("Lane2Colour", SeDataType(6, 0, 0x7FFFFFFF), &m_lane2Colour, 1, -1, -1, 0);
	attributes->AddChild("Lane3Colour", SeDataType(6, 0, 0x7FFFFFFF), &m_lane3Colour, 1, -1, -1, 0);
	attributes->AddChild("EndLink", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_pZoneNode, 1, -1, -1, 0);
	attributes->AddChild("EndLinkHash", SeDataType(0x8040006, 0, 0x7FFFFFFF), &m_endLinkHash, 1, -1, -1, 0);
	attributes->AddChild("SplineHash", SeDataType(0x60006, 0, 0x7FFFFFFF), &m_splineHash, 1, -1, -1, 0);
}

DriftZoneInstanceNode::DriftZoneInstanceNode()
{
	m_laneWidth = 1e+01f;
	m_numLanes = 1;
	m_lane1Colour = 0;
	m_lane2Colour = 4;
	m_lane3Colour = 4;
	m_splineHash = 0;
	m_pZoneNode = static_cast<SeNodeBase*>(0);
	m_endLinkHash = 0;
}

SE_RTTI* DriftZoneInstanceNode::GetSE_RTTI() const
{
	return &DriftZoneInstanceNode::m_SE_RTTI;
}

SE_RTTI* DriftZoneInstanceNode::GetSE_RTTIPtr() const
{
	return &DriftZoneInstanceNode::m_SE_RTTI;
}

int DriftZoneInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DriftZoneInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DriftZoneInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* DriftZoneInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SePtr<SeInstanceNode > DriftZoneDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<DriftZoneInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<DriftZoneInstanceNode>(this, ownName, m_uid);
	}
	DriftZoneDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

DriftZoneInstanceNode::~DriftZoneInstanceNode()
{
}
