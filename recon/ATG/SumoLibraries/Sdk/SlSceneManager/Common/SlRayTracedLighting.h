#pragma once
// Not in the original game: the scene's lighting by rays (SlRayTracing.h), the <raytracing> settings: the sun's shadows,
// exact at any distance instead of read from the shadow maps, the ambient occlusion, what the water reflects, and the light
// the scene gives itself. What the materials shadow themselves (water, glass, particles) still comes from the shadow maps.

class SlRenderContext;
class SlSceneManager;
class SlSceneTask;
class SlSceneDeferredGIShadingTask;
class SlSceneDeferredShadingTask;
class SlSceneGBufferTask;
class SlSceneLight;
class SlScenePSSMMaskTask;
class SlTexture;
struct IDirect3DTexture9;
struct SlMeshCullTree;
struct SlModelDrawState;
namespace SlSimdMath { class SlVector4; }

class SlRayTracedLighting
{
public:
	// the settings, 0 off
	static unsigned int s_shadows;      // 1 with sharp edges, 2 with soft ones, 3 the lamps' too
	static unsigned int s_occlusion;    // SlRayOcclusion::m_quality
	static unsigned int s_reflections;  // 1 on water, 2 on everything that shines
	static unsigned int s_bounced;      // SlRayBounced::m_quality
	static const unsigned int kMostShadows = 3;
	static const unsigned int kMostOcclusion = 3;
	static const unsigned int kMostReflections = 2;
	static const unsigned int kMostBounced = 2;
	static float s_testStep;         // a test run's: so many seconds from frame to frame for what settles over time, 0: as the clock says
	static bool s_gathering;         // the models are gone through for their meshes: SlModel_DrawMesh gives them to AddMesh
	static unsigned int s_statLeftOut;  // meshes the last view had no use for (no positions a ray can hit)
	static unsigned int s_statDrawn;    // views drawn in all
	static unsigned int s_statLamps;    // the lamps whose shadows were last drawn

	// before that task draws: what shines is written down too (SlRayTracedShine.h)
	static void BeginScene(SlRenderContext& context, const SlSceneGBufferTask& task);
	// the task that draws the scene, before Draw: what it draws is what the ambient occlusion goes by
	static void SetScene(const SlSceneGBufferTask& task);
	// the task that lights it: the light from all around and the sun's, for what is reflected (its lamps are those it lit the last view with)
	static void SetLights(const SlSceneTask& task, const SlSimdMath::SlVector4& ambient, const SlSimdMath::SlVector4& sun);
	// its lamps: from BeginLamps, when true, to DrawLamps they are drawn to a picture of their own and given to AddLitLamp; DrawLamps adds
	// what nothing keeps away of their light to the task's
	static bool BeginLamps(SlRenderContext& context, const SlSceneDeferredShadingTask& task);
	static void AddLitLamp(const SlSceneLight& light);
	static void DrawLamps(SlRenderContext& context, const SlSceneDeferredShadingTask& task);
	// the view's scene and its shadow mask, false when the mask isn't drawn this way
	static bool Draw(SlRenderContext& context, SlSceneManager* manager, const SlScenePSSMMaskTask& task);
	// the same view's ambient occlusion, unblurred (SlSceneSSAOTask), false when it can't be drawn this way
	static bool DrawOcclusion(SlRenderContext& context, const SlTexture& normals, const SlTexture& target);
	// what the same view shows is reflected: GetRays has the texture to draw the reflected rays to (SlRayReflections::m_pRays; 0 when
	// they can't be traced), DrawReflections the picture of what they meet, by the scene and the light it has
	static IDirect3DTexture9* GetRays(SlRenderContext& context, const SlTexture& scene);
	// DrawWater, when shadows are on, how much of the sun shines there, added to that of the view's other water unless this is its first
	static IDirect3DTexture9* DrawWater(SlRenderContext& context, const SlTexture& scene, bool first);
	static IDirect3DTexture9* GetWaterShadows(SlRenderContext& context, const SlTexture& scene);  // as DrawWater last left it for the view
	static IDirect3DTexture9* DrawReflections(SlRenderContext& context, const SlTexture& scene, const SlSceneDeferredGIShadingTask* bounced);
	// the light of the sky and what the scene gives back of its light, added to the same view's picture in place of the task's own
	// (which comes from the track's volumes), false when it can't be drawn this way
	static bool DrawBounced(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task);
	// the same view's picture, once it is lit: where it shines it shows what is there, not what its materials' cube maps have
	static void DrawShine(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task);
	static void ReleaseRenderTargetsForResize();
	static void AddMesh(const SlRenderContext& context, const SlModelDrawState& state, const SlMeshCullTree& mesh);
	// the meshes are about to go (any thread)
	static void Forget(const SlMeshCullTree* meshes, unsigned int count);
};
