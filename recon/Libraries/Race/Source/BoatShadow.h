#pragma once
// A boat's shadow on the water. BoatShadow is the game side; its renderable holds the quad's two vertex streams and its
// instance of the shadow material, and a WaterSceneObject puts the renderable in the scene. Guessed: the other names.
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexStream.h"
namespace SlSimdMath { class SlMatrix4; }

class VehicleShadow
{
public:
	virtual void Update(const SlSimdMath::SlMatrix4&) = 0;
	virtual void Show() = 0;
	virtual void Hide() = 0;
	virtual void Destroy() = 0;
	virtual ~VehicleShadow(); // 0x008A3770
};

#include "SlMaths/Common/SlAABBCE.h"
#include "SlMaths/Common/SlCullSphere.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlSceneManager/Common/SlSceneRtti.h"

class SlIndexStream;
class SlVertexDeclaration;
namespace SlSimdMath { class SlVector4; }

class SlModel;
class SlRenderContext;
class SlSceneSortList;

// The shadow quad's resources (0x50 bytes, 16-byte aligned, from the render allocator).
struct BoatShadowUpdateParams;

class BoatShadowRenderable : public SlResourceHeader
{
public:
	static SlResPtr<SlIndexStream> sm_pIndexStream;  // 0x00C54F58
	static SlResPtr<SlVertexDeclaration> sm_pVertexDeclaration;  // 0x00C54F54
	BoatShadowRenderable();  // 0x008A3BC0

	// The vertex declaration, index stream and shared material all the shadows use; they are
	// counted by the shadows' render thread tasks.
	static void OnCreateStaticData(SlRenderContext& context, void*); // 0x008A41F0
	static void OnDestroyStaticData(SlRenderContext&, void*);  // 0x008A3AC0
	static SlResPtr<BoatShadowRenderable> Allocate();  // 0x008A4450

	// the streams, this shadow's material instance and the model's albedo texture
	void Create(SlRenderContext& context, const SlResPtr<SlModel>& model);  // 0x008A4B10
	// switches to the other stream and fills it from the four corners
	void Update(SlRenderContext& context, const BoatShadowUpdateParams* params);  // 0x008A37B0
	void Render(SlRenderContext& context, unsigned int);  // 0x008A3890

	SlAABB_CE m_bounds; // +0x10 what the entity's sphere is made from
	unsigned int m_passFlags; // +0x30
	int m_buffer; // +0x34 the stream in use
	SlResPtr<SlMaterial2> m_material; // +0x38
	SlResPtr<SlVertexStream> m_streams[2]; // +0x3C
	static int sm_refCountStatic;  // 0x00C54F10
	static SlResPtr<SlMaterial2> sm_pMaterial;  // 0x00C54F5C
	// not in the original (render thread): the quad drawn at the frame's time. The last update's corners and how far
	// each moved (and its strength changed) since the update before (zero after a gap or a jump), the last update's
	// tick (SeTickRate::g_simTick), and how far on the stream in use holds the corners
	SlSimdMath::SlVector4 m_corners[4];
	SlSimdMath::SlVector4 m_cornerMoves[4];
	unsigned int m_hasCorners;
	unsigned int m_lastTick;
	unsigned int m_written; // 0: the corners have changed since the stream was filled
	float m_writtenShift;
};

// A scene entity that draws a renderable (0xE0 bytes, 16-byte aligned, from the scene allocator).
template <class T>
class WaterSceneObject : public SlSceneEntity
{
public:
	WaterSceneObject() : m_layer(0) {}
	// the class id (made on first use)
	static int ClassId()
	{
		static int s_id = SlSceneRtti::CreateId();
		return s_id;
	}

	virtual int Id() const;
	virtual int Is(unsigned int id);
	virtual void Process(SlRenderContext& context, unsigned int flags, unsigned int, unsigned int);
	virtual void GatherRenderables(SlRenderContext&, unsigned int layers, unsigned int pass, SlSceneSortList* list);

	static SlSceneRef<WaterSceneObject> Create();
	// the entity's pass flags and local sphere follow the renderable's
	void SetRenderable(const SlResPtr<T>& renderable);
	void SetLayer(int layer) { m_layer = layer; }

	SlResPtr<T> m_renderable; // +0xD0
	int m_layer; // +0xD4
};

class BoatShadow : public VehicleShadow
{
public:
	explicit BoatShadow(const char* name);  // 0x008A5240

	virtual void Update(const SlSimdMath::SlMatrix4& matrix); // 0x008A3C50
	virtual void Show(); // 0x008A4100
	virtual void Hide(); // 0x008A4120
	virtual void Destroy(); // 0x008A4A50
	virtual ~BoatShadow(); // 0x008A4A10

	// on the render thread
	void OnShow(SlRenderContext&, void*);  // 0x008A3960
	void OnHide(SlRenderContext&, void*);  // 0x008A3980
	void OnUpdate(SlRenderContext& context, void* payload);  // 0x008A3930
	void OnCreate(SlRenderContext& context, void* payload);  // 0x008A4F50
	void OnDestroy(SlRenderContext&, void*);  // 0x008A4860

	SlSimdMath::SlVector4 m_corners[4]; // +0x10 the quad, in the boat's space
	SlSceneRef<WaterSceneObject<BoatShadowRenderable> > m_pSceneObject; // +0x50
	SlResPtr<BoatShadowRenderable> m_pRenderable; // +0x54
	bool m_visible; // +0x58
	bool m_follows; // not in the original: the last tick's update reached the render thread (its move can be measured)
};

// What Update tells the render thread: the corners (their w is the shadow's strength there) and
// the sphere around them.
__declspec(align(16)) struct BoatShadowUpdateParams
{
	BoatShadowUpdateParams();

	SlSimdMath::SlVector4 m_corners[4]; // +0x00
	SlCullSphere m_sphere; // +0x40
	unsigned int m_follows; // not in the original: the update before this one was the last tick's
	unsigned int m_tick;    // not in the original: the update's tick (SeTickRate::g_simTick)
};
