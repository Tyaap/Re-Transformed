
#include "NavPath.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeGraphTraverse.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeManagerBase.h"
#include "NavPathManager.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include <math.h>
#include <stdio.h>

class SeMenu;

namespace
{
	const unsigned int kNumLinks = 8;
	const unsigned int kNoNode = 0xFFFFFFFF;

	const unsigned int kAllVehicleKinds = 0x7;

	// what GetNearestNode hands its visitor
	struct __declspec(align(16)) NearestNodeSearch
	{
		SlSimdMath::SlVector4 m_position;
		float m_bestDistance;
		NavPathNodeInstanceNode* m_pBest;
		unsigned int m_vehicleKinds;
	};
}

// the arena behaviours' path instance (no path until set)
NavigablePathInstance NavigablePathInstance::s_NavPath;  // 0x00BC1B8C
float g_NavPath_NodeRadius = 8.0f;  // 0x00BC33D4 (descriptive name)

SeManagerBase* NavPathDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int NavPathDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int NavPathDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void NavPathDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* NavPathInstanceNode::GetSE_RTTI() const
{
	return &NavPathInstanceNode::m_SE_RTTI;
}

SE_RTTI* NavPathInstanceNode::GetSE_RTTIPtr() const
{
	return &NavPathInstanceNode::m_SE_RTTI;
}

SeManagerBase* NavPathInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int NavPathInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int NavPathInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void NavPathInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* NavPathNodeDefinitionNode::GetSE_RTTI() const
{
	return &NavPathNodeDefinitionNode::m_SE_RTTI;
}

SE_RTTI* NavPathNodeDefinitionNode::GetSE_RTTIPtr() const
{
	return &NavPathNodeDefinitionNode::m_SE_RTTI;
}

SeManagerBase* NavPathNodeDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int NavPathNodeDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int NavPathNodeDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void NavPathNodeDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* NavPathNodeInstanceNode::GetSE_RTTI() const
{
	return &NavPathNodeInstanceNode::m_SE_RTTI;
}

SE_RTTI* NavPathNodeInstanceNode::GetSE_RTTIPtr() const
{
	return &NavPathNodeInstanceNode::m_SE_RTTI;
}

SeManagerBase* NavPathNodeInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int NavPathNodeInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int NavPathNodeInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void NavPathNodeInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void NavPathInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("NumNodes", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_numNodes, 1, -1, -1, 0);
}

NavPathDefinitionNode::~NavPathDefinitionNode()
{
}

NavPathNodeDefinitionNode::~NavPathNodeDefinitionNode()
{
}

// A navigable path's node radius: the global node radius for a real node of a path
// that has its node list, else 1.
float NavigablePathInstance::GetNodeRadius(unsigned int node) const
{
	if (GetNode(node) != 0)
	{
		return g_NavPath_NodeRadius;
	}
	return 1.0f;
}

// A path node handle is the node itself (0 and -1 are no node). A node has up to eight links; a
// link counts when its node derives from NavPathNodeInstanceNode.

const SlSimdMath::SlVector4& NavigablePathInstance::GetNodePos(unsigned int node) const
{
	static const SlSimdMath::SlVector4 NoNodePos = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);  // 0x00EEC9B0, guard 0x00EEC9C0
	const NavPathNodeInstanceNode* const pathNode = GetNode(node);
	if (pathNode != 0)
	{
		return pathNode->m_world.row[3];
	}
	return NoNodePos;
}

int NavigablePathInstance::GetNumConnections(unsigned int node) const
{
	NavPathNodeInstanceNode* const pathNode = GetNode(node);
	if (pathNode != 0)
	{
		return pathNode->GetNumLinks();
	}
	return 0;
}

int NavPathNodeInstanceNode::GetNumLinks()
{
	int count = 0;
	for (unsigned int i = 0; i < kNumLinks; ++i)
	{
		const NavPathNodeInstanceNode* const link = m_links[i].Get();
		if (link != 0 && link->DerivesFrom(m_SE_RTTI) != 0)
		{
			++count;
		}
	}
	return count;
}

int NavPathInstanceNode::OnPostLoadResolve()
{
	NavigablePathInstance::s_NavPath.m_pPath = this;
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	return SeInstanceEntityNode::OnPostLoadResolve();
}

// the visitor GetNumNodes hands to the tree walk
int VisitNode_CountNavPathNodes(void* node, void* count)
{
	if (count != 0)
	{
		static_cast<SeGraphNode*>(node)->GetSE_RTTIPtr();
	}
	return 0;
}

unsigned int TraverseDepthFirst(SeGraphNode* node, SeGraphVisitFn visit, void* data)
{
	unsigned int result = 0;
	if (visit(node, data) != 0)
	{
		result = 1;
	}
	if (node->m_pFirstChild != 0 && TraverseDepthFirst(node->m_pFirstChild, visit, data) != 0)
	{
		result = 1;
	}
	if (node->m_pNextSibling != 0 && TraverseDepthFirst(node->m_pNextSibling, visit, data) != 0)
	{
		return 1;
	}
	return result;
}

