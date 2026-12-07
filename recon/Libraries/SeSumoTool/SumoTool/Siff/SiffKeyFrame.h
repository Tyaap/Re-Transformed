#pragma once
// Hand-written (docs/Overrides.csv: hand). A SumoTool object's key frames: the table is a count
// (+0x8) and an array of 0x28 byte frames (+0x4). The flag bits in GetKeyFrameFromIndex's override
// argument say which frame fields stay as they were, which is what groups the fields here.
// m_scale* and m_rotation are descriptive; not verified against the running game.
#include "OverrideType.h"
#include "SlMemory/Common/SlMemory.h"

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

// a colour read both per byte and as one packed value (the group object's colour)
struct SiffColour
{
	union
	{
		struct
		{
			unsigned char m_red;
			unsigned char m_green;
			unsigned char m_blue;
			unsigned char m_alpha;
		};
		unsigned int m_value;
	};
};

namespace Siff
{
	namespace Font
	{
		struct FontData;
	}
}

namespace Siff
{
	namespace KeyFrame
	{
		class KeyFrameData
		{
		public:
			unsigned int m_id;
			unsigned int m_frame;
			union
			{
				struct
				{
					unsigned char m_red;
					unsigned char m_green;
					unsigned char m_blue;
					unsigned char m_alpha;
				};
				unsigned int m_colour;      // the four bytes as one packed colour
			};
			float m_x;
			float m_y;
			float m_scaleX;
			float m_scaleY;
			char m_unknown1C[0x2];
			unsigned short m_visible;
			float m_rotation;
			float m_z;
		};

		// a frame with one colour per vertex of the quad
		class GouraudKeyFrameData : public KeyFrameData
		{
		public:
			unsigned char m_cornerColours[16];
		};
	}
}
class SiffLoadSet;
class CKeyFrameEntry;
class CObjectEntry;
class ST_EmTextureEntry;
namespace Siff
{
	namespace Object
	{
		// an object of a loaded scene file: its kind, its data (by kind: ScissorObject, ...) and
		// the load set it came with (whose key frame library the data's key frame hash is found in)
		class TableEntry
		{
		public:
			unsigned int m_id;              // +0x00
			unsigned int m_type;            // +0x04 the object kind ('TEXT', 'TXTR', ...)
			void* m_pData;                  // +0x08 the kind's data
			SiffLoadSet* m_pLoadSet;      // +0x0C
		};
		// an object definition library, the object chunk of a file: linked in its load set's list,
		// m_count table entries and a two-level hash over them
		struct Header
		{
			// the object definition manager's list links
			struct listHook
			{
				static Header*& GetNext(Header* node) { return node->m_pNext; }
				static Header*& GetPrevious(Header* node) { return node->m_pPrevious; }
			};

			Header* m_pNext;                        // +0x00
			Header* m_pPrevious;                    // +0x04
			unsigned int m_count;                   // +0x08
			const unsigned int* m_pDisplacements;   // +0x0C
			TableEntry* m_pEntries;                 // +0x10
		};
		// a cell of a scene definition's object list
		struct SceneObjectRef
		{
			unsigned int m_id;              // +0x00
		};
		// a scene's object (CSceneEntry::m_pObjects, 8 bytes apart): its file entry and, while the
		// scene is created, the live object
		struct SceneObject
		{
			const SceneObjectRef* m_pEntry; // +0x00
			CObjectEntry* m_pObject;      // +0x04

