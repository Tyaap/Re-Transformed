#pragma once
// Uncapped frame rate, Plan A phase 2: the blend between the last two simulation ticks that render-only frames draw.
// Not part of the original game. Header-only and free of the engine's types so the unit tests can build it alone.
//
// Matrices are 16 floats, row-major, row-vector convention as in the engine (rows 0-2 the axes, row 3 the position;
// world = local * parent).
//
// BlendWorld splits each upper 3x3 into a shape K and a rotation R (M = K * R, R orthonormal from Gram-Schmidt on the
// rows, K = M * R^T: scale, shear and mirroring all stay in K), lerps K and the remaining components, nlerps R. At
// alpha 0 and 1 the result is the end matrix itself, and identical ends give that matrix bit for bit.
//
// SeInterpolationSet keeps the previous and current world of every node that moved, and replays the blend on each
// display frame: nodes that moved this tick get the blend, nodes whose renderer copy is still a blend from an earlier
// tick get their final matrix once, and nothing else is sent.

#include <math.h>
#include <string.h>

// (windows.h's declarations, without it)
struct _RTL_SRWLOCK;
extern "C" __declspec(dllimport) void __stdcall AcquireSRWLockExclusive(_RTL_SRWLOCK* lock);
extern "C" __declspec(dllimport) void __stdcall ReleaseSRWLockExclusive(_RTL_SRWLOCK* lock);
extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();

namespace SeInterpolation
{
	// a node that moves further than this in one tick, or turns more than 90 degrees, is not blended (a teleport)
	const float kSnapDistance = 10.0f;
	const float kSnapCosHalfAngle = 0.70710678f;   // cos(45 degrees): a quaternion dot below this is over 90 degrees

	// Held while any of the blending's tables is used (the Sets here, the entities' poses and colours, the animators'
	// samples, the lights): the main thread blends while the loading thread makes, places and frees nodes (the particles
	// of a loaded weapon pod or boost pad). One lock for them all; a thread that has it may take it again.
	class TableGuard
	{
	public:
		TableGuard()
		{
			State& state = Shared();
			const unsigned long thread = GetCurrentThreadId();
			if (state.m_owner != thread)
			{
				AcquireSRWLockExclusive(reinterpret_cast<_RTL_SRWLOCK*>(&state.m_pLock));
				state.m_owner = thread;
			}
			++state.m_depth;
		}
		~TableGuard()
		{
			State& state = Shared();
			if (--state.m_depth == 0)
			{
				state.m_owner = 0;
				ReleaseSRWLockExclusive(reinterpret_cast<_RTL_SRWLOCK*>(&state.m_pLock));
			}
		}

	private:
		// plain values, zero from the start: no constructor two threads could run
		struct State
		{
			void* m_pLock;
			volatile unsigned long m_owner;
			unsigned int m_depth;
		};
		static State& Shared()
		{
			static State state;
			return state;
		}
		TableGuard(const TableGuard&);
		TableGuard& operator=(const TableGuard&);
	};

	struct Quat
	{
		float x, y, z, w;
	};

	inline float Lerp(float a, float b, float t)
	{
		return a + (b - a) * t;
	}

	inline float Dot3(const float* a, const float* b)
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	// determinant of the upper 3x3 of a 4x4
	inline float Det3(const float* m)
	{
		return m[0] * (m[5] * m[10] - m[6] * m[9])
			- m[1] * (m[4] * m[10] - m[6] * m[8])
			+ m[2] * (m[4] * m[9] - m[5] * m[8]);
	}

	// orthonormal rotation (3x3, rows) from the upper 3x3 of m by Gram-Schmidt on its rows; false if degenerate
	inline bool ExtractRotation(const float* m, float* r)
	{
		const float lx = sqrtf(Dot3(m, m));
		if (!(lx > 1e-6f))
		{
			return false;
		}
		r[0] = m[0] / lx; r[1] = m[1] / lx; r[2] = m[2] / lx;
		const float d = Dot3(m + 4, r);
		float y0 = m[4] - d * r[0], y1 = m[5] - d * r[1], y2 = m[6] - d * r[2];
		const float ly = sqrtf(y0 * y0 + y1 * y1 + y2 * y2);
		if (!(ly > 1e-6f * lx) || !(ly > 1e-12f))
		{
			return false;
		}
		y0 /= ly; y1 /= ly; y2 /= ly;
		r[3] = y0; r[4] = y1; r[5] = y2;
		r[6] = r[1] * y2 - r[2] * y1;
		r[7] = r[2] * y0 - r[0] * y2;
		r[8] = r[0] * y1 - r[1] * y0;
		return true;
	}

