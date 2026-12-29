#include "GameEffectBoost.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "GameEffectDriftBoostParticles.h"
#include "SeCore/Common/SePtrBase.h"
#include "Libraries/Race/Source/GameEffectSlipstream.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/BoostSetup.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeTArray.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "GameCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeEntityManager.h"
#include "CameraManager.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "CameraApprovalViewerSubject.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeResource/Common/SeFile.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeRefArray.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/Navigation/Game/Source/SeGraphTraverse.h"
#include "Libraries/Race/Source/BoostService.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>

// The boost effect keeps the racer, "initialised", "boosting", the smoothed boost amount and one
// GameEffectBoost::Vehicle per drive mode (car, boat, plane; 0x464 bytes each, the drift boost particles
// first and the trails switch of each).
// Update: the boost amount is where the speed sits between the top speed and the boosted top speed
// (scaled per drive mode by the boost setup's values, plus 0.1 m/s), both in mph; it only counts above the
// top speed, or while boosting when the setup says so; it is moved towards that at the setup's rate and
// handed to the current vehicle's effects.

// What the search looks for and what it found; the array owns nothing unless told to.
struct NamedNodeSearch
{
	~NamedNodeSearch();

	SlStringT<char> m_text; // +0x00
	Se_TPointerArray<SeInstanceTransformNode> m_nodes; // +0x20 (the transform nodes found)
};

unsigned int g_TextHash = SlStringIdHash<80>::Calc("assets/default/genericfx/scenes/speedlines_entity.mb:se_entity_speedlines.model", kFnvOffsetBasis);  // 0x00C539B4

unsigned int g_MaterialsGenericfxSlipstreamConstantDaeSlipstreaHash = SlStringIdHash<73>::Calc("materials/genericfx/slipstream_constant.dae:slipstream_constant.material", kFnvOffsetBasis); // 0x00C539B8

void GameEffectBoost::TriggerFail(float time)
{
	const Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	if (m_pRacer->m_driveMode == eDriveMode_Car)
	{
		m_car.m_particles.TriggerSmokeFail(time);
	}
	if (m_pRacer->m_driveMode == eDriveMode_Boat)
	{
		m_boat.m_particles.TriggerSmokeFail(time);
	}
	if (m_pRacer->m_driveMode == eDriveMode_Plane)
	{
		m_plane.m_particles.TriggerSmokeFail(time);
	}
}

void GameEffectBoost::EnableBoostTrails(unsigned int on)
{
	m_car.EnableBoostTrails(on);
	m_boat.EnableBoostTrails(on);
	m_plane.EnableBoostTrails(on);
}

// not boosting, the slipstreams reset and every vehicle's drift boost particles reset
void GameEffectBoost::Reset()
{
	m_amount = 0.0f;
	m_targetAmount = 0.0f;  // not in the original
	m_boosting = 0;
	if (m_car.m_slipstream.Get() != 0)
	{
		m_car.m_slipstream->Respot();
	}
	if (m_boat.m_slipstream.Get() != 0)
	{
		m_boat.m_slipstream->Respot();
	}
	if (m_plane.m_slipstream.Get() != 0)
	{
		m_plane.m_slipstream->Respot();
	}
	m_car.m_particles.ResetEffect();
	m_boat.m_particles.ResetEffect();
	m_plane.m_particles.ResetEffect();
}

// Turning the air effects off stops the effect node;
// turning them on does nothing here.
void GameEffectBoost::ToggleAirEffects(unsigned int on)
{
	if (on == 0)
	{
		SeInstanceNodeSlipstream* const node = m_plane.m_slipstream.Get();
		if (node != 0)
		{
			node->Stop();
		}
	}
}

void GameEffectBoost::ToggleLandEffects(unsigned int on)
{
	if (on == 0)
	{
		SeInstanceNodeSlipstream* const node = m_car.m_slipstream.Get();
		if (node != 0)
		{
			node->Stop();
		}
	}
}

void GameEffectBoost::ToggleBoatEffects(unsigned int on)
{
	if (on == 0)
	{
		SeInstanceNodeSlipstream* const node = m_boat.m_slipstream.Get();
		if (node != 0)
		{
			node->Stop();
		}
	}
}

