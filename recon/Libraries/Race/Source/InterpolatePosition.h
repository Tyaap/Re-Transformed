#pragma once
// Hand-written (docs/Overrides.csv: hand). A network racer's position smoother (Libraries/Race/Source/NetworkInterpolatePosition.cpp),
// held by NetworkMethodLinearNew: three interpolators (x, y, z) and the last sample, output and error.
// SumoNet::NetInterpolate<int, float> keeps a history of (time, value) samples (newest first) and a fitted polynomial
// (SumoNet::Polynomial<int, float>: its degree and three coefficient arrays; it has a virtual destructor).
// Known: the size (0xA0), the interpolators (0x1C bytes apart: the sample count, the samples, the polynomial with its degree
// (-1 for none) and coefficient arrays), the last sample (PushBackPosition), the last time and output (GetPosition) and the error
// (ConvergeError).
// Assumed: the member names, the three unused words. Not verified against the running game.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

namespace SumoNet
{
	template <class T, class V>
	class Polynomial
	{
	public:
		Polynomial() : m_degree(0), m_a(0), m_b(0), m_c(0) {}
		virtual ~Polynomial()
		{
			Free();
		}

		void Free()
		{
			m_degree = 0;
			if (m_a != 0 && m_b != 0 && m_c != 0)
			{
				delete[] m_a;
				delete[] m_b;
				delete[] m_c;
				m_a = 0;
				m_b = 0;
				m_c = 0;
			}
		}

		void Allocate(int degree)
		{
			m_degree = degree;
			m_a = new V[degree + 1];
			m_b = new V[degree + 1];
			m_c = new V[degree + 1];
		}

		int m_degree;
		V* m_a;
		V* m_b;
		V* m_c;
	};

	template <class T, class V>
	class NetInterpolate
	{
	public:
		struct Sample
		{
			T m_time;
			V m_value;
		};

		NetInterpolate() : m_count(0), m_samples(0) {}
		~NetInterpolate()
		{
			m_polynomial.Free();
			if (m_samples != 0)
			{
				delete[] m_samples;
				m_samples = 0;
			}
			m_count = 0;
		}

		void Initialise(unsigned int count)
		{
			if (m_samples != 0)
			{
				m_polynomial.Free();
				if (m_samples != 0)
				{
					delete[] m_samples;
					m_samples = 0;
				}
				m_count = 0;
			}
			m_count = count;
			m_samples = new Sample[count];
			for (unsigned int i = 0; i < count; ++i)
			{
				m_samples[i].m_time = 0;
				m_samples[i].m_value = 0;
			}
			m_polynomial.Allocate(static_cast<int>(count) - 1);
			if (m_polynomial.m_a != 0 && m_polynomial.m_b != 0 && m_polynomial.m_c != 0)
			{
				for (unsigned int i = 0; i < static_cast<unsigned int>(m_polynomial.m_degree + 1); ++i)
				{
					m_polynomial.m_a[i] = 0;
					m_polynomial.m_b[i] = 0;
					m_polynomial.m_c[i] = 0;
				}
			}
		}

		// a sample added at the front, the oldest dropped
		void PushBack(T time, V value)
		{
			if (m_samples == 0)
			{
				return;
			}
			for (unsigned int i = m_count; --i != 0;)
			{
				m_samples[i] = m_samples[i - 1];
			}
			Sample& front = m_samples[0];
			front.m_value = value;
			front.m_time = time;
		}

		// the straight line through the two newest samples, at a time
		V Linear(T time) const
		{
			return ((m_samples[1].m_value - m_samples[0].m_value) / static_cast<V>(m_samples[1].m_time - m_samples[0].m_time)) *
				static_cast<V>(time - m_samples[0].m_time) +
				m_samples[0].m_value;
		}

		unsigned int m_count;
		Sample* m_samples;
		Polynomial<T, V> m_polynomial;
	};
}

class InterpolatePosition
{
public:
	InterpolatePosition();                              // 0x008D9EE0
	~InterpolatePosition();                             // 0x008D9F80
	void Reset();                                       // 0x008D9B60
	SlSimdMath::SlVector4* ConvergeError(SlSimdMath::SlVector4* step, int time);            // 0x008D9C00
	SlSimdMath::SlVector4* GetPosition(SlSimdMath::SlVector4* out, int time, bool converge);  // 0x008D9F90
	void PushBackPosition(unsigned int time, SlSimdMath::SlVector4& position);                // 0x008DA0A0

	SumoNet::NetInterpolate<int, float> m_axes[3];    // +0x00 x, y, z
	SlSimdMath::SlVector4 m_lastSample;               // +0x60
	int m_lastTime;                                     // +0x70
	SlSimdMath::SlVector4 m_lastOutput;               // +0x80
	SlSimdMath::SlVector4 m_error;                    // +0x90
};
