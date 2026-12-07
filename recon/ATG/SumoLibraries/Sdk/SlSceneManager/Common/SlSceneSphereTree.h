#pragma once
// Hand-written: the scene manager's sphere tree factory (a member of SlSceneManager). Despite the name
// the factory is flat: a pool of culling spheres with the scene entity of each and a
// bit per slot for the ones in use. A test walks the used slots up to the high-water mark,
// collects the spheres that pass (the top bit marks a sphere wholly inside), then hands each to
// the callback.
// Known: the vtables (base: the deleting destructor and two empty five-argument functions), the
// block layout made by Init. Guessed: the base class's name and the two empty functions' meaning.
// Not verified against the running game.
#include "SlMaths/Common/SlCullSphere.h"
#include "SlMemory/Common/SlMemory.h"

namespace SlSimdMath { class SlVector4; }

class SlSceneEntity;
class SlRenderContext;
class SlSceneSphereTreeCallback;
namespace SlSimdMath { class SlMatrix4; }

class SlSceneSphereTreeFactoryBase
{
public:
	virtual ~SlSceneSphereTreeFactoryBase() {}                          // slot 0 (deleting 0x00635FA0)
	virtual void EmptySlot1(int, int, int, int, int) {}                 // slot 1 0x0050BA20 (empty, ret 0x14)
	virtual void EmptySlot2(int, int, int, int, int) {}  // empty function
};

class SlSceneSphereTreeFactory : public SlSceneSphereTreeFactoryBase
{
public:
	SlSceneSphereTreeFactory();                                         // 0x0064D750
	virtual ~SlSceneSphereTreeFactory();  // deleting destructor
	void Init(int capacity);                                            // 0x0064D770
	SlCullSphere* AddSphere(const SlCullSphere& sphere, SlSceneEntity* entity);  // 0x0064D7E0
	void Remove(SlCullSphere* sphere);                                // 0x0064D870
	void FrustumTest(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, SlSceneSphereTreeCallback* callback);  // 0x0064D8E0
	void RangeTest(const SlSimdMath::SlVector4& centre, float radius, SlSceneSphereTreeCallback* callback);              // 0x0064DA00

	unsigned int m_capacity;                // +0x04
	unsigned int m_highWater;               // +0x08 one past the highest slot used
	SlCullSphere* m_pSpheres;             // +0x0C the block (spheres first)
	SlSceneEntity** m_pEntities;          // +0x10
	unsigned int* m_pUsed;                  // +0x14 a bit per slot
	unsigned int* m_pResults;               // +0x18 the slots a test found
};
