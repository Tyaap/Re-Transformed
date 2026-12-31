#include "SlMemory/Common/SlMemory.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SlInput/Common/SlTouchPad.inl"
#include "SlInput/Common/SlTouchPad_Platform.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlInput.h"
#include "SlCore/Common/SlMutex.h"
#include "SlInput_Platform.h"
#include <windows.h>
#include <string.h>
#include <vector>
#include <new>

struct SlTouchInputBatch
{
	unsigned int m_count;
	TOUCHINPUT* m_inputs;
};

namespace
{
	const int kMaxTouches = 10;

	enum TouchState
	{
		kTouch_None = 0,
		kTouch_Began = 1,
		kTouch_Held = 2,
		kTouch_Ending = 3
	};
}

float g_SlTouchPad_screenWidth = 960.0f;  // 0x00B14AA0
float g_SlTouchPad_screenHeight = 544.0f;  // 0x00B14AA4
SlMutex g_SlTouchPad_Platform_queueLock;  // 0x00BC5EC8
std::vector<SlTouchInputBatch*> g_SlTouchPad_Platform_queue;  // 0x00BC5EE4

// the source rectangle: the whole screen, active all over
void SlTouchPad_Platform::FillInXFormConfig(SlTouchPadXFormConfig& config) const
{
	config.m_sourceLeft = 0.0f;
	config.m_activeLeft = 0.0f;
	config.m_sourceTop = 0.0f;
	config.m_activeTop = 0.0f;
	config.m_sourceRight = g_SlTouchPad_screenWidth;
	config.m_activeRight = g_SlTouchPad_screenWidth;
	config.m_sourceBottom = g_SlTouchPad_screenHeight;
	config.m_activeBottom = g_SlTouchPad_screenHeight;
}

// the index of the first record with no touch, or -1 when all of them are in use
int SlTouchPad_Platform::ClaimNewSlot() const
{
	for (int i = 0; i < kMaxTouches; ++i)
	{
		if (m_records[i].m_state == kTouch_None)
		{
			return i;
		}
	}
	return -1;
}

const SlTouch* SlTouchPad_Platform::GetTouch(unsigned int id, int previous) const
{
	const unsigned int slot = id & kTouchId_SlotMask;
	if (slot >= kMaxTouches)  // (15 in the original, for arrays of 10)
	{
		return 0;
	}
	const SlTouchRecord* const record = &m_records[slot];
	if (record->m_id == static_cast<unsigned short>(id))
	{
		return &record->m_touch;
	}
	if (previous != 0 && m_lastRecords[slot].m_id == static_cast<unsigned short>(id))
	{
		return &m_lastRecords[slot].m_touch;
	}
	return 0;
}

// every touch cancelled (made to end next frame when kept), last frame's ids and the mapped ids
// dropped, the events cleared
void SlTouchPad_Platform::ClearAllTouches(int keep)
{
	for (unsigned int i = 0; i < kMaxTouches; ++i)
	{
		SlTouchRecord* const record = &m_records[i];
		if (record->m_state == kTouch_None)
		{
			continue;
		}
		if (keep != 0)
		{
			record->m_state = kTouch_Ending;
		}
		else
		{
			record->m_id += kTouchId_CountStep;
			record->m_touch.m_flags = 0;
			record->m_state = kTouch_None;
			if ((record->m_id & kTouchId_CountMask) == 0)
			{
				record->m_id += kTouchId_CountStep;
			}
		}
	}
	for (unsigned int i = 0; i < kMaxTouches; ++i)
	{
		m_lastRecords[i].m_id = 0;
	}
	for (int i = 0; i < static_cast<int>(m_mapped); ++i)
	{
		m_recordIds[i] = 0;
	}
	SlTouchPad::ClearAllTouches(0);
}

