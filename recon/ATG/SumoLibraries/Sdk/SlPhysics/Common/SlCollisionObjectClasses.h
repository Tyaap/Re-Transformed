#pragma once
// Hand-written (docs/Overrides.csv: hand). The collision object hierarchy of SlPhysics: the sweep and prune object, the
// collision object base (an object a collision world holds) and the collision object (one with a shape and a transform).
// Known: the vtables, the slot names and order from the original's, the sizes (0x44 and 0xF0, the original's constructors'
// allocations) and the members the constructors set and the code reads. Assumed: the names of members no symbol names
// (m_typeFlags, m_name, m_debugColour, m_pWorld, m_uniqueID, m_pUserData, m_userFlags, m_stateFlags, m_collisionEnabled,
// the transforms, m_pShape, m_pListener) and the state bit names.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include <string.h>

class SlBody;
class SlCollShape;
class SlCollisionListener;
class SlCollisionWorld;
namespace SlSimdMath { class SlVector4; }

// A broad phase (sweep and prune) object. m_typeFlags gathers a bit per class the object is:
// 1 a collision object base, 2 a collision object, 4 a ray, 8 a phantom.
class SlSAPObject
{
public:
	enum
	{
		kType_CollisionObjectBase = 1,
		kType_CollisionObject = 2,
		kType_Ray = 4,
		kType_Phantom = 8
	};

	SlSAPObject() : m_typeFlags(0) {}
	virtual ~SlSAPObject() {}

	unsigned int m_typeFlags;               // +0x04
};

// An object a collision world holds: its name (for debugging), its world and unique id there
// (0xFFFF while it has none), the user's pointer and flags, and its state: active (bit 1, in the
// broad phase), kept in the broad phase while inactive (0x10) and frozen (0x4 / 0x8, cleared while
// it has no id).
class SlCollisionObjectBase : public SlSAPObject
{
public:
	enum
	{
		kState_Active = 0x1,
		kState_Frozen = 0xC,
		kState_KeepInBroadphase = 0x10
	};
	enum
	{
		kNoUniqueID = 0xFFFF
	};

	SlCollisionObjectBase();                                        // 0x0043B100
	virtual ~SlCollisionObjectBase() {}
	virtual void UpdateSAPVisibility(unsigned int visible);         // 0x0043B190
	virtual void OnAddToWorld() {}
	virtual void OnRemoveFromWorld() {}
	virtual void UserCollisionDetect() {}

	// the name, cut to the 0x1F characters that fit (guessed name; inline everywhere)
	void SetName(const char* name)
	{
		unsigned int length = static_cast<unsigned int>(strlen(name));
		if (0x1F < length)
		{
			length = 0x1F;
		}
		memcpy(m_name, name, length);
		m_name[length] = 0;
	}

	// turns the object on (into the broad phase) or off (out of it unless it is kept there);
	// nothing when it already is (active: 0 or 1)
	void SetActive(unsigned int active)
	{
		unsigned int flags = m_stateFlags;
		if ((flags & kState_Active) != active)
		{
			flags = active != 0 ? (flags | kState_Active) : (flags & ~kState_Active);
			m_stateFlags = flags;
			unsigned int visible = active;
			if ((flags & kState_KeepInBroadphase) != 0)
			{
				visible = 1;
			}
			UpdateSAPVisibility(visible);
		}
	}

	char m_name[0x20];                      // +0x08
	unsigned int m_debugColour;             // +0x28 packed RGBA, white
	SlCollisionWorld* m_pWorld;           // +0x2C
	unsigned short m_uniqueID;              // +0x30
	void* m_pUserData;                      // +0x34
	unsigned int m_userFlags;               // +0x38
	unsigned int m_stateFlags;              // +0x3C
	int m_collisionEnabled;                 // +0x40 set to 1 by the constructor
};

// A collision object: its world transform, its shape's transform (the world transform moved by the shape's offset), the shape
// and the listener told about its collisions. The class is 16-byte aligned in the original; the padding stands for that alignment
// here.
class SlCollisionObject : public SlCollisionObjectBase
{
public:
	SlCollisionObject();                                            // 0x00436FD0
	virtual ~SlCollisionObject();                                   // 0x004370B0 (deleting 0x00437070)
	virtual void UpdateSAPVisibility(unsigned int visible);         // 0x00437480
	virtual void SetWorldTransform(const SlSimdMath::SlMatrix4& matrix);  // 0x00437140
	virtual void SetShape(SlCollShape* shape);                    // 0x00437500
	virtual void SetCollisionListener(SlCollisionListener* listener);    // 0x0042DBC0
	virtual SlBody* GetAsPhysicsBody() { return 0; }
	virtual const SlBody* GetAsPhysicsBody() const { return 0; }

	SlSimdMath::SlMatrix4 m_worldTransform;   // +0x50
	SlSimdMath::SlMatrix4 m_shapeTransform;   // +0x90
	SlSimdMath::SlVector4 m_shapeOffset;      // +0xD0
	SlCollShape* m_pShape;                // +0xE0
	SlCollisionListener* m_pListener;     // +0xE4
};
