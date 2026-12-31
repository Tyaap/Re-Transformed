#include "SlMemory/Common/SlMemory.h"
#include "SlInputDevice.h"
#include "SlInput.h"
#include <new>

namespace
{
	// Guessed: the names.
	enum
	{
		kChannel_Focus = 10,
		kChannel_FocusAlias = 11
	};
}

// nothing to reset in the base device
void SlInputDevice::ResetStates()
{
}

unsigned int SlInputDevice::GetCleanedFocusChannelRead(unsigned int channel) const
{
	if (channel == kChannel_FocusAlias)
	{
		channel = kChannel_Focus;
	}
	if (channel >= m_numChannels || channel == kChannel_Focus)
	{
		channel = m_focusChannel;
	}
	return channel;
}

unsigned int SlInputDevice::GetCleanedFocusChannelWrite(unsigned int channel) const
{
	if (channel >= m_numChannels || channel == kChannel_Focus)
	{
		channel = m_focusChannel;
	}
	return channel;
}

int SlInputDevice::IsChannelDown(unsigned int channel, unsigned int buttons) const
{
	return (m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_held & buttons) != 0;
}

int SlInputDevice::IsChannelPressed(unsigned int channel, unsigned int buttons) const
{
	return (m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_pressed & buttons) != 0;
}

SlInputDevice::~SlInputDevice()
{
}

void SlInputDevice::SetDefaultAnalogConfig()
{
	m_numAnalogConfigs = 0;
}

void SlInputDevice::SetFocusChannel(unsigned int channel)
{
	m_focusChannel = channel;
}

void SlInputDevice::SetAnalogConfig(unsigned int count, const SlInputAnalogConfig* configs)
{
	if (count >= 32)
	{
		count = 32;
	}
	m_numAnalogConfigs = count;
	for (unsigned int i = 0; i < m_numAnalogConfigs; ++i)
	{
		m_analogConfigs[i] = configs[i];
		if (m_analogConfigs[i].m_kind == SlInputAnalogConfig::kShape_Round || m_analogConfigs[i].m_kind == SlInputAnalogConfig::kShape_RoundNegate)
		{
			for (unsigned int j = 0; j < i; ++j)
			{
				if (m_analogConfigs[j].m_otherChannel != 0xFFFFFFFF && m_analogConfigs[j].m_otherChannel == m_analogConfigs[i].m_channel)
				{
					m_analogConfigs[i].m_deadZone = 0.0f;
					m_analogConfigs[i].m_otherChannel = 0xFFFFFFFF;
					m_analogConfigs[i].m_kind = m_analogConfigs[i].m_kind != SlInputAnalogConfig::kShape_Round ? SlInputAnalogConfig::kShape_Negate
						: SlInputAnalogConfig::kShape_Direct;
					break;
				}
			}
		}
	}
}

SlInputDevice::SlInputDevice()
{
	m_deviceIndex = 0;
	m_present = 0;
	m_unknown1BC = 1;
	m_enabled = 1;
	m_inUse = 0;
	m_numChannels = SlInput::ms_uNumberOfFocusChannels;
	m_focusChannel = SlInput::ms_uCurrentFocusChannel;
	for (unsigned int i = 0; i < 35; ++i)
	{
		m_channelMasks[i] = 1u << (i & 31);  // (the last three repeat, as they did on x86)
	}
	for (unsigned int i = 0; i < 32; ++i)
	{
		m_analogRemap[i] = i;
		m_analogScale[i] = 1.0f;
	}
	m_name = "Not_Set";
}

void SlInputDevice::Remove(bool)
{
	SlInputDeviceVector& devices = *SlInput::m_Device;
	for (SlInputDeviceVector::iterator it = devices.begin(); it != devices.end(); ++it)
	{
		if (*it == this)
		{
			devices.erase(it);
			return;
		}
	}
}

void SlInputDevice::Add()
{
	SetDefaultRemapTable();
	m_deviceIndex = static_cast<unsigned int>(SlInput::m_Device->size());
	SlInput::m_Device->push_back(this);
}

int SlInputDevice::IsChannelRepeating(unsigned int channel, unsigned int buttons) const
{
	return (m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_repeating & buttons) != 0;
}

bool SlInputDevice::IsChannelReleased(unsigned int channel, unsigned int buttons) const
{
	return (m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_released & buttons) != 0;
}