// the straight distance between two nodes' positions (0 when either is no node)
float NavigablePathInstance::EstimateCost(unsigned int fromHandle, unsigned int toHandle) const
{
	const NavPathNodeInstanceNode* const from = GetNode(fromHandle);
	const NavPathNodeInstanceNode* const to = GetNode(toHandle);
	if (from == 0 || to == 0)
	{
		return 0.0f;
	}
	return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(from->m_world.row[3]) - SlSimdMath::SlVec(to->m_world.row[3]))).X();
}

// the distance plus ten times the turn from the previous step (1 minus the cosine between the two directions)
float NavigablePathInstance::GetCost(unsigned int fromHandle, unsigned int toHandle, unsigned int previousHandle) const
{
	const NavPathNodeInstanceNode* const from = GetNode(fromHandle);
	const NavPathNodeInstanceNode* const to = GetNode(toHandle);
	const NavPathNodeInstanceNode* const previous = GetNode(previousHandle);
	if (from == 0 || to == 0)
	{
		return 0.0f;
	}
	const SlSimdMath::SlVec a(from->m_world.row[3]);
	const SlSimdMath::SlVec d = SlSimdMath::SlVec(to->m_world.row[3]) - a;
	const float length = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(d)).X();
	const SlSimdMath::SlVec direction = SlSimdMath::Normalise3(d);
	float turn = 0.0f;
	if (previous != 0)
	{
		const SlSimdMath::SlVec previousDirection = SlSimdMath::Normalise3(a - SlSimdMath::SlVec(previous->m_world.row[3]));
		turn = 1.0f - SlSimdMath::Dot3(previousDirection, direction).X();
	}
	return turn * 10.0f + length;
}

int NavigablePathInstance::GetNumNodes() const
{
	int count = 0;
	const NavPathInstanceNode* const path = m_pPath;
	if (path == 0 || path->m_pFirstChild == 0)
	{
		return 0;
	}
	TraverseDepthFirst(path->m_pFirstChild, VisitNode_CountNavPathNodes, &count);
	return count;
}

void NavPathNodeInstanceNode::OnUpdate()
{
	if (GetParent().Get() == NavigablePathInstance::s_NavPath.m_pPath)
	{
		return;
	}
}

void NavPathNodeInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	char name[16];
	for (int i = 0; i < 8; ++i)
	{
		if (i == 0)
		{
			sprintf(name, "LinkedNode");
		}
		else
		{
			sprintf(name, "LinkedNode%d", i);
		}
		attributes->AddChild(name, SeDataType(0x10016, 0, 0x7FFFFFFF), &m_links[i], 1, -1, 0xFFFFFFFF, 0);
		if (i == 0)
		{
			sprintf(name, "LinkedNodeHash");
		}
		else
		{
			sprintf(name, "LinkedNodeHash%d", i);
		}
		attributes->AddChild(name, SeDataType(0x8040006, 0, 0x7FFFFFFF), &m_linkHashes[i], 1, -1, 0xFFFFFFFF, 0);
	}
	void* const flags = &m_vehicleKinds;
	attributes->AddChild("Car", SeDataType(0x10305, 0, 0x7FFFFFFF), flags, 1, 0, 0xFFFFFFFF, 0);
	attributes->AddChild("Boat", SeDataType(0x10305, 0, 0x7FFFFFFF), flags, 1, 1, 0xFFFFFFFF, 0);
	attributes->AddChild("Plane", SeDataType(0x10305, 0, 0x7FFFFFFF), flags, 1, 2, 0xFFFFFFFF, 0);
	attributes->AddChild("Ignore Y", SeDataType(0x10305, 0, 0x7FFFFFFF), flags, 1, 3, 0xFFFFFFFF, 0);
	attributes->AddChild("NodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), flags, 1, -1, 0xFFFFFFFF, 0);
}

// Instancing a navigation path or path node definition creates the instance node (named, or with
// the definition's own name and timestamp) and fills it from the definition (the
// transform definition's InstanceDataAndHeirarchy). A path instance's constructor only has its
// entity base.
SePtr<SeInstanceNode> NavPathDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance(name != 0
		? static_cast<SeInstanceNode*>(SeCreateNode<NavPathInstanceNode>(this, name))
		: static_cast<SeInstanceNode*>(SeCreateNode<NavPathInstanceNode>(this, GetName(), m_uid)));
	SeDefinitionTransformNode::InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

SePtr<SeInstanceNode> NavPathNodeDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance(name != 0
		? static_cast<SeInstanceNode*>(SeCreateNode<NavPathNodeInstanceNode>(this, name))
		: static_cast<SeInstanceNode*>(SeCreateNode<NavPathNodeInstanceNode>(this, GetName(), m_uid)));
	SeDefinitionTransformNode::InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

INavigable::~INavigable()
{
}

NavPathInstanceNode::~NavPathInstanceNode()
{
	if (this == NavigablePathInstance::s_NavPath.m_pPath)
	{
		NavigablePathInstance::s_NavPath.m_pPath = 0;
	}
}

int NavPathInstanceNode::OnReset()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

