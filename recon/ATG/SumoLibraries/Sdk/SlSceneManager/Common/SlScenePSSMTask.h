#pragma once
#include "SlModelInstanceData.h"
#include "SlSceneManager/PcDx9/SlScenePSSMTask_Platform.h"
#include "SlMaths/Common/SlCullSphere.h"
#include "SlSceneViewState.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"

class SlPrimitive;
class SlRenderContext;
class SlSceneEntity;
class SlSceneManager;
class SlSceneSortList;
class SlVertexDeclaration;
struct SlModelInstanceData;
namespace SlSimdMath { class SlVector4; }

class SlScenePSSMTask : public SlSceneTask
{
public:
	int Id() const;  // 0x00643D70
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	void Invalidate();  // 0x00642F90
	void SetLightMatrix(const SlSimdMath::SlMatrix4& matrix);  // 0x00642FC0
	void EstimateWorldSphere(SlRenderContext&, SlSceneManager* manager);  // 0x006430C0
	void Init(SlRenderContext& context, unsigned int size, unsigned int splits);  // 0x006431A0
	void UpdateSplits(SlRenderContext&, SlSceneManager*);  // 0x00643350
	SlScenePSSMTask();  // 0x00643B90
	int Is(unsigned int id);  // 0x00643DA0
	void RenderScene(SlRenderContext& context, SlSceneManager* manager, unsigned int split, float minimumSize);  // 0x00643F20
	void ThreadProcess(SlRenderContext& context, SlSceneSortList* list, unsigned int minimumSize);  // 0x006440C0
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x00644370
	void RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere*, SlSceneEntity* entity, SlSceneViewState);  // 0x00644760

	SlSimdMath::SlMatrix4 m_lightMatrix; // +0x110
	SlSimdMath::SlMatrix4 m_lightSource; // +0x150
	SlSimdMath::SlMatrix4 m_splitViews[4]; // +0x190
	SlSimdMath::SlMatrix4 m_splitProjections[4]; // +0x290
	SlSimdMath::SlVector4 m_viewSpheres[4]; // +0x390
	SlSimdMath::SlVector4 m_worldSpheres[4]; // +0x3D0
	SlResPtr<SlTexture> m_shadowTexture; // +0x410
	SlResPtr<SlPrimitive> m_primitive; // +0x414
	unsigned int m_cascadeCount; // +0x418
	unsigned int m_maxCascades; // +0x41C
	unsigned int m_size; // +0x420
	float m_splitDistance[4]; // +0x424
	float m_minModelSize[4]; // +0x434
	unsigned int m_useWorldSphere[4]; // +0x444
	int m_splitDirty[4]; // +0x454
	float m_lambda; // +0x464
	float m_farthest; // +0x468
	float m_extent; // +0x46C
	SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x470
	SlScenePSSMTask_Platform m_platform; // +0x474
	int m_autoSplitDistances; // +0x480
	SlModelInstanceData m_instances[512]; // +0x490
	unsigned int m_lightLayerMask; // +0x22490
	SlCullSphere m_worldSphere; // +0x224A0
	// Not in the original (one column of splits, so the texture's height capped a split at the most a texture can be
	// tall over the split count): the splits in a grid in the shadow texture, two columns from two splits (SetCell),
	// each split m_size square; the texture as large as the device and its memory allow (SlScenePSSMTask_Platform::Init).
	unsigned int m_columns;
	unsigned int m_rows;
	// Not in the original: how far towards the light a split's view starts from its centre, m_extent or more (UpdateSplits)
	float m_reach;
	float m_casterTop;  // the farthest any of the world's casters goes towards the light, along its direction (EstimateWorldSphere)
	// how deep the view of a fourth split of the whole world is: on past the world's far side, where there can still be ground or
	// walls in its shadow (UpdateSplits, SlScenePSSMMaskTask::SetWorldBox); 0 without such a split
	float m_worldDepth;
	float m_smallestCaster;  // the split being drawn leaves out casters whose sphere is smaller
	// Not in the original: the <shadowquality> setting, each step with the ones before it. 0 the original's; 1 a soft shadow
	// filter without grain (SlScenePSSMMaskTask); 2 only casters under two texels left out (the original leaves out those
	// under 3 and 7 units in the second and third splits)
	static unsigned int s_quality;
	static const unsigned int kMostQuality = 2;
	// the split's cell: its column and row in the grid
	void GetCell(unsigned int split, unsigned int& column, unsigned int& row) const { column = split % m_columns; row = split / m_columns; }
};

extern unsigned int g_GameModeHash;  // 0x00BCC530
// Not in the original: the last shadow task made, for the test log (SeApp: "# shadow <size> <columns> <rows> <splits> <farthest>")
extern unsigned int g_SlScenePSSMTask_statSize;
extern unsigned int g_SlScenePSSMTask_statColumns;
extern unsigned int g_SlScenePSSMTask_statRows;
extern unsigned int g_SlScenePSSMTask_statSplits;
extern float g_SlScenePSSMTask_statFarthest;
// Not in the original: the scene's own shaders compiled at run time (bit 0 the SSAO depth-aware blur, bit 1 the tone
// mapping's measure, bit 2 the anti-aliasing's, bit 3 the dithered final picture's, bit 4 the smooth shadows', bit 5 the
// horizon occlusion's, bit 6 the water's reflections'), those made and those that could not be, for the test log (SeApp:
// "# shaders <made> <broken>")
extern unsigned int g_SlSceneShaders_statMade;
extern unsigned int g_SlSceneShaders_statBroken;