static int __stdcall GameEffectBoost_CollectNamedNode(SeInstanceNode* node, void* data)
{
	NamedNodeSearch& search = *static_cast<NamedNodeSearch*>(data);
	if (node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) == 0)
	{
		return 0;
	}
	const char* name = node->GetName();
	SlStringT<char> lower(name);
	lower.SetToLower();
	if (lower.FindFirst(search.m_text) != -1)
	{
		search.m_nodes.Add(static_cast<SeInstanceTransformNode*>(node));
		return 1;
	}
	return 0;
}

NamedNodeSearch::~NamedNodeSearch()
{
}

// (the traversal's answer is not used)
int GameEffectBoost_CollectNamedNodeVisitor(void* node, void* data)
{
	return GameEffectBoost_CollectNamedNode(static_cast<SeInstanceNode*>(static_cast<SeGraphNode*>(node)), data);
}

// The racer's own effects are seen only in its viewports (and the first): the speed lines off in
// the others, and each vehicle's slipstream drawn only in these.
void GameEffectBoost::InitForViewport()
{
	if (m_speedLines.Get() != 0)
	{
		const SePtr<SeGraphNode> speedLines(m_speedLines);
		RacerHelpers::REC_DisableOnWindows(speedLines, m_pRacer, 1);
	}
	if (m_car.m_slipstream.Get() != 0)
	{
		const unsigned int mask = m_pRacer->m_renderMask | SlSceneLayer_View0;
		m_car.m_slipstream->ModifyRenderMask(~mask & SlSceneLayer_Views, mask, 1);
	}
	if (m_plane.m_slipstream.Get() != 0)
	{
		const unsigned int mask = m_pRacer->m_renderMask | SlSceneLayer_View0;
		m_plane.m_slipstream->ModifyRenderMask(~mask & SlSceneLayer_Views, mask, 1);
	}
	if (m_boat.m_slipstream.Get() != 0)
	{
		const unsigned int mask = m_pRacer->m_renderMask | SlSceneLayer_View0;
		m_boat.m_slipstream->ModifyRenderMask(~mask & SlSceneLayer_Views, mask, 1);
	}
}

// The speed lines of a racer shown in a view: only while the view looks through the racer's own game
// camera in one of its first three modes, untwisted, the racer not teleporting, racing and boosting.
// They fade with the amount.
void GameEffectBoost::UpdateBoostSpeedLines()
{
	if (m_pRacer == 0 || m_pRacer->m_view == Racer::kNoView)
	{
		return;
	}
	const float amount = m_amount;
	const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pRacer).Get());
	const GameCamera* const camera = m_pRacer->m_pGameCamera;
	const SlCameraSubject* const subject = camera->m_pCameras[camera->m_type]->m_pSubject;
	const bool show = viewport->m_pCamera.Get() == camera->m_pCameraNode.Get()
		&& (camera->m_type == GameCamera::kCamera_Chase || camera->m_type == GameCamera::kCamera_Plane || camera->m_type == GameCamera::kCamera_Boat)
		&& subject->m_twist == 0.0f && subject->m_twistTan == 0.0f
		&& m_pRacer->IsInTeleportState(0) == 0
		&& RaceHandler::m_eRaceSituation == eRaceSituation_Racing
		&& !(amount <= 0.0f);
	if (!show)
	{
		if (m_speedLines.Get() != 0)
		{
			m_speedLines.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
	}
	else if (m_speedLines.Get() != 0)
	{
		m_speedLines.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		SlColourfRGBA colour;
		colour[0] = 1.0f;
		colour[1] = 1.0f;
		colour[2] = 1.0f;
		colour[3] = g_pBoostSystemSetup->m_hudEffectMul * amount;
		// not in the original: the amount moves toward its target at the boost rate, so the lines fade at the
		// frame's time
		const float target[4] = { 1.0f, 1.0f, 1.0f, g_pBoostSystemSetup->m_hudEffectMul * m_targetAmount };
		const float rate[4] = { 0.0f, 0.0f, 0.0f, g_pBoostSystemSetup->m_hudEffectMul * g_pBoostSystemSetup->m_rate };
		SeInstanceEntityNode::ColourMotion motion(target, rate);
		SePtr<SeGraphNode> node(m_speedLines.Get());
		SeInstanceEntityNode::SetColourMul(node, colour, 1, 1);
	}
}