			static void* operator new[](unsigned int size) { return SumoToolGlobalMalloc(size, 1, 1, 0); }
		};
		// a message box's data (CMessageBox +0x138)
		struct MessageBoxObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			unsigned int m_parentId;        // +0x04
			CKeyFrameEntry* m_pKeyFrames; // +0x08 set from m_keyFrameHash
			CObjectEntry* m_pParent;      // +0x0C set from m_parentId
			unsigned int m_unknown10[11];
			unsigned int m_linkedId;        // +0x3C
			unsigned int m_unknown40[9];
			CObjectEntry* m_pLinked;      // +0x64 set from m_linkedId
			int m_layer;                    // +0x68
		};
		// a scissor object's data: the key frames, found by hash when the object is made
		// (the original names the data types Siff::Object::<kind>, e.g. TextObject); the rest
		// is read by CScissorObject::UpdateRenderProperties
		struct ScissorObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			CKeyFrameEntry* m_pKeyFrames; // +0x04 set from m_keyFrameHash
			float m_originX;                // +0x08 the rectangle's origin (subtracted from its corners)
			float m_originY;                // +0x0C
		};
		// a marker's data: the object it marks (by id, found by CMarkerObject's constructor)
		struct MarkerObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			unsigned int m_targetId;        // +0x04
			CKeyFrameEntry* m_pKeyFrames; // +0x08 set from m_keyFrameHash
			CObjectEntry* m_pTarget;      // +0x0C set from m_targetId
			int m_layer;                    // +0x10 (GetLayer / SetLayer, folded on PC with the group object's)
		};
		// a scene of a scene library (0x18 bytes; the library is a count and the scenes after it):
		// read by CSceneEntry's constructor, which keeps it and points m_pNumObjects
		// at m_objectCount; the two floats give the scene's aspect (m_width / m_height)
		struct SceneDefinition
		{
			// m_fitMode (CSceneEntry::FitToScreen): by the design width, by the design height with the border, or
			// stretched; the Visible ones clip to the visible part, the others to the whole view (StretchB is
			// Stretch). Guessed: the names.
			enum
			{
				kFit_WidthVisible = 0,
				kFit_HeightVisible = 1,
				kFit_Stretch = 2,
				kFit_Width = 3,
				kFit_StretchB = 4,
				kFit_Height = 5
			};

			unsigned int m_hash;            // +0x00
			unsigned int m_objectCount;     // +0x04
			unsigned int m_fitMode;         // +0x08
			const SceneObjectRef* m_pObjects; // +0x0C
			float m_width;                  // +0x10
			float m_height;                 // +0x14
		};

		// a scene library (SceneManager::RegisterSceneLibrary): the scenes and their count
		struct SceneLibrary
		{
			unsigned int m_sceneCount;      // +0x00
			SceneDefinition m_scenes[1];    // +0x04 m_sceneCount of them
		};

		// a group's data: its parent object and its children's ids (m_childCount of them)
		struct GroupObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			unsigned int m_parentId;        // +0x04
			CKeyFrameEntry* m_pKeyFrames; // +0x08 set from m_keyFrameHash
			CObjectEntry* m_pParent;      // +0x0C set from m_parentId
			int m_layer;                    // +0x10
			float m_originX;                // +0x14
			float m_originY;                // +0x18
			unsigned int m_childCount;      // +0x1C
			const unsigned int* m_childIds; // +0x20 m_childCount of them
		};
		// a text object's data (as far as CTextObject reads it)
		struct TextObject
		{
			unsigned int m_fontHash;        // +0x00
			unsigned int m_stringHash;      // +0x04
			unsigned int m_keyFrameHash;    // +0x08
			unsigned int m_parentId;        // +0x0C
			unsigned int m_targetId;        // +0x10
			const Siff::Font::FontData* m_pFont;  // +0x14
			const char* m_pString;          // +0x18 the string shown (ChangeString)
			CKeyFrameEntry* m_pKeyFrames; // +0x1C
			CObjectEntry* m_pParent;      // +0x20 set from m_parentId
			CObjectEntry* m_pTarget;      // +0x24 set from m_targetId
			short m_alignment;              // +0x28 0 left, 1 centred, 2 right
			bool m_wrap;                    // +0x2A wrapped to the target's width
			bool m_shrinkToFit;             // +0x2B narrowed to m_fitWidth of the scene
			float m_fitWidth;               // +0x2C
			unsigned int m_unknown30;
			int m_style;                    // +0x34 which of the renderer's material slots
			int m_layer;                    // +0x38
			float m_originX;                // +0x3C
			float m_originY;                // +0x40
		};
		// a texture object's data (CTextureObject +0x138)
		struct TextureObject
		{
			unsigned int m_textureHash;     // +0x00 the texture shown
			unsigned int m_secondTextureHash; // +0x04
			unsigned int m_keyFrameHash;    // +0x08
			unsigned int m_parentId;        // +0x0C
			unsigned int m_targetId;        // +0x10
			ST_EmTextureEntry* m_pTexture; // +0x14 from m_textureHash (FixupPointers, SetNewTexture)
			ST_EmTextureEntry* m_pSecondTexture; // +0x18 from m_secondTextureHash
			CKeyFrameEntry* m_pKeyFrames; // +0x1C from m_keyFrameHash; its width and height size the object
			CObjectEntry* m_pParent;      // +0x20 set from m_parentId
			CObjectEntry* m_pTarget;      // +0x24 set from m_targetId
			unsigned int m_unknown28;
			int m_style;                    // +0x2C which of the renderer's 15 material slots
			int m_layer;                    // +0x30
			float m_originX;                // +0x34
			float m_originY;                // +0x38
		};
		// a pointer area's data (CPointerAreaObject: hit testing only)
		struct PointerAreaObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			CKeyFrameEntry* m_pKeyFrames; // +0x04 from m_keyFrameHash
			int m_layer;                    // +0x08
			float m_originX;                // +0x0C
			float m_originY;                // +0x10
		};
		// a gouraud shaded rectangle's data
		struct GouraudObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			unsigned int m_parentId;        // +0x04
			unsigned int m_targetId;        // +0x08
			CKeyFrameEntry* m_pKeyFrames; // +0x0C set from m_keyFrameHash; its width and height size the object
			CObjectEntry* m_pParent;      // +0x10 set from m_parentId
			CObjectEntry* m_pTarget;      // +0x14 set from m_targetId
			int m_style;                    // +0x18 which of the renderer's 15 material slots
			int m_layer;                    // +0x1C
			float m_originX;                // +0x20
			float m_originY;                // +0x24
		};
		// a callback object's data: a gouraud object's (the same first 0x28 bytes) and the callback
		struct CallbackObject
		{
			unsigned int m_keyFrameHash;    // +0x00
			unsigned int m_parentId;        // +0x04
			unsigned int m_targetId;        // +0x08
			CKeyFrameEntry* m_pKeyFrames; // +0x0C set from m_keyFrameHash
			CObjectEntry* m_pParent;      // +0x10 set from m_parentId
			CObjectEntry* m_pTarget;      // +0x14 set from m_targetId
			int m_style;                    // +0x18
			int m_layer;                    // +0x1C
			float m_originX;                // +0x20
			float m_originY;                // +0x24
			unsigned int m_callbackKey;     // +0x28
			struct TexCoord
			{
				float m_u;
				float m_v;
			};
			TexCoord m_texCoords[4];        // +0x2C one a corner
		};
	}
}