// a touch ended (or, cancelled while it still runs, made to end next frame)
void SlTouchPad_Platform::ClearTouch(short id, int cancel)
{
	const unsigned int slot = id & kTouchId_SlotMask;
	const short shortId = id;
	if (slot >= kMaxTouches || shortId == 0)  // (15 in the original, for arrays of 10)
	{
		return;
	}
	if (static_cast<short>(m_records[slot].m_id) == shortId)
	{
		if (cancel == 0)
		{
			m_records[slot].m_touch.m_flags = 0;
			m_records[slot].m_state = kTouch_None;
			m_records[slot].m_id += kTouchId_CountStep;
			if ((m_records[slot].m_id & kTouchId_CountMask) == 0)
			{
				m_records[slot].m_id += kTouchId_CountStep;
			}
		}
		else if (m_records[slot].m_state != kTouch_None)
		{
			m_records[slot].m_state = kTouch_Ending;
		}
	}
	if (m_lastRecords[slot].m_id == shortId)
	{
		m_lastRecords[slot].m_id = 0;
	}
	for (int i = 0; i < static_cast<int>(m_mapped); ++i)
	{
		if (static_cast<short>(m_recordIds[i]) == shortId)
		{
			m_recordIds[i] = 0;
		}
	}
	SlTouchPad::ClearTouch(shortId, 0);
}

SlTouchPad_Platform::SlTouchPad_Platform()
{
	m_dragRangeFactor = 10.0f;
	m_mapped = 0;
	m_isFirstUpdate = 1;
	for (int i = 0; i < kMaxTouches; ++i)
	{
		SlTouchRecord* const record = &m_records[i];
		record->m_id = static_cast<unsigned short>(i + 0x10);
		record->m_state = kTouch_None;
		m_lastRecords[i].m_id = 0;
		m_lastRecords[i].m_state = 0;
	}
	SetTransform(0.0f, 0.0f, g_SlTouchPad_screenWidth, g_SlTouchPad_screenHeight, 0);
	m_hasTransform = 0;
}

// the screen size every touch pad maps onto (the platform's and each pad's emulated ones)
void SlTouchPad_Platform::SetScreenSize(unsigned int width, unsigned int height)
{
	g_SlTouchPad_screenWidth = static_cast<float>(static_cast<int>(width));
	g_SlTouchPad_screenHeight = static_cast<float>(static_cast<int>(height));
	if (g_SlInput_Platform_touchPad != 0)
	{
		g_SlInput_Platform_touchPad->SetTransform(0.0f, 0.0f, g_SlTouchPad_screenWidth, g_SlTouchPad_screenHeight, 0);
	}
	const unsigned int count = SlInput::m_Gamepad != 0 ? static_cast<unsigned int>(SlInput::m_Gamepad->size()) : 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInputDevice* const pad = i < SlInput::m_Gamepad->size() ? (*SlInput::m_Gamepad)[i] : 0;
		if (pad == 0)
		{
			continue;
		}
		const unsigned char touchPads = static_cast<SlGamepad*>(pad)->m_touchConnected;
		for (int j = 0; j < static_cast<int>(touchPads); ++j)
		{
			SlTouchPad* const touch = static_cast<SlGamepad*>(pad)->m_pTouchPads[j];
			if (j < static_cast<int>(static_cast<SlGamepad*>(pad)->m_touchConnected) && touch != 0)
			{
				touch->SetTransform(0.0f, 0.0f, g_SlTouchPad_screenWidth, g_SlTouchPad_screenHeight, 0);
			}
		}
	}
}