// The speed lines sit on the racer's camera.
void GameEffectBoost::FollowRacer()
{
	SeInstanceTransformNode* const lines = m_speedLines.Get();
	if (m_pRacer == 0 || lines == 0)
	{
		return;
	}
	const float kDistanceAhead = 0.0f;
	const SlSimdMath::SlMatrix4& camera = m_pRacer->m_pGameCamera->m_pCameraNode->m_local;
	SlSimdMath::SlMatrix4 matrix = camera;
	(SlSimdMath::SlVec::Splat(kDistanceAhead) * SlSimdMath::SlVec(camera.row[2]) + SlSimdMath::SlVec(camera.row[3])).Store(matrix.row[3]);
	SlSimdMath::CopyMatrix(lines->m_local, matrix);
	lines->m_bLocalChanged = 1;
	lines->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(lines->m_initialMatrix, lines->m_local);
	}
}

// drops the racer
GameEffectBoost::~GameEffectBoost()
{
	m_pRacer = 0;
}

// Destroying the boost effects: the speed lines and each vehicle's slipstream leave the graph (the call takes 1)
// and are let go, and each vehicle's drift boost particles go.
void GameEffectBoost::Destroy()
{
	if (m_speedLines.Get() != 0)
	{
		m_speedLines->RemoveFromGraph(1);
		m_speedLines = static_cast<SeInstanceTransformNode*>(0);
	}
	if (m_car.m_slipstream.Get() != 0)
	{
		m_car.m_slipstream->RemoveFromGraph(1);
		m_car.m_slipstream = static_cast<SeInstanceNodeSlipstream*>(0);
	}
	m_car.m_slipstreamDefinition = static_cast<SeDefinitionNodeSlipstream*>(0);
	m_car.m_particles.Destroy();
	if (m_plane.m_slipstream.Get() != 0)
	{
		m_plane.m_slipstream->RemoveFromGraph(1);
		m_plane.m_slipstream = static_cast<SeInstanceNodeSlipstream*>(0);
	}
	m_plane.m_slipstreamDefinition = static_cast<SeDefinitionNodeSlipstream*>(0);
	m_plane.m_particles.Destroy();
	if (m_boat.m_slipstream.Get() != 0)
	{
		m_boat.m_slipstream->RemoveFromGraph(1);
		m_boat.m_slipstream = static_cast<SeInstanceNodeSlipstream*>(0);
	}
	m_boat.m_slipstreamDefinition = static_cast<SeDefinitionNodeSlipstream*>(0);
	m_boat.m_particles.Destroy();
	m_initialised = 0;
}

// the boost effect follows its racer's transform after the physics step
void GameEffectBoost::UpdatePostIntegrate(float)
{
	FollowRacer();
}

// A vehicle's boost effects: the drift boost level is the highest of the racer's drift level, its stunts
// this jump (not as a plane) and its start boost level; with the trails on the drift boost particles show it
// with the charging state and the boost level (plus 3 under the all-star status). Without that status the
// slipstream node runs while there is a boost amount: its colour is the racer's slipstream colour with the alpha
// scaled by the amount times the setup's factor, capped at the setup's scale, and it is started with 0.5;
// otherwise it is stopped.
void GameEffectBoost::Vehicle::Update(float amount, Racer* racer, float dt)
{
	unsigned int level = racer->GetCurrentDriftLevel();
	const unsigned int charging = racer->GetIsChargingDrift();
	if (racer->m_driveMode != eDriveMode_Plane && level < static_cast<unsigned int>(racer->GetNumStuntsThisJump()))
	{
		level = racer->GetNumStuntsThisJump();
	}
	if (level < static_cast<unsigned int>(racer->m_startBoostLevel))
	{
		level = static_cast<unsigned int>(racer->m_startBoostLevel);
	}
	if (m_trailsOn != 0)
	{
		int boost = 0;
		if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0)
		{
			boost = 3;
		}
		m_particles.Update(level, charging, racer->GetCurrentBoostLevel() + boost, dt);
	}
	if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0 || m_slipstream.Get() == 0)
	{
		return;
	}
	if (!(amount > 0.0f))
	{
		m_slipstream->Stop();
		return;
	}
	float scale = amount * g_pBoostSystemSetup->m_slipStreamEffectMul;
	if (!(scale < g_pBoostSystemSetup->m_scale))
	{
		scale = g_pBoostSystemSetup->m_scale;
	}
	SlColour<0, 1, 2, 3> colour = racer->GetSlipStreamColour();
	colour.m_v[3] = static_cast<unsigned char>(static_cast<int>(static_cast<float>(colour.m_v[3]) * scale));
	m_slipstream->m_colour = colour;
	m_slipstream->Start(0.5f);
}

