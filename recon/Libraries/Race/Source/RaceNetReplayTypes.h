#pragma once
// The net replay's recorded data (RaceNetReplay, Libraries/Race/Source/RaceNetReplay.cpp).

// one recorded frame: its replay time (ms) and 0x80 bytes of network data per racer
struct RaceNetReplayFrame
{
	unsigned int m_time; // +0x000
	unsigned char m_racerData[10][128]; // +0x004
};

// one stored network message: its replay time, its type and its written bytes
struct RaceNetReplayMessage
{
	unsigned int m_time; // +0x00
	unsigned char m_type; // +0x04
	unsigned char m_size; // +0x05
	unsigned char m_data[66]; // +0x06
};