NavPathNodeInstanceNode::NavPathNodeInstanceNode()
{
	for (int i = 0; i < 8; ++i)
	{
		m_linkHashes[i] = 0;
	}
	m_unknown1C0 = 1.0f;
	m_vehicleKinds = 0;
}

NavPathNodeInstanceNode::~NavPathNodeInstanceNode()
{
}

SePtr<NavPathNodeInstanceNode> NavPathNodeInstanceNode::GetLink(unsigned int index)
{
	for (int i = 0; i < 8; ++i)
	{
		if (m_links[i].Get() != 0 && m_links[i].Get()->DerivesFrom(m_SE_RTTI) != 0)
		{
			if (index == 0)
			{
				return m_links[i];
			}
			--index;
		}
	}
	return SePtr<NavPathNodeInstanceNode>();
}

int NavPathNodeInstanceNode::OnPostLoadResolve()
{
	unsigned int linked = 1;
	for (int i = 0; i < 8; ++i)
	{
		if (m_links[i].Get() == 0 && m_linkHashes[i] != 0)
		{
			SePtr<SeNodeBase> found = SeApp::ms_pSingleton->FindNodeByUid(m_linkHashes[i], 1, 1);
			m_links[i] = static_cast<NavPathNodeInstanceNode*>(found.Get());
			linked &= m_links[i].Get() != 0;
		}
	}
	if ((m_vehicleKinds & kAllVehicleKinds) == 0)
	{
		m_vehicleKinds |= kAllVehicleKinds;
	}
	return SeInstanceTransformNode::OnPostLoadResolve() & linked;
}

NavPathNodeInstanceNode* NavigablePathInstance::GetNode(unsigned int node) const
{
	if (m_pPath == 0 || node == kNoNode)
	{
		return 0;
	}
	return reinterpret_cast<NavPathNodeInstanceNode*>(node);
}

unsigned int NavigablePathInstance::GetConnection(unsigned int node, unsigned int index) const
{
	NavPathNodeInstanceNode* const pathNode = GetNode(node);
	if (pathNode != 0)
	{
		NavPathNodeInstanceNode* const link = pathNode->GetLink(index).Get();
		if (link != 0)
		{
			return GetNodeId(link);
		}
	}
	return kNoNode;
}

int VisitNode_FindNearestNavPathNode(void* visited, void* data)
{
	NearestNodeSearch* const search = static_cast<NearestNodeSearch*>(data);
	if (search != 0)
	{
		NavPathNodeInstanceNode* const node = static_cast<NavPathNodeInstanceNode*>(visited);
		if (node->GetSE_RTTIPtr() == &NavPathNodeInstanceNode::m_SE_RTTI && (search->m_vehicleKinds & node->m_vehicleKinds) != 0)
		{
			using namespace SlSimdMath;
			const SlVec offset = SlVec(node->m_world.row[3]) - SlVec(search->m_position);
			const float distance = Sqrt(Dot3(offset, offset)).X() - 8.0f;
			if (distance < search->m_bestDistance || search->m_pBest == 0)
			{
				search->m_bestDistance = distance;
				search->m_pBest = node;
			}
		}
	}
	return 0;
}

unsigned int NavigablePathInstance::GetNearestNode(SlSimdMath::SlVector4& position, unsigned int vehicleKinds) const
{
	const NavPathInstanceNode* const path = m_pPath;
	if (path == 0 || path->m_pFirstChild == 0)
	{
		return 0;
	}
	NearestNodeSearch search;
	search.m_position = position;
	search.m_bestDistance = -1.0f;
	search.m_vehicleKinds = vehicleKinds;
	search.m_pBest = 0;
	TraverseDepthFirst(path->m_pFirstChild, VisitNode_FindNearestNavPathNode, &search);
	return GetNodeId(search.m_pBest);
}

void SeInstanceEntityNode::OnDelete()
{
	SeInstanceNode::OnDelete();
}

int NavPathNodeInstanceNode::OnScheduledForDeletion()
{
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

long NavPathNodeInstanceNode::RemoveFromGraph(unsigned int recursive)
{
	return SeGraphNode::RemoveFromGraph(recursive);
}

SE_RTTI* NavPathDefinitionNode::GetSE_RTTI() const
{
	return &NavPathDefinitionNode::m_SE_RTTI;
}

SE_RTTI* NavPathDefinitionNode::GetSE_RTTIPtr() const
{
	return &NavPathDefinitionNode::m_SE_RTTI;
}

int NavPathDefinitionNode::OnCreatedObjectFromFile()
{
	return 1;
}

int NavPathDefinitionNode::OnReset()
{
	return 1;
}

int NavPathNodeDefinitionNode::OnReset()
{
	return 1;
}

void NavPathInstanceNode::OnRender()
{
}

void NavPathNodeInstanceNode::OnRender()
{
}

void NavPathInstanceNode::OnUpdate()
{
}

void NavPathDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void NavPathNodeDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0044B1F0 folded on PC with NavPathInstanceNode::OnReset
int NavPathNodeInstanceNode::OnReset()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

// 0x0044C020 folded on PC with SeInstanceEntityNode::OnDelete
void NavPathNodeInstanceNode::OnDelete()
{
	SeInstanceNode::OnDelete();
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int NavPathNodeInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}