	inline Quat QuatFromRotation(const float* r)
	{
		Quat q;
		const float trace = r[0] + r[4] + r[8];
		if (trace > 0.0f)
		{
			const float s = 0.5f / sqrtf(trace + 1.0f);
			q.w = 0.25f / s;
			q.x = (r[7] - r[5]) * s;
			q.y = (r[2] - r[6]) * s;
			q.z = (r[3] - r[1]) * s;
		}
		else if (r[0] > r[4] && r[0] > r[8])
		{
			const float s = 2.0f * sqrtf(1.0f + r[0] - r[4] - r[8]);
			q.w = (r[7] - r[5]) / s;
			q.x = 0.25f * s;
			q.y = (r[1] + r[3]) / s;
			q.z = (r[2] + r[6]) / s;
		}
		else if (r[4] > r[8])
		{
			const float s = 2.0f * sqrtf(1.0f + r[4] - r[0] - r[8]);
			q.w = (r[2] - r[6]) / s;
			q.x = (r[1] + r[3]) / s;
			q.y = 0.25f * s;
			q.z = (r[5] + r[7]) / s;
		}
		else
		{
			const float s = 2.0f * sqrtf(1.0f + r[8] - r[0] - r[4]);
			q.w = (r[3] - r[1]) / s;
			q.x = (r[2] + r[6]) / s;
			q.y = (r[5] + r[7]) / s;
			q.z = 0.25f * s;
		}
		return q;
	}

	inline void RotationFromQuat(const Quat& q, float* r)
	{
		const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
		const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
		const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
		r[0] = 1.0f - 2.0f * (yy + zz); r[1] = 2.0f * (xy - wz); r[2] = 2.0f * (xz + wy);
		r[3] = 2.0f * (xy + wz); r[4] = 1.0f - 2.0f * (xx + zz); r[5] = 2.0f * (yz - wx);
		r[6] = 2.0f * (xz - wy); r[7] = 2.0f * (yz + wx); r[8] = 1.0f - 2.0f * (xx + yy);
	}

	inline float QuatDot(const Quat& a, const Quat& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	}

	// normalised lerp along the shorter arc
	inline Quat Nlerp(const Quat& a, Quat b, float t)
	{
		if (QuatDot(a, b) < 0.0f)
		{
			b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w;
		}
		Quat q;
		q.x = Lerp(a.x, b.x, t); q.y = Lerp(a.y, b.y, t); q.z = Lerp(a.z, b.z, t); q.w = Lerp(a.w, b.w, t);
		const float length = sqrtf(QuatDot(q, q));
		q.x /= length; q.y /= length; q.z /= length; q.w /= length;
		return q;
	}

	enum BlendResult
	{
		BlendResult_Curr,       // out is curr (alpha >= 1, ends identical): the renderer already has it
		BlendResult_Snapped,    // out is curr because the move is a teleport
		BlendResult_Blended     // out lies between prev and curr
	};

