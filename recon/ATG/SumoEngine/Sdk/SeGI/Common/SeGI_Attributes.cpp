#include "SeCore/Common/SeAttribute.h"
#include "SeGiDefinitionCameraVolume.h"
#include "SeGiDefinitionVolume.h"
#include "SeGINodes.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeGIManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include <xmmintrin.h>

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType. Run-time type records (SE_RTTI): the class name, parent record, class id, manager slot, size and the
// four callbacks of SeRttiTemplates.h.

class SeMenu;

void SeGIManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x005114E0
{
	m_SE_RTTI.m_pszCategory = "SeGlobalIllumination";
}

int SeGiInstanceVolume::OnCreatedObjectFromFile()
{
	m_gridOrigin = m_world.row[3];
	const float gridOrigin[3] = { m_gridOrigin.X(), m_gridOrigin.Y(), m_gridOrigin.Z() };
	const float size = static_cast<float>(floor(m_gridSpacing));
	m_cellSize = size;
	const float snappedX = size * static_cast<float>(floor(gridOrigin[0] / size));
	const float snappedY = size * static_cast<float>(floor(gridOrigin[1] / size));
	const float snappedZ = size * static_cast<float>(floor(gridOrigin[2] / size));
	SlSimdMath::SlVec(_mm_set_ps(1.0f, snappedZ, snappedY, snappedX)).Store(m_gridOrigin);

	m_width = m_width < size ? size : m_width;
	m_height = m_height < size ? size : m_height;
	m_depth = m_depth < size ? size : m_depth;

	m_gridWidth = size * static_cast<float>(floor(m_width / size));
	m_gridHeight = size * static_cast<float>(floor(m_height / size));
	m_gridDepth = static_cast<float>(floor(m_depth / size)) * size;

	const __m128 half = _mm_set_ps(0.0f, m_gridDepth * 0.5f, m_gridHeight * 0.5f, m_gridWidth * 0.5f);
	const __m128 origin = SlSimdMath::SlVec(m_gridOrigin).m;
	SlSimdMath::SlVec(_mm_andnot_ps(SlSimdMath::SignMask().m, half)).Store(m_boundsMax);
	SlSimdMath::SlVec(_mm_sub_ps(origin, half)).Store(m_boundsMin);
	SlSimdMath::SlVec(_mm_add_ps(SlSimdMath::SlVec(m_boundsMax).m, origin)).Store(m_boundsMax);
	return 1;
}

void SeGiInstanceVolume::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const width = attributes->AddChild("Width", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_width, 1, -1, -1, 0);
	width->m_type.m_fMin = 2.0f;
	width->m_type.m_fMax = 1000000.0f;
	width->m_type.m_fStep = 1.0f;
	width->m_type.m_fScale = 10.0f;
	SeAttribute* const height = attributes->AddChild("Height", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
	height->m_type.m_fMin = 2.0f;
	height->m_type.m_fMax = 1000000.0f;
	height->m_type.m_fStep = 1.0f;
	height->m_type.m_fScale = 10.0f;
	SeAttribute* const depth = attributes->AddChild("Depth", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_depth, 1, -1, -1, 0);
	depth->m_type.m_fMin = 2.0f;
	depth->m_type.m_fMax = 1000000.0f;
	depth->m_type.m_fStep = 1.0f;
	depth->m_type.m_fScale = 10.0f;
	SeAttribute* const spacing = attributes->AddChild("GridSpacing", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_gridSpacing, 1, -1, -1, 0);
	spacing->m_type.m_fMin = 1.0f;
	spacing->m_type.m_fMax = 1000000.0f;
	spacing->m_type.m_fStep = 1.0f;
	spacing->m_type.m_fScale = 2.0f;
}

void SeGiInstanceCameraVolume::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const width = attributes->AddChild("Width", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_width, 1, -1, -1, 0);
	width->m_type.m_fMin = 2.0f;
	width->m_type.m_fMax = 1000000.0f;
	width->m_type.m_fStep = 1.0f;
	width->m_type.m_fScale = 10.0f;
	SeAttribute* const height = attributes->AddChild("Height", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
	height->m_type.m_fMin = 2.0f;
	height->m_type.m_fMax = 1000000.0f;
	height->m_type.m_fStep = 1.0f;
	height->m_type.m_fScale = 10.0f;
	SeAttribute* const depth = attributes->AddChild("Depth", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_depth, 1, -1, -1, 0);
	depth->m_type.m_fMin = 2.0f;
	depth->m_type.m_fMax = 1000000.0f;
	depth->m_type.m_fStep = 1.0f;
	depth->m_type.m_fScale = 10.0f;
	attributes->AddChild("MetersPerVoxel", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_metersPerVoxel, 1, -1, -1, 0);
	attributes->AddChild("Properties", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("GiDuffuseColourMul", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_giDuffuseColourMul, 1, -1, -1, 0);
	attributes->AddChild("GiSpecularColourMul", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_giSpecularColourMul, 1, -1, -1, 0);
	attributes->AddChild("GiDiffuseIntensityMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_giDiffuseIntensityMul, 1, -1, -1, 0);
	attributes->AddChild("GiSpecularIntensityMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_giSpecularIntensityMul, 1, -1, -1, 0);
	attributes->AddChild("GiSpecularPowerMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_giSpecularPowerMul, 1, -1, -1, 0);
	attributes->AddChild("Debugging", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("EnableGILighing", SeDataType(0x305, 0, 0x7FFFFFFF), &m_enableGILighing, 1, -1, -1, 0);
	attributes->AddChild("ShowGiOnly", SeDataType(0x305, 0, 0x7FFFFFFF), &m_showGiOnly, 1, -1, -1, 0);
}
