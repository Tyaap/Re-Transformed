#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeEntity.h"
#include "SlCore/Common/SlColourf.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeEntityManager.h"
#include "SlCore/Common/FnvHashLiteral.h"

class SeMenu;

// a loaded entity starts with its instance flags (draw mask bits 13, 14) cleared
int SeInstanceEntityNode::OnCreatedObjectFromFile()
{
	m_drawMask &= ~(kOwnModel_Instance | kOwnModel_Materials);
	return 1;
}

void SeEntityManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00544840
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

// An entity definition loaded from a file finds the model resource of its own uid.
int SeDefinitionEntityNode::OnCreatedObjectFromFile()
{
	const SlResPtr<SlModel> model = SlResourceDatabase::FindResourceByHash<SlModel>(m_uid,
		SlStringIdHash<8>::Calc("SlModel", kFnvOffsetBasis) >> 4, 0);
	if (model.Get() == 0)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "Entity: %s Found SlModel: NO", GetName());
	}
	BindSlModel(model);
	return 1;
}

void SeDefinitionEntityNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszNamePrefix = "SE_ENTITY_";
	SeAttribute* const group = attributes->AddChildRuntimeAttribute(SlStringT<char>("Static Lod Attributes"), SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF));
	SeAttribute* const platform = group->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Platform"), SeDataType(0x505, 0, 0x7FFFFFFF), -1);
	platform->AddEnumValue("Default", -1);
	platform->AddEnumValue("0", 0);
	platform->AddEnumValue("1", 1);
	platform->AddEnumValue("2", 2);
	platform->AddEnumValue("3", 3);
	platform->AddEnumValue("4", 4);
	platform->AddEnumValue("5", 5);
	platform->AddEnumValue("6", 6);
	platform->AddEnumValue("7", 7);
	platform->AddEnumValue("8", 8);
	platform->AddEnumValue("9", 9);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Default"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_PcDx9"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Xb360"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Ps3"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_WiiU"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Vita"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_3DS"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	SeAttribute* const splitScreen = group->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Platform"), SeDataType(0x505, 0, 0x7FFFFFFF), -1);
	splitScreen->AddEnumValue("Off", -2);
	splitScreen->AddEnumValue("Default", -1);
	splitScreen->AddEnumValue("0", 0);
	splitScreen->AddEnumValue("1", 1);
	splitScreen->AddEnumValue("2", 2);
	splitScreen->AddEnumValue("3", 3);
	splitScreen->AddEnumValue("4", 4);
	splitScreen->AddEnumValue("5", 5);
	splitScreen->AddEnumValue("6", 6);
	splitScreen->AddEnumValue("7", 7);
	splitScreen->AddEnumValue("8", 8);
	splitScreen->AddEnumValue("9", 9);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Default"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_PcDx9"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Xb360"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Ps3"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_WiiU"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Vita"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_3DS"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
}

void SeInstanceEntityNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChildRuntimeAttribute(SlStringT<char>("Render Preferences"), SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF));
	SeAttribute* const layer = attributes->AddChild("RenderLayer", SeDataType(kDataType_Int, 0, 0x7FFFFFFF), &m_sortLayer, 1, -1, -1, 0);
	layer->m_type.m_iMin = -128;
	layer->m_type.m_iMax = 128;
	attributes->AddChild("ForceForwardRender", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_entityFlags.m_SeInstanceEntityNodeFlagsStorage, 1, 0, -1, 0);
	attributes->AddChild("ShadowCast", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_entityFlags.m_SeInstanceEntityNodeFlagsStorage, 1, 1, -1, 0);
	attributes->AddChild("m_SeInstanceEntityNodeFlagsStorage", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_entityFlags.m_SeInstanceEntityNodeFlagsStorage, 1, -1, -1, 0);
	SeAttribute* const group = attributes->AddChildRuntimeAttribute(SlStringT<char>("Static Lod Attributes"), SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF));
	SeAttribute* const platform = group->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Platform"), SeDataType(0x505, 0, 0x7FFFFFFF), -1);
	platform->AddEnumValue("Default", -1);
	platform->AddEnumValue("0", 0);
	platform->AddEnumValue("1", 1);
	platform->AddEnumValue("2", 2);
	platform->AddEnumValue("3", 3);
	platform->AddEnumValue("4", 4);
	platform->AddEnumValue("5", 5);
	platform->AddEnumValue("6", 6);
	platform->AddEnumValue("7", 7);
	platform->AddEnumValue("8", 8);
	platform->AddEnumValue("9", 9);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Default"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_PcDx9"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Xb360"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Ps3"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_WiiU"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_Vita"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	platform->AddChildRuntimeAttribute<int>(SlStringT<char>("Use_Static_Lod_3DS"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(platform);
	SeAttribute* const splitScreen = group->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Platform"), SeDataType(0x505, 0, 0x7FFFFFFF), -1);
	splitScreen->AddEnumValue("Off", -2);
	splitScreen->AddEnumValue("Default", -1);
	splitScreen->AddEnumValue("0", 0);
	splitScreen->AddEnumValue("1", 1);
	splitScreen->AddEnumValue("2", 2);
	splitScreen->AddEnumValue("3", 3);
	splitScreen->AddEnumValue("4", 4);
	splitScreen->AddEnumValue("5", 5);
	splitScreen->AddEnumValue("6", 6);
	splitScreen->AddEnumValue("7", 7);
	splitScreen->AddEnumValue("8", 8);
	splitScreen->AddEnumValue("9", 9);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Default"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_PcDx9"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Xb360"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Ps3"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_WiiU"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_Vita"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	splitScreen->AddChildRuntimeAttribute<int>(SlStringT<char>("SplitScreen_Use_Static_Lod_3DS"), SeDataType(0x505, 0, 0x7FFFFFFF), -1)->CopyEnumValues(splitScreen);
	SeAttribute* const dynamic = attributes->AddChildRuntimeAttribute(SlStringT<char>("Dynamic Lod Attributes"), SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF));
	SeAttribute* const debugLod = dynamic->AddChildRuntimeAttribute<int>(SlStringT<char>("Debug_Use_Dynamic_Lod"), SeDataType(0x505, 0, 0x7FFFFFFF), -1);
	debugLod->AddEnumValue("Default", -1);
	debugLod->AddEnumValue("0", 0);
	debugLod->AddEnumValue("1", 1);
	debugLod->AddEnumValue("2", 2);
	debugLod->AddEnumValue("3", 3);
	debugLod->AddEnumValue("4", 4);
	debugLod->AddEnumValue("5", 5);
	debugLod->AddEnumValue("6", 6);
	debugLod->AddEnumValue("7", 7);
	debugLod->AddEnumValue("8", 8);
	debugLod->AddEnumValue("9", 9);
	SeAttribute* const colour = attributes->AddChildRuntimeAttribute(SlStringT<char>("Colour"), SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF));
	colour->AddChildRuntimeAttribute<SlColourf<0, 1, 2,
		3> >(SlStringT<char>("Colour_Mul"), SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), SlColourf<0, 1, 2, 3>(1.0f, 1.0f, 1.0f, 1.0f));
	colour->AddChildRuntimeAttribute<SlColourf<0, 1, 2,
		3> >(SlStringT<char>("Colour_Add"), SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), SlColourf<0, 1, 2, 3>(0.0f, 0.0f, 0.0f, 0.0f));
}
