#include "SlInput.h"
#include "SlGamepad.h"
#include "SlInputDevice.h"
#include "SlInputDevices.h"
#include "SlInputMappings.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPadChannelState.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlCore.h"
#include <new>
#include <string.h>
#include <vector>
#include <math.h>

unsigned int SlGamepad::ms_bDisableRumble;  // 0x00BC5EC4  (1 unless the profile's flag is set)

// the pad's type and whether it has one (none here)
int SlGamepad::GetPadType(unsigned int& type)
{
	type = 0;
	return 0;
}

// the raw analog input feeding a channel: its index among the analog pairs, 0 when none
unsigned int SlGamepad::GetRawAnalogFromChannel(unsigned int channel) const
{
	const unsigned int count = m_numAnalogPairs;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_analogPairs[i].m_to == channel)
		{
			return i;
		}
	}
	return 0;
}

void SlGamepad::UpdateState(unsigned int buttons, const float* analogs)
{
	SlPadChannelState& state = m_pPadChannels[SlInputDevice::GetCleanedFocusChannel(m_focusChannel)];
	float* const analog = state.m_analogs;
	float* const previous = state.m_previousAnalogs;
	state.m_analogChanged = 0;
	state.m_anyAnalog = 0;
	memcpy(previous, analog, sizeof(state.m_previousAnalogs));
	memset(analog, 0, sizeof(state.m_analogs));
	state.m_rawButtons = buttons;
	unsigned int mapped = 0;
	for (unsigned int i = 0; i < m_numButtonPairs; ++i)
	{
		if ((m_buttonPairs[i].m_from & buttons) != 0)
		{
			mapped |= m_buttonPairs[i].m_to;
		}
	}
	const unsigned int held = state.m_held;
	state.m_repeating = held & mapped;
	state.m_pressed = ~held & mapped;
	state.m_held = mapped;
	state.m_released = ~mapped & held;
	m_pressedSinceFocus |= state.m_pressed;
	state.m_released &= m_pressedSinceFocus;
	for (unsigned int i = 0; i < m_numAnalogPairs; ++i)
	{
		const unsigned int from = m_analogPairs[i].m_from;
		const unsigned int to = m_analogPairs[i].m_to;
		const float value = analogs[from];
		state.m_rawAnalogs[from] = value;
		if (value > m_analogScale[to])
		{
		}
		analog[m_analogRemap[to]] = value;
	}
	for (unsigned int i = 0; i < m_numButtonMappings; ++i)
	{
		const SlInputAnalogMapping& entry = m_buttonMappings[i];
		const unsigned int channel = entry.m_channel;
		const unsigned int kind = entry.m_kind;
		const float dead = entry.m_deadZone;
		const float value = analog[channel];
		float result;
		switch (kind)
		{
		case SlInputAnalogMapping::kShape_Negate:
			result = -value;
			break;
		case SlInputAnalogMapping::kShape_DeadZone:
			result = value > dead ? (value - dead) / (1.0f - dead) : 0.0f;
			break;
		case SlInputAnalogMapping::kShape_DeadZoneNegate:
			result = value > dead ? -((value - dead) / (1.0f - dead)) : 0.0f;
			break;
		case SlInputAnalogMapping::kShape_Centre:
			result = (value - 0.5f) * 2.0f;
			break;
		case SlInputAnalogMapping::kShape_CentreDeadZone:
		case SlInputAnalogMapping::kShape_CentreDeadZoneNegate:
			result = (value - 0.5f) * 2.0f;
			if (result > dead)
			{
				result = (result - dead) / (1.0f - dead);
			}
			else if (result < -dead)
			{
				result = (result + dead) / (1.0f - dead);
			}
			else
			{
				result = 0.0f;
			}
			if (kind == SlInputAnalogMapping::kShape_CentreDeadZoneNegate)
			{
				result = -result;
			}
			break;
		case SlInputAnalogMapping::kShape_Round:
		case SlInputAnalogMapping::kShape_RoundNegate:
		{
			const unsigned int other = entry.m_otherChannel;
			float x = (value - 0.5f) * 2.0f;
			float y = (analog[other] - 0.5f) * 2.0f;
			const float lengthSquared = x * x + y * y;
			if (lengthSquared > dead * dead)
			{
				const float length = sqrtf(lengthSquared);
				float scale = (length - dead) / (1.0f - dead);
				if (scale > 1.0f)
				{
					scale = 1.0f;
				}
				scale /= length;
				x = scale * x;
				if (x < -1.0f)
				{
					x = -1.0f;
				}
				else if (x > 1.0f)
				{
					x = 1.0f;
				}
				y = scale * y;
				if (y < -1.0f)
				{
					y = -1.0f;
				}
				else if (y > 1.0f)
				{
					y = 1.0f;
				}
			}
			else
			{
				x = 0.0f;
				y = 0.0f;
			}
			analog[other] = y;
			result = kind == SlInputAnalogMapping::kShape_RoundNegate ? -x : x;
			break;
		}
		case SlInputAnalogMapping::kShape_CentreNegate:
			result = -((value - 0.5f) * 2.0f);
			break;
		case SlInputAnalogMapping::kShape_HalfPositive:
			result = value * 2.0f - 1.0f;
			if (result < 0.0f)
			{
				result = 0.0f;
			}
			break;
		case SlInputAnalogMapping::kShape_HalfNegative:
			result = value * 2.0f - 1.0f;
			if (result > 0.0f)
			{
				result = 0.0f;
			}
			result = -result;
			break;
		case SlInputAnalogMapping::kShape_Button:
			result = (state.m_held & entry.m_otherChannel) != 0 ? 1.0f : 0.0f;
			break;
		default:
			result = value;
			break;
		}
		analog[channel] = m_analogScale[channel] * result;
		state.m_analogChanged |= analog[channel] != previous[channel];
		state.m_anyAnalog |= analog[channel] != 0.0f;
	}
}

