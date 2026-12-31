#pragma once
#include "NavRacingLineLocation.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "NavObjectRouteNode.h"

namespace SlSimdMath { class SlVector4; }

class NavObjectSearchSlice;

class NavObjectSearchNode
{
public:
	// Which point of its slice a node goes through. Guessed: the enumerator names.
	enum NavChoice
	{
		NavChoice_None = 0,
		NavChoice_Left = 1,
		NavChoice_Centre = 2,
		NavChoice_Right = 3,
		NavChoice_Above = 4,
		NavChoice_Below = 5
	};
	NavObjectSearchNode();
	void Clear();
	static NavObjectSearchNode* Allocate();
	SlSimdMath::SlVector4 GetPosition() const;
	static void FreeAll();
	NavObjectRouteNode::eRouteNodeType GetRouteNodeType() const;
	void ValidateParents();
	static int ms_iNextValidationPass;  // 0x00E9AA3C
	static NavObjectSearchNode ms_aPool[256];  // 0x00EDE050
	static unsigned int ms_uiAllocatedNodes;  // 0x00E9AA40
	static unsigned int ms_uiAllocatedNodesMax;  // 0x00E9AA44

	float m_costToGoal; // +0x0
	float m_costSoFar; // +0x4
	float m_totalCost; // +0x8
	NavObjectSearchNode* m_pParent; // +0xC
	NavObjectSearchSlice* m_pSlice; // +0x10
	NavObjectSearchNode::NavChoice m_choice; // +0x14
	NavObjectSearchNode* m_pPrev; // +0x18
	NavObjectSearchNode* m_pNext; // +0x1C
	int m_validationPass; // +0x20
};

class NavObjectSearchOpenQueue
{
public:
	NavObjectSearchOpenQueue() : m_pHead(0) {}
	void Push(NavObjectSearchNode* node);  // 0x004E86A0
	NavObjectSearchNode* Pop();
	NavObjectSearchNode* Find(NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice) const;
	void RemoveNoDelete(NavObjectSearchNode* node);

	NavObjectSearchNode* m_pHead; // +0x0
};

#include "algorithm"

class NavObjectSearchSlice
{
public:
	// m_flags: the point the route takes, the sides that cost more, and the heading. Guessed: the names.
	enum
	{
		kSlice_Left = 1,
		kSlice_Centre = 2,
		kSlice_Right = 4,
		kSlice_AvoidLeft = 0x10,
		kSlice_AvoidRight = 0x40,
		kSlice_HasHeading = 0x80,
		kSlice_Above = 0x100,
		kSlice_Below = 0x200,
		kSlice_AvoidAbove = 0x400,
		kSlice_AvoidBelow = 0x800
	};

	// What a slice is. Guessed: the type and enumerator names (from what each value does).
	enum eSliceType
	{
		eSliceType_None = 0,
		eSliceType_PassThrough = 1,  // an object the route passes at its centre
		eSliceType_GoRound = 2,      // an object the route goes round (left, right, above, below)
		eSliceType_Waypoint = 3      // a racing line waypoint, between its edges
	};
	void Clear();
	SlSimdMath::SlVector4 GetPosition() const;
	NavObjectSearchSlice();
	static NavObjectSearchSlice ms_aPool[256];  // 0x00ED1050
	static unsigned int ms_uiAllocatedSlices;  // 0x00E9AA34
	static unsigned int ms_uiAllocatedSlicesMax;  // 0x00E9AA38
	static NavObjectSearchSlice* Allocate()
	{
		if (ms_uiAllocatedSlices >= 256)
		{
			return 0;
		}
		NavObjectSearchSlice* const slice = &ms_aPool[ms_uiAllocatedSlices];
		++ms_uiAllocatedSlices;
		ms_uiAllocatedSlicesMax = std::max(ms_uiAllocatedSlices, ms_uiAllocatedSlicesMax);
		slice->Clear();
		return slice;
	}

	float m_trackDist; // +0x0
	NavObjectSearchSlice::eSliceType m_type; // +0x4
	unsigned int m_flags; // +0x8
	NavObjectInstance* m_pInstance; // +0xC
	SlSimdMath::SlVector4 m_left; // +0x10
	SlSimdMath::SlVector4 m_centre; // +0x20
	SlSimdMath::SlVector4 m_right; // +0x30
	SlSimdMath::SlVector4 m_above; // +0x40
	SlSimdMath::SlVector4 m_below; // +0x50
	SlSimdMath::SlVector4 m_across; // +0x60
	SlSimdMath::SlVector4 m_edgeStart; // +0x70
	SlSimdMath::SlVector4 m_edgeEnd; // +0x80
	SlSimdMath::SlVector4 m_up; // +0x90
	SlSimdMath::SlVector4 m_heading; // +0xA0
	SlSimdMath::SlVector4 m_headingAcross; // +0xB0
	NavObjectSearchSlice* m_pPrev; // +0xC0
	NavObjectSearchSlice* m_pNext; // +0xC4
};

#include "NavObjectSearchClosedList.h"
#include "NavObjectRoute.h"

class NavObjectSearch
{
public:
	NavObjectSearch() {}
	void GenerateRoute(NavObjectRoute* route, NavObjectSearchSlice* first, NavObjectSearchSlice* goal, int objects);  // 0x004E92D0
	void AddStartingSearchNodes(NavObjectSearchSlice* slice);  // 0x004E8DE0
	int IsVisible(NavObjectSearchNode* node, NavObjectSearchSlice* slice, const SlSimdMath::SlVector4& position) const;  // 0x004E95D0
	void AddSucessorNodes(NavObjectSearchNode* node);  // 0x004E9A60
	int AddSucessor(NavObjectSearchNode* node, NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice, const SlSimdMath::SlVector4& position);  // 0x004E9D80

	NavObjectSearchOpenQueue m_openQueue; // +0x0
	NavObjectSearchClosedList m_closedList; // +0x4
	SlSimdMath::SlVector4 m_start; // +0x10
	SlSimdMath::SlVector4 m_goal; // +0x20
	int m_searchMode; // +0x30
};
