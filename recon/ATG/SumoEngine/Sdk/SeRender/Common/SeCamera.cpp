#include "SeCore/Common/SeRTTI.h"
#include "SeCamera.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <malloc.h>
#include <math.h>
#include <string.h>

// A camera plane is its normal (x, y, z) and its distance from the origin (w): set from a normal
// and a point on the plane; a point's distance is its dot product with the normal minus w. A
// camera's aspect also sets its orthographic width as its height over the aspect. The member
// names m_View, m_Projection and m_View_Projection are the attribute table's.

SeCameraManager* SeCameraManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A384 (the camera manager)

SeDefinitionCameraNode::SeDefinitionCameraNode()
{
	m_fov = 6e+01f;
	m_flags = 1;
	m_aspect = 16.0f / 9.0f;
	m_padEC = 0xBADF00D;
	m_nearPlane = 0.1f;
	m_farPlane = 2e+04f;
	m_width = 1.0f;
	m_height = 1.0f;
}

void SeInstanceCameraNode::SetAspect(float aspect)
{
	m_aspect = aspect;
	m_width = m_height / aspect;
}

SE_RTTI* SeDefinitionCameraNode::GetSE_RTTI() const  // 0x0053CFE0
{
	return &SeDefinitionCameraNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionCameraNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionCameraNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionCameraNode::GetManager() const  // 0x0053CFF0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionCameraNode::GetManagerListVisible()  // 0x0053D010
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionCameraNode::GetMetaFileSerialise() const  // 0x0053D020
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionCameraNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0053D030
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceCameraNode::GetSE_RTTI() const  // 0x0053D040
{
	return &SeInstanceCameraNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceCameraNode::GetSE_RTTIPtr() const
{
	return &SeInstanceCameraNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceCameraNode::GetManager() const  // 0x0053D050
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceCameraNode::GetManagerListVisible()  // 0x0053D070
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceCameraNode::GetMetaFileSerialise() const  // 0x0053D080
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceCameraNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0053D090
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeCameraPlane::SeCameraPlane()
{
	SlSimdMath::SlVec::Splat(0.0f).Store(m_plane);
}

void SeCameraPlane::Set(const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& point)
{
	const SlSimdMath::SlVec plane(normal);
	plane.Store(m_plane);
	const float distance = SlSimdMath::Dot3(SlSimdMath::SlVec(point), plane).X();
	SlSimdMath::SetW(plane, SlSimdMath::SlVec::Splat(distance)).Store(m_plane);
}

float SeCameraPlane::DistanceTo(const SlSimdMath::SlVector4& point) const
{
	return SlSimdMath::Dot3(SlSimdMath::SlVec(point), SlSimdMath::SlVec(m_plane)).X() - m_plane.W();
}

// The camera node starts with six empty frustum planes, identity view, projection and
// view-projection matrices, a 60 degree field of view, a 16:9 aspect, planes at 0.1 and 20000,
// unit half sizes and the perspective flag (the original: and the marker 0x0BADF00D). The camera manager makes the
// default and the debug camera (named, flagged 0x40000).
SeInstanceCameraNode::SeInstanceCameraNode()
{
	using namespace SlSimdMath;
	StoreIdentity(m_View);
	StoreIdentity(m_Projection);
	StoreIdentity(m_View_Projection);
	m_fov = 60.0f;
	m_cameraFlags.m_bSeInstanceCameraNodeFlags = 1;
	m_aspect = 16.0f / 9.0f;
	m_tallerView = 1.0f;
	m_nearPlane = 0.1f;
	m_farPlane = 20000.0f;
	m_width = 1.0f;
	m_height = 1.0f;
}

// Not in the original: the field of view is the vertical one of a 16:9 view. A narrower screen keeps that view's width
// and sees more above and below (a wider one sees more at the sides, through its aspect).
float SeInstanceCameraNode::GetViewFov() const
{
	if (!(m_tallerView > 1.0f && m_tallerView < 16.0f) || !(m_fov > 0.0f && m_fov < 180.0f))
	{
		return m_fov;
	}
	const double half = tan(static_cast<double>(m_fov) * 0.5 * static_cast<double>(kDegreesToRadians));
	return static_cast<float>(2.0 * atan(half * static_cast<double>(m_tallerView)) / static_cast<double>(kDegreesToRadians));
}

// from the camera's world up and forward rows, both normalised, its side (forward x up), position, field of view in
// degrees, aspect and near and far distances, the eight corners of the view volume give the six planes (top, bottom,
// the two sides, near, far; through three points each).
void SeInstanceCameraNode::BuildFrustumPlanes()
{
	using namespace SlSimdMath;
	if (!m_cameraFlags.m_perspective)
	{
		return;
	}
	const SlVector4 up = Normalise3(SlVec(m_world.row[1]));
	const SlVector4 forward = Normalise3(SlVec(m_world.row[2]));
	const SlVector4 side = Cross3(SlVec(forward), SlVec(up));
	const SlVector4 position = SlVec(m_world.row[3]);
	const float angle = static_cast<float>(GetViewFov() * static_cast<double>(kDegreesToRadians));
	const float half = angle * 0.5f;
	// the double tan (one rounding into the float); the doubled tangent stays unrounded for both heights
	const float tangent = static_cast<float>(tan(static_cast<double>(half)));
	const float nearHeight = m_nearPlane * (tangent + tangent);
	const float farHeight = (tangent + tangent) * m_farPlane;
	const SlVec farCentre = SlVec::Splat(m_farPlane) * SlVec(forward) + SlVec(position);
	const SlVec nearCentre = SlVec::Splat(m_nearPlane) * SlVec(forward) + SlVec(position);
	const SlVec nearUp = SlVec::Splat(nearHeight * 0.5f) * SlVec(up);
	const SlVec farUp = SlVec::Splat(farHeight * 0.5f) * SlVec(up);
	const SlVec farTop = farUp + farCentre;
	const SlVec farBottom = farCentre - farUp;
	const SlVec nearTop = nearUp + nearCentre;
	const SlVec nearBottom = nearCentre - nearUp;
	const float farWidth = farHeight * m_aspect;
	const SlVec farAcross = SlVec::Splat(farWidth * 0.5f) * SlVec(side);
	const float nearWidth = m_aspect * nearHeight;
	const SlVec nearAcross = SlVec::Splat(nearWidth * 0.5f) * SlVec(side);
	const SlVector4 farTopRight = farTop + farAcross;
	const SlVector4 farTopLeft = farTop - farAcross;
	const SlVector4 farBottomRight = farBottom + farAcross;
	const SlVector4 farBottomLeft = farBottom - farAcross;
	const SlVector4 nearTopRight = nearTop + nearAcross;
	const SlVector4 nearTopLeft = nearTop - nearAcross;
	const SlVector4 nearBottomRight = nearBottom + nearAcross;
	const SlVector4 nearBottomLeft = nearBottom - nearAcross;
	m_frustumPlanes[0].Set(nearTopRight, nearTopLeft, farTopLeft);
	m_frustumPlanes[1].Set(nearBottomLeft, nearBottomRight, farBottomRight);
	m_frustumPlanes[2].Set(nearTopLeft, nearBottomLeft, farBottomLeft);
	m_frustumPlanes[3].Set(nearBottomRight, nearTopRight, farBottomRight);
	m_frustumPlanes[4].Set(nearTopLeft, nearTopRight, nearBottomRight);
	m_frustumPlanes[5].Set(farTopRight, farTopLeft, farBottomLeft);
}

// BuildCameraMatrices: a camera under an animator (its parent, unless flagged without one) takes
// its field of view from the animation: of the animator's channels (named in its definition's
// skeleton) the first whose node name (lower cased) occurs in the camera's own name (after its
// last '|', '\\' or '/') sets it from "FOV" (degrees, over 1) or "F_L" (a focal length in mm over
// 1: 2 * atan(0.7085 / (focal * 0.03937)) in degrees). Then the view, projection and combined
// matrices and the frustum planes are built.
void SeInstanceCameraNode::BuildCameraMatrices()
{
	if (m_cameraFlags.m_perspective)
	{
		SeGraphNode* const parent = GetParent().Get();
		if (parent != 0 && parent->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI) != 0)
		{
			SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(parent);
			const char* const name = GetShortName();
			const unsigned int channels = animator->m_channelCount;
			const SeDefinitionAnimatorNode* const definition = static_cast<const SeDefinitionAnimatorNode*>(animator->m_pDefinition.Get());
			if (channels != 0 && (animator->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 && definition->m_pSkeleton.Get() != 0)
			{
				const SlSkeleton* const skeleton = definition->m_pSkeleton.Get();
				int found = -1;
				for (unsigned int i = 0; i < channels && found < 0; ++i)
				{
					const char* const owner = skeleton->m_pChannelNodeNames[i];
					const char* const attribute = skeleton->m_pChannelAttributeNames[i];
					const size_t size = strlen(owner) + 1;
					char* const lower = static_cast<char*>(_alloca(size));
					strcpy_s(lower, size, owner);
					for (unsigned int c = 0; c < strlen(lower); ++c)
					{
						if (lower[c] >= 'A' && lower[c] <= 'Z')
						{
							lower[c] = static_cast<char>(lower[c] + ' ');
						}
					}
					if (strstr(name, lower) == 0)
					{
						continue;
					}
					if (_stricmp(attribute, "FOV") == 0)
					{
						found = static_cast<int>(i);
						const float fov = animator->GetChannelValue(i);
						if (1.0f < fov)
						{
							m_fov = fov;
						}
					}
					if (_stricmp(attribute, "F_L") == 0)
					{
						found = static_cast<int>(i);
						const float focal = animator->GetChannelValue(i);
						if (1.0f < focal)
						{
							const float ratio = static_cast<float>(0.7085f / (focal * 0.03937f));
							const float half = static_cast<float>(atan(ratio));
							m_fov = static_cast<float>((half + half) / static_cast<double>(kPi) * 180.0f);
						}
					}
				}
			}
		}
	}
	BuildCameraMatrices(m_View, m_Projection, m_View_Projection);
	BuildFrustumPlanes();
}

void SeInstanceCameraNode::TransformWorldPosition(const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& out)
{
	const __m128 previous = SlSimdMath::SlVec(out).m;
	SlSimdMath::SlVec(_mm_shuffle_ps(previous, _mm_unpackhi_ps(previous, _mm_set1_ps(1.0f)), 0xC4)).Store(out);
	const __m128 p = SlSimdMath::SlVec(point).m;
	const __m128 result = _mm_add_ps(
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(p, p, 0x55), SlSimdMath::SlVec(m_View_Projection.row[1]).m),
			_mm_mul_ps(_mm_shuffle_ps(p, p, 0x00), SlSimdMath::SlVec(m_View_Projection.row[0]).m)),
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(p, p, 0xAA), SlSimdMath::SlVec(m_View_Projection.row[2]).m),
			SlSimdMath::SlVec(m_View_Projection.row[3]).m));
	SlSimdMath::SlVec(result).Store(out);
	SlSimdMath::SlVec(_mm_mul_ps(_mm_set1_ps(out.W()), result)).Store(out);
}