void SlTouchPad_Platform::UpdateTouchDatabase()
{
	memset(m_eventCounts, 0, sizeof(m_eventCounts));
	// last frame's states move on: began becomes held, ending ends
	for (unsigned int i = 0; i < kMaxTouches; ++i)
	{
		SlTouchRecord* const record = &m_records[i];
		m_lastRecords[i].m_id = 0;
		record->m_touch.m_flags &= ~kTouch_New;
		if (record->m_state == kTouch_Began)
		{
			record->m_touch.m_flags |= kTouch_WasDown;
			record->m_state = kTouch_Held;
		}
		else if (record->m_state == kTouch_Ending)
		{
			if (m_eventCounts[kList_Ended] < kMaxTouches)
			{
				m_events[kList_Ended][m_eventCounts[kList_Ended]] = record->m_id;
				++m_eventCounts[kList_Ended];
			}
			record->m_touch.m_flags &= ~kTouch_PadBits;
			record->m_state = kTouch_None;
			memcpy(&m_lastRecords[i], record, sizeof(SlTouchRecord));
			record->m_id += kTouchId_CountStep;
			if ((record->m_id & kTouchId_CountMask) == 0)
			{
				record->m_id += kTouchId_CountStep;
			}
		}
	}
	// the queued Windows touch input taken in (the original walked the queue and freed its batches before taking the
	// lock, while the window procedure, on the render thread, may add one: the queue moved under the walk or a batch lost)
	std::vector<SlTouchInputBatch*> queue;
	g_SlTouchPad_Platform_queueLock.Lock();
	queue.swap(g_SlTouchPad_Platform_queue);
	g_SlTouchPad_Platform_queueLock.Unlock();
	for (unsigned int b = 0; b < queue.size(); ++b)
	{
		SlTouchInputBatch* const batch = queue[b];
		const unsigned int count = batch->m_count;
		// mapped touches missing from the batch end
		for (unsigned int k = 0; k < m_mapped; ++k)
		{
			// (the original read the up flag of the batch's entry k, which may not be there and is not this touch's)
			bool present = false;
			for (unsigned int j = 0; j < count; ++j)
			{
				if (static_cast<int>(batch->m_inputs[j].dwID) == m_windowsIds[k])
				{
					present = (batch->m_inputs[j].dwFlags & TOUCHEVENTF_UP) == 0;
					break;
				}
			}
			if (present)
			{
				continue;
			}
			const unsigned short id = m_recordIds[k];
			--m_mapped;
			m_recordIds[k] = m_recordIds[m_mapped];
			m_windowsIds[k] = m_windowsIds[m_mapped];
			if (id != 0)
			{
				const unsigned int slot = id & kTouchId_SlotMask;
				SlTouchRecord* const record = &m_records[slot];
				if (slot < kMaxTouches && record->m_id == id)
				{
					if (record->m_state == kTouch_Began)
					{
						record->m_state = kTouch_Ending;
					}
					else
					{
						if (m_eventCounts[kList_Ended] < kMaxTouches)
						{
							m_events[kList_Ended][m_eventCounts[kList_Ended]] = record->m_id;
							++m_eventCounts[kList_Ended];
						}
						record->m_touch.m_flags &= ~kTouch_PadBits;
						record->m_state = kTouch_None;
						memcpy(&m_lastRecords[slot], record, sizeof(SlTouchRecord));
						record->m_id += kTouchId_CountStep;
						if ((record->m_id & kTouchId_CountMask) == 0)
						{
							record->m_id += kTouchId_CountStep;
						}
					}
				}
			}
		}
		// each touch moves its record or starts a new one
		for (unsigned int j = 0; j < count; ++j)
		{
			const TOUCHINPUT& input = batch->m_inputs[j];
			if ((input.dwFlags & TOUCHEVENTF_UP) != 0)
			{
				continue;
			}
			unsigned int m = 0;
			while (m < m_mapped && m_windowsIds[m] != static_cast<int>(input.dwID))
			{
				++m;
			}
			if (m < m_mapped)
			{
				const unsigned short id = m_recordIds[m];
				if (id == 0)
				{
					continue;
				}
				const unsigned int slot = id & kTouchId_SlotMask;
				SlTouchRecord* const record = &m_records[slot];
				if (slot < kMaxTouches && record->m_id == id)
				{
					const DWORD now = GetTickCount();
					record->m_lastTicks = now;
					// held time in seconds (ticks are microseconds here), in double, clamped to 0..131072
					const double held = static_cast<double>(now - record->m_startTicks) / 1000000.0f;
					record->m_touch.m_heldSeconds = static_cast<float>(131072.0f < held ? 131072.0f : (held < 0.0f ? 0.0f : held));
					record->m_x = static_cast<float>(input.x);
					record->m_y = static_cast<float>(input.y);
					Transform(&record->m_touch.m_x, static_cast<float>(input.x), static_cast<float>(input.y));
					record->m_touch.m_flags &= ~kTouch_Moved;
					record->m_touch.m_touchState = 0;
				}
				else
				{
					m_recordIds[m] = 0;
				}
				continue;
			}
			const int freeSlot = ClaimNewSlot();
			// (the limit is not in the original: touches with no record are mapped too, so there can be a free record
			// with every map entry used)
			if (freeSlot == -1 || m_mapped >= kMaxTouches)
			{
				continue;
			}
			SlTouchRecord* const record = &m_records[freeSlot];
			m_windowsIds[m] = static_cast<int>(input.dwID);
			if (m_isFirstUpdate != 0)
			{
				m_recordIds[m_mapped] = 0;
				++m_mapped;
				continue;
			}
			m_recordIds[m_mapped] = record->m_id;
			++m_mapped;
			if (freeSlot < 0)
			{
				continue;
			}
			const DWORD now = GetTickCount();
			record->m_startTicks = now;
			record->m_lastTicks = now;
			record->m_state = kTouch_Began;
			record->m_x = static_cast<float>(input.x);
			record->m_startX = static_cast<float>(input.x);
			record->m_touch.m_startId = record->m_id;
			record->m_y = static_cast<float>(input.y);
			record->m_startY = static_cast<float>(input.y);
			record->m_touch.m_heldSeconds = 0.0f;
			record->m_touch.m_frame = m_frame;
			record->m_touch.m_flags = kTouch_New | kTouch_Down;
			Transform(&record->m_touch.m_x, static_cast<float>(input.x), static_cast<float>(input.y));
			record->m_touch.m_startX = record->m_touch.m_x;
			record->m_touch.m_startY = record->m_touch.m_y;
			record->m_touch.m_touchState = 0;
		}
		delete[] batch->m_inputs;
		delete batch;
	}
	m_isFirstUpdate = 0;
	// this frame's events
	for (unsigned int i = 0; i < kMaxTouches; ++i)
	{
		SlTouchRecord* const record = &m_records[i];
		if (record->m_state == kTouch_None)
		{
			continue;
		}
		const unsigned short id = record->m_id;
		if (m_eventCounts[kList_Active] < kMaxTouches)
		{
			m_events[kList_Active][m_eventCounts[kList_Active]] = id;
			++m_eventCounts[kList_Active];
		}
		if (record->m_state == kTouch_Held)
		{
			if (m_eventCounts[kList_Moved] < kMaxTouches)
			{
				m_events[kList_Moved][m_eventCounts[kList_Moved]] = id;
				++m_eventCounts[kList_Moved];
			}
		}
		else
		{
			if (m_eventCounts[kList_Began] < kMaxTouches)
			{
				m_events[kList_Began][m_eventCounts[kList_Began]] = id;
				++m_eventCounts[kList_Began];
			}
		}
	}
}

