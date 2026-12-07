#pragma once
// Small objects owned by Track (Game/Track.h): its animated camera groups (+0xC0) and the two
// objects at +0x2C / +0x30 that only its constructor and destructor touch.

class SeGraphNode;
class TrackCreation;

// one camera of a group: the node it was found under (a child of the named folder, or the
// entity itself) and the camera node
struct Track_ScenicCamera
{
	SeGraphNode* m_pRoot;             // +0x00
	SeGraphNode* m_pCamera;           // +0x04
};

// one animated camera group (0x4C bytes, made by Track from a named scene node): the name copied inline (up to 63 characters;
// Track::SetCurrentCameraGroup compares it), the value the group was made with (60.0 for "TrackIntroCameras" and "GridCameras"),
// the count and the array of nodes (freed with delete[] by Track::~Track)
struct Track_AnimatedCameraGroup
{
	char m_name[0x40];                  // +0x00
	float m_unknown40;                    // +0x40
	unsigned int m_count;               // +0x44
	Track_ScenicCamera* m_pCameras;   // +0x48
};

// Track +0x2C: one handle, cleared by the destructor; the PC constructor leaves the
// pointer null
class TrackHandle2C
{
public:
	~TrackHandle2C();                   // 0x00867080

	int m_handle;                       // +0x00
};

// Track: an empty object (1 byte) made by the constructor from the track creation data; its constructor keeps nothing and its
// destructor is empty.
class TrackObject30
{
public:
	explicit TrackObject30(TrackCreation& creation);   // 0x00867090
	~TrackObject30();
};
