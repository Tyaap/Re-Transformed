#pragma once
// What the resource files' layouts share: the resource header, the engine's pointers and arrays, and the lists of the types.
#include "DataLayout.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlBaseClass.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlUtils/Common/SlRamp.h"
#include "Libraries/Water/Common/Water13SimulationProperties.h"

namespace DataConvert
{
	// a chunk's type, which is a hash of the name, and what its data starts with
	struct ResourceType
	{
		const char* m_pName;
		const SetupPointerTable* m_pLayout;
	};
	const ResourceType* GetNodeTypes(unsigned int* count);
	const ResourceType* GetModelTypes(unsigned int* count);

	// The engine's node pointers: the pointer, a word nothing uses. A node's pointer to another holds its id until it is looked up.
	template <class C> struct PointerAndWord
	{
		static_assert(sizeof(C) == 2 * sizeof(void*), "a pointer and a word");
		static constexpr bool kKnown = true;
		static constexpr Member kMembers[] =
		{
			MakePointer<void*, 0x0, 0>(0, kCount_Number, 0),
			MakePlain<unsigned int, 0x4, sizeof(void*)>(),
		};
		static constexpr SetupPointerTable kLayout = MakeLayout<C, 0x8>("node pointer", kMembers);
	};
	template <class T> struct LayoutOf<SePtr<T> > : PointerAndWord<SePtr<T> > {};
	template <class T> struct LayoutOf<SeWeakPtr<T> > : PointerAndWord<SeWeakPtr<T> > {};

	// A class with only the pointer to its virtual functions, which the loader sets
	template <class C> struct VirtualClass
	{
		static constexpr bool kKnown = true;
		static constexpr Member kMembers[] = { MakePointer<void*, 0x0, 0>(0, kCount_Number, 0) };
		static constexpr SetupPointerTable kLayout = MakeLayout<C, 0x4>("virtual class", kMembers);
	};
	template <> struct LayoutOf<SeBaseClass> : VirtualClass<SeBaseClass> {};
	template <> struct LayoutOf<SlBaseClass> : VirtualClass<SlBaseClass> {};
}

DC_PLAIN_CLASS(__m128)
DC_PLAIN_CLASS(SlSimdMath::SlVector4)
DC_PLAIN_CLASS(SlSimdMath::SlMatrix4)
DC_PLAIN_CLASS(SlSimdMath::SlMatrix4A)
DC_PLAIN_CLASS(SlSimdMath::SlSimdFloat)

DC_BEGIN(SlResourceHeader)
	DC_FIELD(m_nameHash, 0x0)
	DC_FIELD(m_pName, 0x4)
	DC_FIELD(m_refCount, 0x8)
DC_END(0xC)

DC_BEGIN_TEMPLATE(Se_TDataArray<T>)
	DC_FIELD(m_count, 0x0)
	DC_FIELD(m_capacity, 0x4)
	DC_FIELD(m_flagsWord, 0x8)
	DC_FIELD(m_unknownC, 0xC)
	DC_FIELD(m_pData, 0x10)
	DC_FIELD(m_allocTag, 0x14)
DC_END(0x18)

DC_BEGIN_TEMPLATE(Se_TPointerArray<T>)
	DC_FIELD(m_count, 0x0)
	DC_FIELD(m_capacity, 0x4)
	DC_FIELD(m_flags, 0x8)
	DC_FIELD(m_unknownC, 0xC)
	DC_POINTERS(m_ppItems, 0x10, m_count)
	DC_FIELD(m_allocTag, 0x14)
DC_END(0x18)

DC_BEGIN_TEMPLATE(Se_TRefCountPtrArray<T>)
	DC_FIELD(m_count, 0x0)
	DC_FIELD(m_capacity, 0x4)
	DC_POINTERS(m_items, 0x8, m_count)
DC_END(0xC)

DC_BEGIN_TEMPLATE(SlStringT<T>)
	DC_FIELD(m_pData, 0x0)
	DC_FIELD(m_unknown4, 0x4)
	DC_FIELD(m_uHash, 0x8)
	DC_FIELD(m_uLength, 0xC)
	DC_FIELD(m_uCapacity, 0x10)
	DC_FIELD(m_bNotOwned, 0x14)
	DC_FIELD(m_uSpare, 0x18)
DC_END(0x20)

DC_BEGIN_TEMPLATE(SlRampAlignedArray<T>)
	DC_FIELD(m_pData, 0x0)
	DC_FIELD(m_size, 0x8)
	DC_FIELD(m_capacity, 0xC)
	DC_FIELD(m_alignment, 0x10)
	DC_FIELD(m_pad14, 0x14)
DC_END(0x20)

// Libraries/Water/Common/Water13SimulationProperties.h
DC_BEGIN(Water13SimulationProperties)
	DC_FIELD(m_physicsVelocityX, 0x0)
	DC_FIELD(m_physicsVelocityZ, 0x4)
	DC_FIELD(m_unknown8, 0x8)
	DC_FIELD(m_level, 0x10)
	DC_FIELD(m_fillSlope, 0x14)
	DC_FIELD(m_target, 0x18)
	DC_FIELD(m_fillRate, 0x1C)
	DC_FIELD(m_fillDelay, 0x20)
	DC_FIELD(m_drainRate, 0x24)
	DC_FIELD(m_drainDelay, 0x28)
	DC_FIELD(m_fullOffset, 0x2C)
	DC_FIELD(m_fillScale, 0x30)
	DC_FIELD(m_time, 0x34)
	DC_FIELD(m_flags, 0x38)
	DC_FIELD(m_maxFillValue, 0x3C)
	DC_FIELD(m_renderable, 0x40)
	DC_FIELD(m_unknown44, 0x44)
	DC_FIELD(m_placedStage, 0x48)
	DC_FIELD(m_debugFlags, 0x4C)
DC_END(0x50)
