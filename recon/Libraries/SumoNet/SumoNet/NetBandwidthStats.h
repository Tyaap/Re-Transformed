#pragma once
// Hand-written. The net manager's bandwidth statistics (NetManager +0x2C): a ring of 200 samples of
// the bits of each frame in five categories, and the most bytes seen in a frame.
namespace SumoNet
{
	// what a sample comes to: its bytes and the share of the first four categories in one byte's worth
	struct NetBandwidthSummary
	{
		unsigned int m_bytes;
		unsigned int m_unknown4;
		float m_share[4];
		float m_firstShare;
	};

	struct NetBandwidthSample
	{
		unsigned int m_bits[5];

		NetBandwidthSummary Summarise() const;      // 0x004843B0
	};

	class NetBandwidthStats
	{
	public:
		NetBandwidthSample m_samples[200];
		unsigned int m_sampleCount;                 // +0xFA0
		NetBandwidthSample* m_pCurrent;             // +0xFA4
		unsigned int m_peakBytes;                   // +0xFA8

		void NextSample();                          // 0x00484350
	};
}