SeCameraManager::SeCameraManager()
{
}

SE_RTTI* SeCameraManager::GetSE_RTTI() const  // 0x0053DE60
{
	return &SeCameraManager::m_SE_RTTI;
}

SE_RTTI* SeCameraManager::GetSE_RTTIPtr() const
{
	return &SeCameraManager::m_SE_RTTI;
}

SeManagerBase* SeCameraManager::GetManager() const  // 0x0053DE70
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeCameraManager::GetManagerListVisible()  // 0x0053DE90
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeCameraManager::GetMetaFileSerialise() const  // 0x0053DEA0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeCameraManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053DEB0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeInstanceCameraNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeCameraManager::OnOpen()
{
	return 1;
}

void SeCameraManager::OnClose()
{
}

int SeCameraManager::OnCreateObjects()
{
	SePtr<SeInstanceCameraNode> camera(SeCreateNode<SeInstanceCameraNode>());
	SeNodeBase* node = camera.Get();
	node->SetUidName("SeDefaultCamera", 1);
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	m_defaultCamera = camera;
	camera = SeCreateNode<SeInstanceCameraNode>();
	node = camera.Get();
	node->SetUidName("SeDebugCamera", 1);
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	m_debugCamera = camera;
	return 1;
}

void SeCameraManager::OnDeleteObjects()
{
	m_defaultCamera = 0;
	m_debugCamera = 0;
}