void SlGamepad::ResetState(unsigned int channel)
{
	SlPadChannelState& state = m_pPadChannels[SlInputDevice::GetCleanedFocusChannel(channel)];
	state.m_rawButtons = 0;
	state.m_held = 0;
	state.m_pressed = 0;
	state.m_released = 0;
	state.m_repeating = 0;
	state.m_anyAnalog = 0;
	state.m_analogChanged = 0;
	memset(state.m_analogs, 0, sizeof(state.m_analogs));
	memset(state.m_rawAnalogs, 0, sizeof(state.m_rawAnalogs));
	memset(state.m_previousAnalogs, 0, sizeof(state.m_previousAnalogs));
}

void SlGamepad::SetFocusChannel(unsigned int channel)
{
	const SlPadChannelState& from = m_pPadChannels[GetCleanedFocusChannelRead(m_focusChannel)];
	SlPadChannelState& to = m_pPadChannels[GetCleanedFocusChannel(channel)];
	memcpy(to.m_analogs, from.m_analogs, sizeof(to.m_analogs));
	to.m_held = from.m_held;
	m_pressedSinceFocus = ~from.m_held;
	// not in the original: the input's views (SlInput.h) dropped when the focus moves; not when it stays (the menu
	// pad sets its focus at every read, which would drop the presses the views keep for the 60 Hz tick)
	if (GetCleanedFocusChannel(channel) != GetCleanedFocusChannel(m_focusChannel))
	{
		SlInput_ViewReset(this);
	}
	ResetState(m_focusChannel);
	m_focusChannel = channel;
}

// the base device's Open, Update and Close do nothing.
void SlGamepad::Open()
{
}

void SlGamepad::Update()
{
}

void SlGamepad::Close()
{
}

void SlGamepad::ResetStates()
{
	SlInput_ViewReset(this);  // not in the original: the input's views (SlInput.h)
	for (unsigned int channel = 0; channel < m_numChannels; ++channel)
	{
		ResetState(channel);
	}
	SlInputDevice::ResetStates();
}

SlStringT<char> SlGamepad::GetDeviceFriendlyName() const
{
	SlStringT<char> name;
	name.Sprintf("Gamepad %d", m_typeIndex + 1);
	return name;
}

SlStringT<char> SlGamepad::GetButtonFriendlyName(unsigned int button) const
{
	SlStringT<char> name;
	name.Sprintf("Button %d", button);
	return name;
}

// "+" or "-" for the two directions of a channel
SlStringT<char> SlGamepad::GetAnalogFriendlyName(unsigned int channel, bool negative) const
{
	SlStringT<char> name;
	name.Sprintf("Analog Channel %d (%c)", channel, negative ? '-' : '+');
	return name;
}

SlGamepad::SlGamepad()
{
	m_numButtonPairs = 0;
	m_numAnalogPairs = 0;
	m_numButtonMappings = 0;
	m_unknown580 = -1;
	m_unknown584 = 0;
	m_touchConnected = 0;
	m_pressedSinceFocus = 0;
	m_advancedControls = 0;
	m_pPadChannels = new SlPadChannelState[m_numChannels];
	m_pTouchPads[0] = 0;
	ResetStates();
}

void SlGamepad::Remove(bool all)
{
	SlInputDeviceVector& pads = *g_pInputDevices;
	for (SlInputDeviceVector::iterator it = pads.begin(); it != pads.end(); ++it)
	{
		if (*it == this)
		{
			pads.erase(it);
			break;
		}
	}
	if (all)
	{
		SlInputDevice::Remove(all);
	}
}

void SlGamepad::Add()
{
	m_typeIndex = static_cast<unsigned int>(g_pInputDevices->size());
	g_pInputDevices->push_back(this);
	SlInputDevice::Add();
}

SlGamepad::~SlGamepad()
{
	delete[] m_pPadChannels;
}