void GameEffectBoost::Update(float dt)
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const int mode = racer->m_driveMode;
	float scale = 1.0f;
	if (mode == eDriveMode_Car)
	{
		scale = g_pBoostSystemSetup->m_carScale;
	}
	if (mode == eDriveMode_Boat)
	{
		scale = g_pBoostSystemSetup->m_boatScale;
	}
	if (mode == eDriveMode_Plane)
	{
		scale = g_pBoostSystemSetup->m_planeScale;
	}
	const float speed = racer->GetVehicleSpeedMps();
	Racer* const owner = m_pRacer;
	const float top = owner->m_topSpeed * kMphToMetresPerSecond;
	float boosted = (owner)->m_boostSpeed * kMphToMetresPerSecond * scale + 0.1f;
	if (boosted < top)
	{
		boosted = top;
	}
	bool counts;
	if (g_pBoostSystemSetup->m_boostWhileBoosting == 0)
	{
		counts = top < speed;
	}
	else
	{
		counts = (m_boosting != 0 && top < speed) || owner->IsBoosting();
	}
	float amount;
	if (counts)
	{
		m_boosting = 1;
		float clamped = top;
		if (top < speed)
		{
			clamped = speed;
			if (boosted < speed)
			{
				clamped = boosted;
			}
		}
		amount = boosted - top < 0.0f ? 0.0f : (clamped - top) / (boosted - top);
		if (amount < 0.0f)
		{
			amount = 0.0f;
		}
		else if (amount > 1.0f)
		{
			amount = 1.0f;
		}
	}
	else
	{
		m_boosting = 0;
		amount = 0.0f;
	}
	float* const smoothed = &m_amount;
	SlMoveTowards(smoothed, amount, g_pBoostSystemSetup->m_rate * dt);
	m_targetAmount = amount;  // not in the original
	if (m_pRacer->m_driveMode == eDriveMode_Car)
	{
		m_car.Update(*smoothed, m_pRacer, dt);
	}
	if (m_pRacer->m_driveMode == eDriveMode_Boat)
	{
		m_boat.Update(*smoothed, m_pRacer, dt);
	}
	if (m_pRacer->m_driveMode == eDriveMode_Plane)
	{
		m_plane.Update(*smoothed, m_pRacer, dt);
	}
	UpdateBoostSpeedLines();
}

// The speed lines of a racer a person can watch: an instance of the first child named "cone_speed_01"
// of the speed line definition, off for now, under the racer's node's parent.
void GameEffectBoost::InitBoostSpeedLines()
{
	Racer* const racer = m_pRacer;
	if (racer == 0 || racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI ||
		racer->m_control == EControlType_Remote)
	{
		return;
	}
	SeInstanceTransformNode* const entity = racer->m_models[eVehicleType_Car].m_pEntity;
	const SePtr<SeDefinitionNode> definition(SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_TextHash).Get());
	if (definition.Get() == 0 || definition->DerivesFrom(SeDefinitionNode::m_SE_RTTI) == 0 || entity->GetParent().Get() == 0)
	{
		return;
	}
	for (SePtr<SeGraphNode> child = SePtr<SeDefinitionNode>(definition)->m_pFirstChild; child.Get() != 0; child = child->m_pNextSibling)
	{
		if (child->DerivesFrom(SeDefinitionNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		const char* const name = child->GetName();
		SlStringT<char> text;
		SlStringT<char>::IntAssign(text, name, SlStringT<char>::IntGetLength(name));
		if (m_speedLines.Get() == 0 && text.FindFirst("cone_speed_01") >= 0)
		{
			const SePtr<SeDefinitionNode> lineDefinition = SePtr<SeGraphNode>(child);
			m_speedLines = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(lineDefinition->Instance(0, 0, 1).Get()));
			if (m_speedLines.Get() != 0)
			{
				m_speedLines.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
				if (racer->GetNode()->GetParent().Get() != 0)
				{
					const SePtr<SeGraphNode> lines(m_speedLines.Get());
					racer->GetNode()->GetParent()->AddChildTail(lines);
				}
				return;
			}
		}
	}
}