// the plane through three points: the normalised normal of (b - a) x (c - a) and its distance
void SeCameraPlane::Set(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, const SlSimdMath::SlVector4& c)
{
	using namespace SlSimdMath;
	Cross3(SlVec(b) - a, SlVec(c) - a).Store(m_plane);
	Normalise3(SlVec(m_plane)).Store(m_plane);
	SetW(SlVec(m_plane), SlVec::Splat(Dot3(SlVec(a), SlVec(m_plane)).X())).Store(m_plane);
}

// An instance of a camera definition: made (named, or after the definition with a timestamp),
// the hierarchy and transform data instanced, then the camera's settings copied (only the
// perspective bit of the flags) and its orthographic width set from its height and aspect.
SePtr<SeInstanceNode> SeDefinitionCameraNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceCameraNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceCameraNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceCameraNode>(this, ownName, m_uid);
	}
	SeInstanceCameraNode* const camera = instance.Get();
	InstanceDataAndHeirarchy(camera, parent, flags);
	InstanceData(camera);
	camera->m_width = m_width;
	camera->m_height = m_height;
	camera->m_cameraFlags.m_perspective = m_flags;
	camera->m_nearPlane = m_nearPlane;
	camera->m_farPlane = m_farPlane;
	camera->m_fov = m_fov;
	camera->m_aspect = m_aspect;
	camera->m_width = camera->m_height / camera->m_aspect;
	return SePtr<SeInstanceNode>(camera);
}

