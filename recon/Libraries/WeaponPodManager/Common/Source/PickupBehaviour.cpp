#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "PickupBehaviour.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeMessageManager.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"

#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// A free effect of that hash on the racer, held for two seconds; a human collecting a pod whose
// definition says so tells the pod's children.
void PickupBehaviour::TriggerPickupEffect(Racer& racer, GenHashTable_GameEffectHashes hash)
{
	GameEffectParticleSystem* const effect = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(hash));
	if (effect == 0 || racer.GetEntity(::eVehicleType_Current) == 0)
	{
		return;
	}
	effect->Reparent(racer.GetShadowNode());
	effect->Restart();
	static const SlSimdConst::Vec4 kOffset = { { 0.0f, 0.3f, 0.0f, 1.0f } };
	SlSimdMath::SlVector4 offset;
	SlSimdMath::ConstantAt(&kOffset).Store(offset);
	effect->SetParticleSystemWorldTransform(offset, 0);
	effect->m_pRacer = &racer;
	effect->Start(0.0f);
	effect->SetDuration(2.0f);
	WeaponPodInstanceNode* const pod = m_pPod;
	if (pod->GetDefinitionPtr() != 0
		&& static_cast<WeaponPodDefinitionNode*>(pod->m_pDefinition.Get())->m_sendChildMessages != 0
		&& racer.IsHumanControlled())
	{
		for (SeGraphNode* child = pod->m_pFirstChild; child != 0; child = child->m_pNextSibling)
		{
			SeMessageBase message;
			message.m_pSender = child;
			message.m_pTarget = m_pPod;
			message.m_kind = SeMessageKind_CollisionTrigger;
			message.m_id = RaceHandler::m_pWorld->m_pAudioManager->GetCtrlrMaskFromRacer(&racer, 2);
			child->OnMessage(&message);
		}
	}
}