	// out = the world matrix alpha of the way from prev to curr (alpha in [0, 1]). A turn of over 90 degrees in a
	// tick snaps, unless holdSpin: then it is taken for a part spinning fast (a wheel at speed turns several
	// radians a tick, which no blend can follow) on something that moves smoothly, and the rotation is the newest
	// tick's while the position and shape still blend, so the part stays on its blended car. The newest, not the
	// nearer: the rotation then steps once a tick, as the original showed it, and not halfway through the tick
	// (where it would change with the frame: a flicker). moves: known to be a move however far it goes in a tick (a
	// camera's fast zoom), so the distance does not snap it.
	inline BlendResult BlendWorld(const float* prev, const float* curr, float alpha, float* out, bool holdSpin = false, bool moves = false)
	{
		if (alpha >= 1.0f || memcmp(prev, curr, 16 * sizeof(float)) == 0)
		{
			memcpy(out, curr, 16 * sizeof(float));
			return BlendResult_Curr;
		}
		if (alpha < 0.0f)
		{
			alpha = 0.0f;
		}
		const float dx = curr[12] - prev[12], dy = curr[13] - prev[13], dz = curr[14] - prev[14];
		if (!moves && !(dx * dx + dy * dy + dz * dz <= kSnapDistance * kSnapDistance))
		{
			memcpy(out, curr, 16 * sizeof(float));
			return BlendResult_Snapped;
		}
		float r0[9], r1[9];
		const bool rotations = ExtractRotation(prev, r0) && ExtractRotation(curr, r1);
		const float det0 = Det3(prev), det1 = Det3(curr);
		if (!rotations || (det0 < 0.0f) != (det1 < 0.0f))
		{
			// degenerate (an axis scaled to nothing) or the handedness flips: a plain lerp of every component
			for (int i = 0; i < 16; ++i)
			{
				out[i] = Lerp(prev[i], curr[i], alpha);
			}
			return BlendResult_Blended;
		}
		const Quat q0 = QuatFromRotation(r0);
		const Quat q1 = QuatFromRotation(r1);
		float rb[9];
		if (!(fabsf(QuatDot(q0, q1)) >= kSnapCosHalfAngle))
		{
			if (!holdSpin)
			{
				memcpy(out, curr, 16 * sizeof(float));
				return BlendResult_Snapped;
			}
			memcpy(rb, r1, sizeof(rb));
		}
		else
		{
			RotationFromQuat(Nlerp(q0, q1, alpha), rb);
		}
		for (int i = 0; i < 3; ++i)
		{
			// K = M * R^T for each end, blended
			float k[3];
			for (int j = 0; j < 3; ++j)
			{
				const float k0 = prev[i * 4 + 0] * r0[j * 3 + 0] + prev[i * 4 + 1] * r0[j * 3 + 1] + prev[i * 4 + 2] * r0[j * 3 + 2];
				const float k1 = curr[i * 4 + 0] * r1[j * 3 + 0] + curr[i * 4 + 1] * r1[j * 3 + 1] + curr[i * 4 + 2] * r1[j * 3 + 2];
				k[j] = Lerp(k0, k1, alpha);
			}
			for (int j = 0; j < 3; ++j)
			{
				out[i * 4 + j] = k[0] * rb[0 * 3 + j] + k[1] * rb[1 * 3 + j] + k[2] * rb[2 * 3 + j];
			}
			out[i * 4 + 3] = Lerp(prev[i * 4 + 3], curr[i * 4 + 3], alpha);
		}
		for (int j = 12; j < 16; ++j)
		{
			out[j] = Lerp(prev[j], curr[j], alpha);
		}
		return BlendResult_Blended;
	}

	// a growable array of plain values
	template <class T>
	class Array
	{
	public:
		Array() : m_pData(0), m_size(0), m_capacity(0) {}
		~Array() { delete[] m_pData; }

		void Push(const T& value)
		{
			if (m_size == m_capacity)
			{
				const unsigned int capacity = m_capacity != 0 ? m_capacity * 2 : 64;
				T* const data = new T[capacity];
				if (m_size != 0)
				{
					memcpy(data, m_pData, m_size * sizeof(T));
				}
				delete[] m_pData;
				m_pData = data;
				m_capacity = capacity;
			}
			m_pData[m_size++] = value;
		}
		void Clear() { m_size = 0; }
		// shortened to its first size values
		void Resize(unsigned int size) { if (size < m_size) { m_size = size; } }
		unsigned int Size() const { return m_size; }
		T& operator[](unsigned int i) { return m_pData[i]; }
		const T& operator[](unsigned int i) const { return m_pData[i]; }
		void Swap(Array& other)
		{
			T* const data = m_pData; m_pData = other.m_pData; other.m_pData = data;
			unsigned int n = m_size; m_size = other.m_size; other.m_size = n;
			n = m_capacity; m_capacity = other.m_capacity; other.m_capacity = n;
		}

	private:
		Array(const Array&);
		Array& operator=(const Array&);
		T* m_pData;
		unsigned int m_size;
		unsigned int m_capacity;
	};

	// The most ticks one blend may span (the ticks in a 60 Hz tick). A node written in every
	// tick blends over one tick; one written only at the 60 Hz tick (every few ticks) blends from its previous
	// world to its new one over the ticks between them, up to this many, so it moves as smoothly as it did at 60 Hz.
	inline unsigned int& MaxSpan()
	{
		static unsigned int span = 1;
		return span;
	}

	// The previous and current world of each node that moved, keyed by the node's address. Any thread (TableGuard).
	class Set
	{
	public:
		// the renderer is given the world matrix of a node
		typedef void (*Sink)(void* key, const float* world, void* context);

		Set() : m_pEntries(0), m_entryCount(0), m_entryCapacity(0), m_freeHead(kNone), m_pBuckets(0), m_bucketMask(0),
			m_live(0), m_tick(0) {}
		~Set()
		{
			delete[] m_pEntries;
			delete[] m_pBuckets;
		}