// the projection from the field of view (degrees), aspect and planes; a view from
// (100, 100, 100) at the origin; their product; the local matrix at (0, 4, -60) (also the initial
// one in edit mode), the matrices marked changed and dirty, then the camera matrices built.
int SeInstanceCameraNode::OnCreate()
{
	using namespace SlSimdMath;
	SlMatrixStack::PushMatrix();
	const float fov = m_fov * kDegreesToRadians;
	SlMatrixStack::PerspectiveRH(fov, m_aspect, m_nearPlane, m_farPlane, 0.0f, 0.0f);
	SlMatrixStack::GetMatrix(&m_Projection);
	SlMatrixStack::PushMatrix();
	SlVector4 eye;
	SlVec(_mm_set_ps(1.0f, 100.0f, 100.0f, 100.0f)).Store(eye);
	SlVector4 target;
	SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(target);
	SlVector4 up;
	SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(up);
	SlMatrixStack::LookAtRH(eye, target, up);
	SlMatrixStack::GetMatrix(&m_View);
	SlMatrixStack::PopMatrix();
	SlMatrixStack::MultiMatrix(m_View);
	SlMatrixStack::GetMatrix(&m_View_Projection);
	SlMatrixStack::PopMatrix();
	SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(m_local.row[0]);
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_local.row[1]);
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_local.row[2]);
	SlVec(0.0f, 4.0f, -60.0f, 1.0f).Store(m_local.row[3]);
	LocalMatrixChanged();
	BuildCameraMatrices();
	return 1;
}

// The camera's view, projection and their product: perspective when the camera flags have bit 0
// (else orthographic over the half sizes), looking from the world position along the world
// forward row with the world up row, left-handed with bit 3.
void SeInstanceCameraNode::BuildCameraMatrices(SlSimdMath::SlMatrix4& view, SlSimdMath::SlMatrix4& projection, SlSimdMath::SlMatrix4& viewProjection) const
{
	SlSimdMath::SlMatrixStack::PushMatrix();
	if (m_cameraFlags.m_perspective)
	{
		SlSimdMath::SlMatrixStack::PerspectiveRH(GetViewFov() * kDegreesToRadians, m_aspect, m_nearPlane, m_farPlane, 0.0f, 0.0f);
	}
	else
	{
		const float width = m_width;
		const float height = m_height;
		SlSimdMath::SlMatrixStack::OrthoRH(-width, width, -height, height, m_nearPlane, m_farPlane);
	}
	SlSimdMath::SlMatrixStack::GetMatrix(&projection);
	SlSimdMath::SlMatrixStack::PushMatrix();
	// looking from the node's position along its z axis, its y axis up
	const bool leftHanded = m_cameraFlags.m_leftHanded;
	const SlSimdMath::SlVector4 target = SlSimdMath::SlVec(m_world.row[2]) + SlSimdMath::SlVec(m_world.row[3]);
	if (leftHanded)
	{
		SlSimdMath::SlMatrixStack::LookAtLH(m_world.row[3], target, m_world.row[1]);
	}
	else
	{
		SlSimdMath::SlMatrixStack::LookAtRH(m_world.row[3], target, m_world.row[1]);
	}
	SlSimdMath::SlMatrixStack::GetMatrix(&view);
	SlSimdMath::SlMatrixStack::PopMatrix();
	SlSimdMath::SlMatrixStack::MultiMatrix(view);
	SlSimdMath::SlMatrixStack::GetMatrix(&viewProjection);
	SlSimdMath::SlMatrixStack::PopMatrix();
}
