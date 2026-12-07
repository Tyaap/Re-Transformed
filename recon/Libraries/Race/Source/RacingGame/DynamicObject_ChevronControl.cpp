#include "Libraries/Race/Source/DynamicObject.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Chevron control: the object's first child is the folder of the chevron models; past it come three
// siblings, shown one at a time by how near the nearest human racer is: the far one (no human
// racer inside the trigger radius), the near one (inside the trigger radius) and the close one
// (inside the release radius).

int g_DynamicObject_ChevronsByDistance;          // 0x00BDF240 (first dword of 0x38 bytes; InitChevronControl reads it too)

namespace
{
	enum EChevron
	{
		kChevron_Far = 0,
		kChevron_Near = 1,
		kChevron_Close = 2
	};

	const unsigned int kFarChevronHash = 0xA1672E83;
	const unsigned int kNearChevronHash = 0x74B9A459;
	const unsigned int kCloseChevronHash = 0x2D3C9837;
}

unsigned int g_DefaultFolderHash = FnvHashString("DefaultFolder");                                 // 0x00BDF284

// InitChevronControl: (not in the tools, or when racing) the object's first child, a folder of
// entity locators, is hidden and the chevron folders are made after it: with chevrons by
// distance three - "Folder1" with a far chevron at every locator, "Folder2" with a near one,
// "Folder3" with a close one - otherwise only "Folder1", shown, with a near chevron at every
// locator. Fails when the first child is no folder, the chevron folders were made already (the
// folder has a sibling), or a definition or folder is missing.
int DynamicObjectInstanceNode::InitChevronControl()
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 && GameManager::ms_pSE_RTTI_SINGLETON->m_racingFlags == 0)
	{
		return 0;
	}
	SePtr<SeGraphNode > folder(m_pFirstChild);
	if (folder.Get() == 0 || folder->DerivesFrom(SeInstanceFolderNode::m_SE_RTTI) == 0 || folder->m_pNextSibling != 0)
	{
		return 0;
	}
	SePtr<SeGraphNode > locator(folder->m_pFirstChild);
	if (locator.Get() == 0)
	{
		return 0;
	}
	SeDefinitionNode* const farChevron = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kFarChevronHash).Get();
	SeDefinitionNode* const nearChevron = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kNearChevronHash).Get();
	SeDefinitionNode* const closeChevron = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kCloseChevronHash).Get();
	if (farChevron == 0 || nearChevron == 0 || closeChevron == 0)
	{
		return 0;
	}
	SeDefinitionNode* const folderDefinition = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_DefaultFolderHash).Get();
	SePtr<SeInstanceTransformNode > folder1(folderDefinition->Instance("Folder1", this, 1));
	folder.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	if (folder1.Get() == 0)
	{
		return 0;
	}
	if (g_DynamicObject_ChevronsByDistance != 0)
	{
		SePtr<SeInstanceTransformNode > folder2(folderDefinition->Instance("Folder2", this, 1));
		SePtr<SeInstanceTransformNode > folder3(folderDefinition->Instance("Folder3", this, 1));
		if (folder2.Get() == 0 || folder3.Get() == 0)
		{
			return 0;
		}
		do
		{
			if (locator->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
			{
				const SlSimdMath::SlMatrix4R local(SlSimdMath::SlMatrix4R::At(&static_cast<SeInstanceTransformNode*>(locator.Get())->m_local));
				SeInstanceTransformNode* const chevron = static_cast<SeInstanceTransformNode*>(farChevron->Instance(0, folder1.Get(), 1).Get());
				if (chevron != 0)
				{
					SlSimdMath::CopyMatrix(chevron->m_local, local.AsMatrix4());
					chevron->m_bLocalChanged = 1;
					chevron->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(chevron->m_initialMatrix, chevron->m_local);
					}
				}
				SeInstanceTransformNode* const chevron2 = static_cast<SeInstanceTransformNode*>(nearChevron->Instance(0, folder2.Get(), 1).Get());
				if (chevron2 != 0)
				{
					SlSimdMath::CopyMatrix(chevron2->m_local, local.AsMatrix4());
					chevron2->m_bLocalChanged = 1;
					chevron2->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(chevron2->m_initialMatrix, chevron2->m_local);
					}
				}
				SeInstanceTransformNode* const chevron3 = static_cast<SeInstanceTransformNode*>(closeChevron->Instance(0, folder3.Get(), 1).Get());
				if (chevron3 != 0)
				{
					SlSimdMath::CopyMatrix(chevron3->m_local, local.AsMatrix4());
					chevron3->m_bLocalChanged = 1;
					chevron3->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(chevron3->m_initialMatrix, chevron3->m_local);
					}
				}
			}
			locator = SePtr<SeGraphNode >(locator->m_pNextSibling);
		} while (locator.Get() != 0);
	}
	else
	{
		folder1.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		do
		{
			if (locator->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
			{
				const SlSimdMath::SlMatrix4R local(SlSimdMath::SlMatrix4R::At(&static_cast<SeInstanceTransformNode*>(locator.Get())->m_local));
				SeInstanceTransformNode* const chevron4 = static_cast<SeInstanceTransformNode*>(nearChevron->Instance(0, folder1.Get(), 1).Get());
				if (chevron4 != 0)
				{
					SlSimdMath::CopyMatrix(chevron4->m_local, local.AsMatrix4());
					chevron4->m_bLocalChanged = 1;
					chevron4->SignalDirty();
					if (SeNodeBase::ms_SystemIsInEditMode != 0)
					{
						SlSimdMath::CopyMatrix(chevron4->m_initialMatrix, chevron4->m_local);
					}
				}
			}
			locator = SePtr<SeGraphNode >(locator->m_pNextSibling);
		} while (locator.Get() != 0);
	}
	return 1;
}