		unsigned int Count() const { return m_live; }

		// The node's world was written in simulation tick 'tick'. owed 0: the caller sent it to the renderer as is.
		// owed 1: it did not, and the next Emit sends the node's world whatever it did since (blended, or as it is):
		// of the ticks between two display frames only the last is sent.
		void Record(void* key, const float* world, unsigned int tick, unsigned int owed = 0)
		{
			const TableGuard guard;
			Advance(tick);
			unsigned int index = Find(key);
			if (index != kNone && owed != 0)
			{
				Owe(index);
			}
			if (index == kNone)
			{
				index = Insert(key);
				Entry& entry = m_pEntries[index];
				memcpy(entry.m_prev, world, sizeof(entry.m_prev));
				memcpy(entry.m_curr, world, sizeof(entry.m_curr));
				entry.m_tick = tick;
				entry.m_snapTick = tick;
				entry.m_snapPending = 0;
				entry.m_span = 1;
				entry.m_listed = 1;
				PushRef(m_moved, index);
				if (owed != 0)
				{
					Owe(index);
				}
				return;
			}
			Entry& entry = m_pEntries[index];
			// the same world written again (a node the game moved also has its world rebuilt by the graph's next
			// update): not a move, and the blend running towards it goes on; restarted, it would end at once, the
			// node drawn at its newest world until its next move (one written at the 60 Hz tick, jumping between the
			// two on every 60 Hz tick)
			if (entry.m_snapPending == 0 && memcmp(entry.m_curr, world, sizeof(entry.m_curr)) == 0)
			{
				return;
			}
			if (entry.m_tick != tick)
			{
				memcpy(entry.m_prev, entry.m_curr, sizeof(entry.m_prev));
				const unsigned int since = tick - entry.m_tick;
				const unsigned int most = MaxSpan();
				// (after a rest longer than a 60 Hz tick the gap says nothing of the writer's rate: its last span
				// does, so a node moved at every tick blends over one tick again, not a whole 60 Hz tick)
				entry.m_span = since < 1 ? 1 : (since > most ? (entry.m_span < most ? entry.m_span : most) : since);
				entry.m_tick = tick;
				if (entry.m_listed == 0)
				{
					entry.m_listed = 1;
					PushRef(m_moved, index);
				}
			}
			memcpy(entry.m_curr, world, sizeof(entry.m_curr));
			if (entry.m_snapPending != 0)
			{
				entry.m_snapTick = tick;
				entry.m_snapPending = 0;
			}
			if (entry.m_snapTick == tick)
			{
				memcpy(entry.m_prev, entry.m_curr, sizeof(entry.m_prev));
			}
		}

		// the node is about to jump: its next world (in this tick or a later one) is drawn at once, not blended into.
		// The game sets a teleport on the physics body, and the node only takes it up when it is next written, which
		// may be in the next tick (a respot after the racers' nodes were written). 1 when the table holds the node.
		int Snap(void* key, unsigned int tick)
		{
			const TableGuard guard;
			Advance(tick);
			const unsigned int index = Find(key);
			if (index == kNone)
			{
				return 0;
			}
			m_pEntries[index].m_snapPending = 1;
			return 1;
		}

		// the node is going away: never touch it again
		void Remove(void* key)
		{
			const TableGuard guard;
			const unsigned int index = Find(key);
			if (index == kNone)
			{
				return;
			}
			EraseBucket(key);
			Entry& entry = m_pEntries[index];
			entry.m_key = 0;
			++entry.m_generation;
			entry.m_nextFree = m_freeHead;
			m_freeHead = index;
			--m_live;
		}

		// the node's world on that display frame as Emit gives it to the renderer, and the newest one; false when the
		// table does not hold the node (it is drawn where it is)
		bool WorldAt(const void* key, unsigned int tick, float alpha, float* world, float* newest) const
		{
			const TableGuard guard;
			const unsigned int index = Find(key);
			if (index == kNone)
			{
				return false;
			}
			const Entry& entry = m_pEntries[index];
			memcpy(newest, entry.m_curr, sizeof(entry.m_curr));
			BlendWorld(entry.m_prev, entry.m_curr, tick - entry.m_tick < entry.m_span ? Fraction(entry, tick, alpha) : 1.0f, world, true);
			return true;
		}