// a key frame library entry (0x14 bytes apart, sorted by m_hash; KeyFrameManager::GetKeyFrameEntry)
class CKeyFrameEntry
{
public:
	void GetKeyFrameFromIndex(Siff::KeyFrame::KeyFrameData&, Siff::KeyFrame::GouraudKeyFrameData&, float, int, OverrideType, unsigned int) const;
	void GetKeyFrameFromIndex(Siff::KeyFrame::KeyFrameData&, float, int, OverrideType, unsigned int) const;
	const Siff::KeyFrame::GouraudKeyFrameData* GetGouraudKeyFrameDataByFrame(unsigned int frame) const;   // 0x00498EA0 (this in EAX)
	// the key frame with the id, or none (in line in CObjectEntry's callers, no PC copy)
	Siff::KeyFrame::KeyFrameData* GetKeyFrameDataByHash(unsigned int id) const
	{
		for (unsigned int i = 0; i < m_count; ++i)
		{
			if (m_pFrames[i].m_id == id)
			{
				return &m_pFrames[i];
			}
		}
		return 0;
	}
	// the gouraud key frame with the id, or none (in line in CGouraudObject's callers, no PC copy)
	const Siff::KeyFrame::GouraudKeyFrameData* GetGouraudKeyFrameDataByHash(unsigned int id) const
	{
		for (unsigned int i = 0; i < m_count; ++i)
		{
			if (m_pGouraudFrames[i].m_id == id)
			{
				return &m_pGouraudFrames[i];
			}
		}
		return 0;
	}

	unsigned int m_hash;
	union
	{
		Siff::KeyFrame::KeyFrameData* m_pFrames;
		Siff::KeyFrame::GouraudKeyFrameData* m_pGouraudFrames;
	};
	unsigned short m_count;
	unsigned short m_pad0A;
	float m_width;                          // +0x0C
	float m_height;                         // +0x10
};

// a key frame library chunk (KeyFrameLoader::Link): the entry count, then the entries
struct CKeyFrameChunk
{
	unsigned int m_count;
	CKeyFrameEntry m_entries[1];
};