// UpdateChevronControl: an active object (flag 1) hides its folder child, finds the three chevrons
// after it and shows the one for the nearest human racer's distance (the last racer inside a
// radius decides), hiding the other two.
void DynamicObjectInstanceNode::UpdateChevronControl()
{
	if ((m_nodeFlags & SeNodeBaseFlag_Enabled) == 0)
	{
		return;
	}
	SePtr<SeGraphNode > farChevron(m_pFirstChild);
	SePtr<SeGraphNode > nearChevron;
	SePtr<SeGraphNode > closeChevron;
	if (g_DynamicObject_ChevronsByDistance != 0 && farChevron.Get() != 0)
	{
		farChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		farChevron = SePtr<SeGraphNode >(farChevron->m_pNextSibling);
		if (farChevron.Get() != 0)
		{
			nearChevron = SePtr<SeGraphNode >(farChevron->m_pNextSibling);
			if (nearChevron.Get() != 0)
			{
				closeChevron = SePtr<SeGraphNode >(nearChevron->m_pNextSibling);
				if (closeChevron.Get() != 0)
				{
					int chevron = kChevron_Far;
					for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
					{
						if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
						{
							continue;
						}
						Racer* const racer = RaceHandler::m_ppCar[i];
						if (racer != 0 && racer->IsHumanControlled())
						{
							const SlSimdMath::SlVec position = m_world.row[3];
							const SlSimdMath::SlVec offset = position - SlSimdMath::SlVec(racer->GetPhysPosition());
							const float distance = SlSimdMath::Sqrt(SlSimdMath::Sum3(offset * offset)).X();
							if (distance < m_releaseRadius)
							{
								chevron = kChevron_Close;
							}
							else if (distance < m_triggerRadius)
							{
								chevron = kChevron_Near;
							}
						}
					}
					switch (chevron)
					{
					case kChevron_Near:
						farChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						nearChevron.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
						closeChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						break;
					case kChevron_Close:
						farChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						nearChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						closeChevron.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
						break;
					default:
						farChevron.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
						nearChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						closeChevron.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
						break;
					}
				}
			}
		}
	}
}