		// one display frame, 'alpha' of the way from tick 'tick - 1' to tick 'tick': the matrices the renderer needs
		void Emit(unsigned int tick, float alpha, Sink sink, void* context)
		{
			const TableGuard guard;
			Advance(tick);
			m_blendedNext.Clear();
			// renderer copies still blended from an earlier tick: their final matrix, once
			for (unsigned int i = 0; i < m_blended.Size(); ++i)
			{
				const Ref ref = m_blended[i];
				Entry& entry = m_pEntries[ref.m_index];
				if (entry.m_generation != ref.m_generation || entry.m_tick == tick || entry.m_renderBlended == 0 || entry.m_listed != 0)
				{
					continue;
				}
				sink(entry.m_key, entry.m_curr, context);
				entry.m_renderBlended = 0;
				entry.m_owed = 0;
			}
			float world[16];
			for (unsigned int i = 0; i < m_moved.Size(); ++i)
			{
				const Ref ref = m_moved[i];
				Entry& entry = m_pEntries[ref.m_index];
				if (entry.m_generation != ref.m_generation)
				{
					continue;
				}
				if (BlendWorld(entry.m_prev, entry.m_curr, Fraction(entry, tick, alpha), world, true) == BlendResult_Blended)
				{
					sink(entry.m_key, world, context);
					entry.m_renderBlended = 1;
					entry.m_owed = 0;
					m_blendedNext.Push(ref);
				}
				else if (entry.m_renderBlended != 0 || entry.m_owed != 0)
				{
					// blended on an earlier frame of this tick, or not sent yet
					sink(entry.m_key, entry.m_curr, context);
					entry.m_renderBlended = 0;
					entry.m_owed = 0;
				}
			}
			// the worlds still owed: nodes that moved in a tick before the last, or were written the same world again
			for (unsigned int i = 0; i < m_owed.Size(); ++i)
			{
				const Ref ref = m_owed[i];
				Entry& entry = m_pEntries[ref.m_index];
				if (entry.m_generation == ref.m_generation && entry.m_owed != 0)
				{
					sink(entry.m_key, entry.m_curr, context);
					entry.m_renderBlended = 0;
					entry.m_owed = 0;
				}
			}
			m_owed.Clear();
			m_blended.Swap(m_blendedNext);
		}

		void Clear()
		{
			const TableGuard guard;
			for (unsigned int i = 0; i < m_entryCount; ++i)
			{
				if (m_pEntries[i].m_key != 0)
				{
					Remove(m_pEntries[i].m_key);
				}
			}
			m_moved.Clear();
			m_blended.Clear();
			m_owed.Clear();
		}

	private:
		static const unsigned int kNone = 0xFFFFFFFFu;

		struct Entry
		{
			float m_prev[16];
			float m_curr[16];
			void* m_key;
			unsigned int m_generation;
			unsigned int m_tick;
			unsigned int m_snapTick;
			unsigned int m_snapPending;     // Snap: the next Record is not blended into
			unsigned int m_nextFree;
			unsigned int m_renderBlended;   // the renderer holds a blend, not m_curr (the entry is in m_blended)
			unsigned int m_span;            // the ticks from m_prev's to m_curr's (1 to MaxSpan())
			unsigned int m_listed;          // in m_moved
			unsigned int m_owed;            // the renderer has not been sent m_curr (the entry is in m_owed)
		};

		struct Ref
		{
			unsigned int m_index;
			unsigned int m_generation;
		};

		// alpha of the way from tick - 1 to tick; a blend spanning several ticks began at the tick it was recorded
		static float Fraction(const Entry& entry, unsigned int tick, float alpha)
		{
			if (entry.m_span <= 1)
			{
				return alpha;
			}
			const float fraction = (static_cast<float>(tick - entry.m_tick) + alpha) / static_cast<float>(entry.m_span);
			return fraction > 1.0f ? 1.0f : fraction;
		}

		void Advance(unsigned int tick)
		{
			if (tick != m_tick)
			{
				m_tick = tick;
				// the nodes still blending over several ticks stay listed
				unsigned int kept = 0;
				for (unsigned int i = 0; i < m_moved.Size(); ++i)
				{
					const Ref ref = m_moved[i];
					Entry& entry = m_pEntries[ref.m_index];
					if (entry.m_generation != ref.m_generation)
					{
						continue;
					}
					if (tick - entry.m_tick < entry.m_span)
					{
						m_moved[kept++] = ref;
					}
					else
					{
						entry.m_listed = 0;
					}
				}
				m_moved.Resize(kept);
			}
		}

		void Owe(unsigned int index)
		{
			if (m_pEntries[index].m_owed == 0)
			{
				m_pEntries[index].m_owed = 1;
				PushRef(m_owed, index);
			}
		}