// the drive mode's slipstream is made under the scene root in the racer's
// slipstream colour with the constant slipstream material; its cross-section is the positions of
// the vehicle file's transform definitions named <prefix>01 .. <prefix>09 (case ignored), the
// first match of each in the file's order.
void GameEffectBoost::Vehicle::InitSlipStream(VehicleModel* model, Racer* racer, const char* prefix)
{
	if (m_slipstream != 0)
	{
		return;
	}
	m_slipstreamDefinition = SeCreateNode<SeDefinitionNodeSlipstream>();
	m_slipstream = SePtr<SeInstanceNodeSlipstream>(static_cast<SeInstanceNodeSlipstream*>(m_slipstreamDefinition->Instance(
		0, static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()), 1).Get()));
	m_slipstream->m_colour = racer->GetSlipStreamColour();
	m_slipstream->m_pRacer = racer;
	m_slipstream->SetMaterial(g_MaterialsGenericfxSlipstreamConstantDaeSlipstreaHash);

	SeFile* const file = model->m_pFile.Get();
	SeNodeRefArray locators;
	{
		SlStringT<char> name;
		SlStringT<char> lowerPrefix;
		lowerPrefix = prefix;
		lowerPrefix.SetToLower();
		locators.Reserve(20);
		SeNodeRefArray& definitions = file->m_definitions;
		for (unsigned int i = 0; i != static_cast<unsigned int>(InterlockedExchangeAdd(&definitions.m_count, 0)); ++i)
		{
			const SePtr<SeNodeBase> node(definitions.m_ppItems[i]);
			if (node->DerivesFrom(SeDefinitionTransformNode::m_SE_RTTI) != 0)
			{
				name = node->GetName();
				name.SetToLower();
				if (name.FindFirst(lowerPrefix) != -1)
				{
					locators.PushBack(node.Get());
				}
			}
		}
		if (InterlockedExchangeAdd(&locators.m_count, 0) != 0)
		{
			int index = 0;
			do
			{
				++index;
				char wanted[64];
				sprintf_s(wanted, sizeof(wanted), "%s%02d", lowerPrefix.AsChar(), index);
				for (unsigned int i = 0; i != static_cast<unsigned int>(InterlockedExchangeAdd(&locators.m_count, 0)); ++i)
				{
					name = locators.m_ppItems[i]->GetName();
					name.SetToLower();
					if (strstr(name.AsChar(), wanted) != 0)
					{
						SlSimdMath::SlVector4 position;
						position = static_cast<SeDefinitionTransformNode*>(locators.m_ppItems[i])->m_matrix.row[3];
						m_slipstream->AddProfilePoint(position);
						break;
					}
				}
			} while (index != 9);
		}
	}
}

// the drift and boost particles at the vehicle model's engine locators (the
// transform nodes below it named "engine_01", then those named "engine_02").
void GameEffectBoost::Vehicle::InitBoostTrails(SeInstanceNode* node)
{
	if (node == 0 || node->m_pFirstChild.Get() == 0)
	{
		return;
	}
	NamedNodeSearch search;
	const SeGraphVisitFn visit = GameEffectBoost_CollectNamedNodeVisitor;
	search.m_text = "engine_01";
	TraverseDepthFirst(node->m_pFirstChild.Get(), visit, &search);
	search.m_text = "engine_02";
	TraverseDepthFirst(node->m_pFirstChild.Get(), visit, &search);
	m_particles.Init(node, search.m_nodes);
}

GameEffectBoost::GameEffectBoost() : m_pRacer(0), m_initialised(0), m_boosting(0), m_amount(0.0f), m_targetAmount(0.0f)
{
	Reset();
}

void GameEffectBoost::Init(Racer* racer)
{
	m_pRacer = racer;
	if (m_initialised != 0 || racer == 0)
	{
		Reset();
		return;
	}
	m_car.InitBoostTrails(racer->m_models[eVehicleType_Car].m_pEntity);
	m_boat.InitBoostTrails(m_pRacer->m_models[eVehicleType_Boat].m_pEntity);
	m_plane.InitBoostTrails(m_pRacer->m_models[eVehicleType_Plane].m_pEntity);
	Racer* owner = m_pRacer;
	m_car.InitSlipStream(owner->GetVehicleModel(::eVehicleType_Car), owner, "Slip_Car_");
	owner = m_pRacer;
	m_boat.InitSlipStream(owner->GetVehicleModel(::eVehicleType_Boat), owner, "Slip_Boat_");
	owner = m_pRacer;
	m_plane.InitSlipStream(owner->GetVehicleModel(::eVehicleType_Plane), owner, "Slip_Plane_");
	InitBoostSpeedLines();
	m_initialised = 1;
}