// a WM_TOUCH message's points queued (in client coordinates) and its handle closed
void SlTouchPad_Platform::QueueTouchInput(unsigned int count, void* handleIn)
{
	const HTOUCHINPUT handle = static_cast<HTOUCHINPUT>(handleIn);
	typedef BOOL(WINAPI* GetInfoFn)(HTOUCHINPUT, UINT, PTOUCHINPUT, int);
	typedef BOOL(WINAPI* CloseFn)(HTOUCHINPUT);
	const GetInfoFn getInfo = reinterpret_cast<GetInfoFn>(g_SlInput_Platform_GetTouchInputInfo);
	const CloseFn close = reinterpret_cast<CloseFn>(g_SlInput_Platform_CloseTouchInputHandle);
	if (getInfo == 0 || close == 0)
	{
		return;
	}
	// (read under the lock, and the handle closed on every way out: not in the original)
	g_SlTouchPad_Platform_queueLock.Lock();
	const bool full = g_SlTouchPad_Platform_queue.size() > 32;
	g_SlTouchPad_Platform_queueLock.Unlock();
	if (full)
	{
		close(handle);
		return;
	}
	SlTouchInputBatch* const batch = new SlTouchInputBatch;
	if (batch == 0)
	{
		close(handle);
		return;
	}
	batch->m_inputs = 0;
	batch->m_count = count;
	batch->m_inputs = new TOUCHINPUT[count];
	if (batch->m_inputs == 0)
	{
		close(handle);
		delete batch;
		return;
	}
	if (!getInfo(handle, batch->m_count, batch->m_inputs, sizeof(TOUCHINPUT)))
	{
		close(handle);
		delete[] batch->m_inputs;
		delete batch;
		return;
	}
	RECT client;
	GetClientRect(g_SlInput_Platform_window, &client);
	for (unsigned int i = 0; i < batch->m_count; ++i)
	{
		POINT point;
		point.x = batch->m_inputs[i].x / 100;
		point.y = batch->m_inputs[i].y / 100;
		ScreenToClient(g_SlInput_Platform_window, &point);
		batch->m_inputs[i].x = point.x;
		batch->m_inputs[i].y = point.y;
	}
	g_SlTouchPad_Platform_queueLock.Lock();
	g_SlTouchPad_Platform_queue.push_back(batch);
	g_SlTouchPad_Platform_queueLock.Unlock();
	close(handle);
}