		void PushRef(Array<Ref>& list, unsigned int index)
		{
			Ref ref;
			ref.m_index = index;
			ref.m_generation = m_pEntries[index].m_generation;
			list.Push(ref);
		}

		static unsigned int Hash(const void* key)
		{
			const unsigned int value = static_cast<unsigned int>(reinterpret_cast<size_t>(key));
			return (value >> 4) * 2654435761u;
		}

		unsigned int Find(const void* key) const
		{
			if (m_pBuckets == 0)
			{
				return kNone;
			}
			for (unsigned int slot = Hash(key) & m_bucketMask;; slot = (slot + 1) & m_bucketMask)
			{
				const unsigned int index = m_pBuckets[slot];
				if (index == kNone)
				{
					return kNone;
				}
				if (m_pEntries[index].m_key == key)
				{
					return index;
				}
			}
		}

		unsigned int Insert(void* key)
		{
			if ((m_live + 1) * 2 > m_bucketMask + 1 || m_pBuckets == 0)
			{
				Rehash(m_pBuckets == 0 ? 256 : (m_bucketMask + 1) * 2);
			}
			unsigned int index = m_freeHead;
			if (index != kNone)
			{
				m_freeHead = m_pEntries[index].m_nextFree;
			}
			else
			{
				if (m_entryCount == m_entryCapacity)
				{
					const unsigned int capacity = m_entryCapacity != 0 ? m_entryCapacity * 2 : 128;
					Entry* const entries = new Entry[capacity];
					if (m_entryCount != 0)
					{
						memcpy(entries, m_pEntries, m_entryCount * sizeof(Entry));
					}
					delete[] m_pEntries;
					m_pEntries = entries;
					m_entryCapacity = capacity;
				}
				index = m_entryCount++;
				m_pEntries[index].m_generation = 0;
			}
			Entry& entry = m_pEntries[index];
			entry.m_key = key;
			entry.m_nextFree = kNone;
			entry.m_renderBlended = 0;
			entry.m_listed = 0;
			entry.m_owed = 0;
			entry.m_span = 1;
			unsigned int slot = Hash(key) & m_bucketMask;
			while (m_pBuckets[slot] != kNone)
			{
				slot = (slot + 1) & m_bucketMask;
			}
			m_pBuckets[slot] = index;
			++m_live;
			return index;
		}

		void Rehash(unsigned int bucketCount)
		{
			delete[] m_pBuckets;
			m_pBuckets = new unsigned int[bucketCount];
			m_bucketMask = bucketCount - 1;
			for (unsigned int i = 0; i < bucketCount; ++i)
			{
				m_pBuckets[i] = kNone;
			}
			for (unsigned int index = 0; index < m_entryCount; ++index)
			{
				const void* const key = m_pEntries[index].m_key;
				if (key == 0)
				{
					continue;
				}
				unsigned int slot = Hash(key) & m_bucketMask;
				while (m_pBuckets[slot] != kNone)
				{
					slot = (slot + 1) & m_bucketMask;
				}
				m_pBuckets[slot] = index;
			}
		}

		// linear probing: the following run is shifted back over the hole
		void EraseBucket(const void* key)
		{
			unsigned int hole = Hash(key) & m_bucketMask;
			while (m_pEntries[m_pBuckets[hole]].m_key != key)
			{
				hole = (hole + 1) & m_bucketMask;
			}
			for (unsigned int slot = (hole + 1) & m_bucketMask; m_pBuckets[slot] != kNone; slot = (slot + 1) & m_bucketMask)
			{
				const unsigned int home = Hash(m_pEntries[m_pBuckets[slot]].m_key) & m_bucketMask;
				// the entry may move to the hole if its home is not in (hole, slot]
				const bool between = hole <= slot ? (hole < home && home <= slot) : (hole < home || home <= slot);
				if (!between)
				{
					m_pBuckets[hole] = m_pBuckets[slot];
					hole = slot;
				}
			}
			m_pBuckets[hole] = kNone;
		}

		Entry* m_pEntries;
		unsigned int m_entryCount;
		unsigned int m_entryCapacity;
		unsigned int m_freeHead;
		unsigned int* m_pBuckets;
		unsigned int m_bucketMask;
		unsigned int m_live;
		unsigned int m_tick;
		Array<Ref> m_moved;
		Array<Ref> m_blended;
		Array<Ref> m_blendedNext;
		Array<Ref> m_owed;
	};
}
