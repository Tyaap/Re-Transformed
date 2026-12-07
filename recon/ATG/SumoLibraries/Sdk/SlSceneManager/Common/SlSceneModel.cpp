// A scene model draws its model with its matrix, the pass's flags under its own pass mask and its
// level of detail. No vtable of its own (only the derived SeSceneModel and
// SlSceneDecalModel ones), but its class id and Is are its own.
#include "SlMemory/Common/SlMemory.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneModel.h"
#include "SlSceneSortList.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

unsigned int g_SlSceneModelEntity_ClassId;                                   // 0x00BC4070 (ClassId's static)
unsigned int g_SlSceneModelEntity_ClassIdGuard;                              // 0x00BC4074

void SlSceneModel::SetModel(SlResPtr<SlModel> model)
{
	m_model = model;
	if (model.Get() != 0)
	{
		m_passFlags = model->m_pResource->m_passFlags & 0xFFFFFFEF;
	}
}

SlResPtr<SlModel> SlSceneModel::GetModel() const
{
	return m_model;
}

// its own class, then the entity's
int SlSceneModel::Is(unsigned int id)
{
	return id == ClassId() || SlSceneEntity::Is(id) != 0;
}

void SlSceneModel::Process(SlRenderContext& context, unsigned int pass, unsigned int, unsigned int flags)
{
	m_model->Render(context, m_matrix, pass, m_passFlags & flags, m_lod);
}

// an entry for the model when it takes part in one of the passes: the depth pass sorts by its
// layer and model, the others by layer and the view depth of the model's centre
void SlSceneModel::GatherRenderables(SlRenderContext& context, unsigned int flags, unsigned int pass, SlSceneSortList* list)
{
	if ((m_model->m_pResource->m_passFlags & flags) == 0)
	{
		return;
	}
	if (pass == 2)
	{
		SlSceneSortEntry* entry = list->Add();
		if (entry != 0)
		{
			entry->m_sortKey = static_cast<unsigned long long>(static_cast<long long>(m_sortLayer + 0x80)) << 32 | reinterpret_cast<unsigned int>(m_model.Get());
			entry->m_pEntity = this;
			entry->m_data = 0xFFFFFFFF;
		}
		return;
	}
	const SlSimdMath::SlVec world = SlSimdMath::TransformPoint(SlSimdMath::SlVec(m_model->m_centre), m_matrix);
	const SlSimdMath::SlVec view = SlSimdMath::TransformPoint(world, context.m_view);
	SlSceneSortEntry* entry = list->Add();
	if (entry != 0)
	{
		entry->m_sortKey = SlSceneSortEntry::MakeKey(pass, m_sortLayer, -view.Z());
		entry->m_pEntity = this;
		entry->m_data = 0xFFFFFFFF;
	}
}
