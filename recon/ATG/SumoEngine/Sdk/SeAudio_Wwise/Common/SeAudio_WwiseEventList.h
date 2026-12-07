#pragma once
// Hand-written. The editor's lists of Wwise names behind the
// "Event_Picker" attributes (PC only: SeAudio_WwiseManager::UpdateEventPicker is empty).
// Known: the layouts (SeAudio_WwiseSoundFrame's list update, the picker fill and the lists'
// destructor), the 0x24 entries, the sorted index and the sorted flag (bit 0 of the entries' flag
// word), the SoundFrame object's ten lists and its stale flags. Assumed: all the names. Not verified
// against the running game.
#include "SeCore/Common/SeAttributeTypes.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SlCore/Common/SlStringT.h"
#include "SlAudio_Wwise/Common/SlAudio_WwiseSoundFrame.h"

// a name and its id
class SeAudio_WwiseEventEntry
{
public:
	SeAudio_WwiseEventEntry();                                          // 0x004FF150
	~SeAudio_WwiseEventEntry();                                         // 0x004FF090
	// the name sorts before the other's (a name that starts the other one does not)
	bool IsBefore(const SeAudio_WwiseEventEntry& other) const;          // 0x004FF0A0
	void Set(const SlStringT<char>& name, int id);                    // 0x004FF110

	SeAttributeEnumName m_name;   // +0x00
	int m_id;                       // +0x20
};

// a list of names in the order read, with an index sorting them by name
class SeAudio_WwiseEventList
{
public:
	~SeAudio_WwiseEventList()
	{
		delete[] m_pIndex;
	}

	// "None" and the names (in sorted order once sorted) into a picker's choices, valued 1, 2, ... in that order
	void FillPicker(Se_TDataArray<SeAttributeEnumName >* names, Se_TDataArray<int>* ids) const;   // 0x004FF270

	enum
	{
		kFlag_Sorted = 1
	};

	Se_TDataArray<SeAudio_WwiseEventEntry > m_entries;   // +0x00 (the sorted flag in its flag word)
	unsigned int m_unknown18;                                 // +0x18
	unsigned int m_unknown1C;                                 // +0x1C
	unsigned int m_indexCapacity;                             // +0x20
	unsigned int* m_pIndex;                                   // +0x24
};

// whatever the manager's second list was filled from (deleted through its virtual destructor)
class SeAudio_WwiseEventSource
{
public:
	virtual ~SeAudio_WwiseEventSource();
};

// the manager's second list: its index sits 4 bytes earlier than an SeAudio_WwiseEventList's
class SeAudio_WwiseEventSourceList
{
public:
	~SeAudio_WwiseEventSourceList()
	{
		delete[] m_pIndex;
		delete m_pSource;
	}

	Se_TDataArray<SeAudio_WwiseEventEntry > m_entries;   // +0x00
	unsigned int m_unknown18;                                 // +0x18
	unsigned int m_unknown1C;                                 // +0x1C
	unsigned int* m_pIndex;                                   // +0x20
	unsigned int m_unknown24;                                 // +0x24
	SeAudio_WwiseEventSource* m_pSource;                    // +0x28
};

// the manager's own lists (used without a SoundFrame connection)
class SeAudio_WwiseEventLists
{
public:
	~SeAudio_WwiseEventLists();                       // 0x004FF7D0

	SeAudio_WwiseEventList m_events;                // +0x00
	SeAudio_WwiseEventSourceList m_sources;         // +0x28
};

// The engine's side of the SoundFrame connection: a list of names per object type and a flag per type
// set when that list must be read again. Split from the SlAudio_Wwise part at +0xC (its functions are in
// SeAudio_WwiseManager.obj, the base's in SlAudio_Wwise.obj); the name is Guessed.
class SeAudio_WwiseSoundFrame : public SlAudio_WwiseSoundFrame
{
public:
	// a stale list read again (named, id 0) and sorted; then the picker filled from it
	void UpdateEventList(unsigned int type, Se_TDataArray<SeAttributeEnumName >* names, Se_TDataArray<int>* ids);   // 0x004FF9F0

	SeAudio_WwiseEventList m_lists[kNumTypes];          // +0x0C
	int m_stale[kNumTypes];                               // +0x19C
};
