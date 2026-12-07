#include "SlThreadGateBank_Platform.h"

#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <windows.h>
#include "SlCore/Common/SlCore.h"

SlThreadGateSlow::SlThreadGateSlow()
{
	InterlockedExchange(&m_state, kGate_Shut);
	m_event = INVALID_HANDLE_VALUE;
}

SlThreadGateSlow::~SlThreadGateSlow()
{
	if (m_event != INVALID_HANDLE_VALUE)
	{
		CloseHandle(m_event);
		m_event = INVALID_HANDLE_VALUE;
	}
}

void SlThreadGateBank_Platform::Wait(int index)
{
	if (index < 0 || index >= m_count)
	{
		Sleep(1);
		return;
	}
	SlThreadGateSlow& gate = m_pGates[index];
	if (InterlockedExchange(&gate.m_state, kGate_Waiting) != kGate_Shut)
	{
		InterlockedCompareExchange(&gate.m_state, kGate_Shut, kGate_Waiting);
		return;
	}
	if (WaitForSingleObject(gate.m_event, INFINITE) == WAIT_OBJECT_0 && InterlockedCompareExchange(&gate.m_state, kGate_Shut, kGate_Signalled) != kGate_Signalled
		&& WaitForSingleObject(gate.m_event, INFINITE) == WAIT_OBJECT_0)
	{
		InterlockedCompareExchange(&gate.m_state, kGate_Shut, kGate_Signalled);
	}
}

void SlThreadGateBank_Platform::Signal(int index)
{
	if (index >= 0 && index < m_count)
	{
		SlThreadGateSlow& gate = m_pGates[index];
		if (InterlockedExchange(&gate.m_state, kGate_Signalled) == kGate_Waiting)
		{
			SetEvent(gate.m_event);
		}
	}
}

void SlThreadGateBank_Platform::SignalAll()
{
	for (int i = 0; i < m_count; ++i)
	{
		SlThreadGateSlow& gate = m_pGates[i];
		if (InterlockedExchange(&gate.m_state, kGate_Signalled) == kGate_Waiting)
		{
			SetEvent(gate.m_event);
		}
	}
}

void SlThreadGateBank_Platform::SignalMask(unsigned int mask)
{
	mask &= (1u << m_count) - 1;
	while (mask != 0)
	{
		const int index = SlHighestBit_Slow(mask);
		mask ^= 1u << index;
		SlThreadGateSlow& gate = m_pGates[index];
		if (InterlockedExchange(&gate.m_state, kGate_Signalled) == kGate_Waiting)
		{
			SetEvent(gate.m_event);
		}
	}
}

void SlThreadGateBank_Platform::Kill()
{
	if (m_pGates != 0)
	{
		for (int i = m_count - 1; i >= 0; --i)
		{
			HANDLE& event = m_pGates[i].m_event;
			if (event != INVALID_HANDLE_VALUE)
			{
				CloseHandle(event);
				event = INVALID_HANDLE_VALUE;
			}
		}
		delete[] m_pGates;
		m_pGates = 0;
	}
	m_count = 0;
}

void SlThreadGateBank_Platform::Init(int count)
{
	m_count = count;
	m_pGates = new SlThreadGateSlow[count];
	for (int i = 0; i < count; ++i)
	{
		SlThreadGateSlow& gate = m_pGates[i];
		InterlockedExchange(&gate.m_state, kGate_Shut);
		if (gate.m_event == INVALID_HANDLE_VALUE)
		{
			gate.m_event = CreateEventA(0, FALSE, FALSE, 0);
		}
	}
}
