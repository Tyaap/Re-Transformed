// Not in the original game: see SlRayTracedShine.h.
#include "SlRayTracedShine.h"
#include <algorithm>

namespace
{
	enum { kTemps = 32, kConstants = 224, kTarget = 3 };
	const DWORD kAll = 0xE4;    // the swizzle .xyzw
	const DWORD kXyz = D3DSP_WRITEMASK_0 | D3DSP_WRITEMASK_1 | D3DSP_WRITEMASK_2;
	const DWORD kXyzw = kXyz | D3DSP_WRITEMASK_3;

	DWORD GetType(DWORD token)
	{
		return (token & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT | (token & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2;
	}

	unsigned int GetNumber(DWORD token)
	{
		return token & D3DSP_REGNUM_MASK;
	}

	DWORD Register(DWORD type, unsigned int number)
	{
		return 0x80000000 | ((type << D3DSP_REGTYPE_SHIFT) & D3DSP_REGTYPE_MASK) | ((type << D3DSP_REGTYPE_SHIFT2) & D3DSP_REGTYPE_MASK2) | number;
	}

	DWORD To(unsigned int temp, DWORD mask)
	{
		return Register(D3DSPR_TEMP, temp) | mask;
	}

	DWORD ToTarget(DWORD mask)
	{
		return Register(D3DSPR_COLOROUT, kTarget) | mask;
	}

	DWORD From(DWORD type, unsigned int number, DWORD swizzle = kAll)
	{
		return Register(type, number) | swizzle << D3DSP_SWIZZLE_SHIFT;
	}

	DWORD FromTemp(unsigned int temp, DWORD swizzle = kAll)
	{
		return From(D3DSPR_TEMP, temp, swizzle);
	}

	DWORD One(unsigned int part)  // the swizzle that takes one part for all four
	{
		return part * 0x55;
	}

	// which part of the source goes into that part of what is written
	unsigned int Part(DWORD source, unsigned int part)
	{
		return (source >> (D3DSP_SWIZZLE_SHIFT + part * 2)) & 3;
	}

	class Changer
	{
	public:
		explicit Changer(std::vector<DWORD>& out) : m_out(out), m_used(), m_shares()
		{
		}

		bool Change(const DWORD* code)
		{
			if (code[0] != D3DPS_VERSION(3, 0) || !Look(code))
			{
				return false;
			}
			// (its own constants, which the game never sets)
			const float values[3][4] = { { 4095.0f, 255.0f, 0.5f, 1.0f }, { 65536.0f, 256.0f, 1.0f, 0.0f }, { 512.0f, 2047.0f, 4096.0f, 1e-6f } };
			m_out.push_back(code[0]);
			size_t at = 1;
			for (; (code[at] & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT; at += 1 + GetLength(code[at]))
			{
				m_out.insert(m_out.end(), code + at, code + at + 1 + GetLength(code[at]));
			}
			for (unsigned int i = 0; i < 3; ++i)
			{
				const DWORD* const words = reinterpret_cast<const DWORD*>(values[i]);
				Write(D3DSIO_DEF, { Register(D3DSPR_CONST, kOwn + i) | kXyzw, words[0], words[1], words[2], words[3] });
			}
			for (; code[at] != D3DSIO_END; at += 1 + GetLength(code[at]))
			{
				if (!Follow(code + at))
				{
					return false;
				}
			}
			if (!m_found)
			{
				return false;
			}
			WriteTarget();
			m_out.push_back(D3DSIO_END);
			return !m_short;
		}

	private:
		// for each part of a register: whether the cube map's colour is in it, and if so, that the register's share has how much of it
		enum { kFree, kKnown, kMixed };
		enum { kOwn = kConstants - 3 };

		static unsigned int GetLength(DWORD token)
		{
			return (token & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT ? (token & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT :
				(token & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
		}

		// (Direct3D 9 itself, unlike DXVK, takes no instruction that reads two different constants: all but one go by way of a register)
		void Write(DWORD opcode, std::initializer_list<DWORD> given)
		{
			std::vector<DWORD> words(given);
			unsigned int moved = 0;
			for (size_t i = 2; opcode != D3DSIO_DEF && i < words.size(); ++i)
			{
				bool other = false;
				for (size_t j = 1; j < i; ++j)
				{
					other = other || (GetType(words[i]) == D3DSPR_CONST && GetType(words[j]) == D3DSPR_CONST && GetNumber(words[i]) != GetNumber(words[j]));
				}
				if (!other)
				{
					continue;
				}
				int& spare = m_spare[moved++ % 2];
				spare = spare < 0 ? Take() : spare;
				const DWORD move[] = { D3DSIO_MOV | 2 << D3DSI_INSTLENGTH_SHIFT, To(spare, kXyzw), From(D3DSPR_CONST, GetNumber(words[i])) };
				m_out.insert(m_out.end(), move, move + 3);
				words[i] = FromTemp(spare, 0) | (words[i] & (D3DSP_SWIZZLE_MASK | D3DSP_SRCMOD_MASK));
			}
			m_out.push_back(opcode | static_cast<DWORD>(words.size()) << D3DSI_INSTLENGTH_SHIFT);
			m_out.insert(m_out.end(), words.begin(), words.end());
		}

		int Take()
		{
			for (int i = 0; i < kTemps; ++i)
			{
				if (!m_used[i])
				{
					m_used[i] = true;
					return i;
				}
			}
			m_short = true;
			return 0;
		}

		// what it has: its cube map, what it writes, where it takes the distance to the eye from
		bool Look(const DWORD* code)
		{
			unsigned int cubes = 0;
			DWORD targets = 0;
			bool eye = false;
			for (size_t at = 1; code[at] != D3DSIO_END; at += 1 + GetLength(code[at]))
			{
				const DWORD* const words = code + at;
				const DWORD opcode = words[0] & D3DSI_OPCODE_MASK;
				const unsigned int length = GetLength(words[0]);
				if (opcode == D3DSIO_COMMENT)
				{
					continue;
				}
				if (opcode == D3DSIO_DCL)
				{
					if (GetType(words[2]) == D3DSPR_SAMPLER && (words[1] & D3DSP_TEXTURETYPE_MASK) == D3DSTT_CUBE)
					{
						m_cube = GetNumber(words[2]);
						++cubes;
					}
					continue;
				}
				for (unsigned int i = 1; opcode != D3DSIO_DEF && i <= length; ++i)
				{
					m_used[GetNumber(words[i]) % kTemps] |= GetType(words[i]) == D3DSPR_TEMP;
				}
				if (((opcode >= D3DSIO_CALL && opcode <= D3DSIO_LABEL) && opcode != D3DSIO_DCL) || (opcode >= D3DSIO_REP && opcode <= D3DSIO_BREAKC) || (words[0] & D3DSHADER_INSTRUCTION_PREDICATED) != 0 ||
					(GetType(words[1]) == D3DSPR_CONST && GetNumber(words[1]) >= kOwn))
				{
					return false;
				}
				if (GetType(words[1]) == D3DSPR_COLOROUT)
				{
					targets |= 1 << GetNumber(words[1]);
				}
				// the way to the eye: the camera's place less the surface's
				if (opcode == D3DSIO_ADD && !eye && GetType(words[2]) == D3DSPR_CONST && GetType(words[3]) == D3DSPR_INPUT && (words[3] & D3DSP_SRCMOD_MASK) == D3DSPSM_NEG)
				{
					m_eye = GetNumber(words[2]);
					m_place = GetNumber(words[3]);
					eye = true;
				}
			}
			return cubes == 1 && targets == 7 && eye;
		}

		// how the cube map's colour is in what an instruction reads for that part
		unsigned int GetState(DWORD source, unsigned int part) const
		{
			return GetType(source) == D3DSPR_TEMP ? m_states[GetNumber(source)][Part(source, part)] : static_cast<unsigned int>(kFree);
		}

		unsigned int GetShare(unsigned int temp)
		{
			if (!m_hasShare[temp])
			{
				m_shares[temp] = Take();
				m_hasShare[temp] = true;
			}
			return m_shares[temp];
		}

		// a source's share: as it is read, or nothing
		DWORD Share(DWORD source, bool known)
		{
			return known ? (source & ~D3DSP_REGNUM_MASK) | GetShare(GetNumber(source)) : From(D3DSPR_CONST, kOwn + 1, One(3));
		}

		static bool IsPlain(DWORD source)
		{
			return (source & D3DSP_SRCMOD_MASK) == D3DSPSM_NONE || (source & D3DSP_SRCMOD_MASK) == D3DSPSM_NEG;
		}

		// the instruction, and before it what it does to the shares
		bool Follow(const DWORD* words)
		{
			const DWORD opcode = words[0] & D3DSI_OPCODE_MASK;
			const unsigned int length = GetLength(words[0]);
			const auto copy = [&]() { m_out.insert(m_out.end(), words, words + 1 + length); };
			if (opcode == D3DSIO_COMMENT || opcode == D3DSIO_DCL || opcode == D3DSIO_DEF || opcode == D3DSIO_TEXKILL || length < 2)
			{
				copy();
				return true;
			}
			const DWORD to = words[1];
			const unsigned int temp = GetNumber(to);
			if ((opcode == D3DSIO_TEX || opcode == D3DSIO_TEXLDL) && GetType(words[3]) == D3DSPR_SAMPLER && GetNumber(words[3]) == m_cube)
			{
				if (m_way >= 0 || GetType(to) != D3DSPR_TEMP)
				{
					return false;
				}
				m_way = Take();
				m_colour = Take();
				Write(D3DSIO_MOV, { To(m_way, kXyz), words[2] });
				copy();
				Write(D3DSIO_MOV, { To(m_colour, kXyz), FromTemp(temp) });
				Write(D3DSIO_MOV, { To(GetShare(temp), kXyz), From(D3DSPR_CONST, kOwn, One(3)) });
				for (unsigned int part = 0; part < 4; ++part)
				{
					m_states[temp][part] = part < 3 ? kKnown : kMixed;
				}
				return true;
			}

			// parts read the same way
			unsigned int states[4] = { };
			std::vector<unsigned int> ways;  // of the sources, two bits each
			const bool byPart = opcode == D3DSIO_MOV || opcode == D3DSIO_ADD || opcode == D3DSIO_MUL || opcode == D3DSIO_MAD || opcode == D3DSIO_LRP || opcode == D3DSIO_CMP || opcode == D3DSIO_MIN ||
				opcode == D3DSIO_MAX || opcode == D3DSIO_FRC;
			DWORD masks[4] = { };
			for (unsigned int part = 0; part < 4; ++part)
			{
				if ((to & (D3DSP_WRITEMASK_0 << part)) == 0)
				{
					continue;
				}
				unsigned int way = 0;
				for (unsigned int i = 2; i <= length && i < 5; ++i)
				{
					unsigned int state = byPart ? GetState(words[i], part) : 0;
					for (unsigned int any = 0; any < 4 && !byPart; ++any)
					{
						// (three numbers are all that most of the others take)
						const bool read = opcode == D3DSIO_DP4 || opcode == D3DSIO_TEXLDL || (words[0] & D3DSI_TEXLD_PROJECT) != 0 || any < (opcode == D3DSIO_DP2ADD ? 2u : 3u);
						state = read && GetState(words[i], any) != kFree ? kMixed : state;
					}
					way |= (state == kKnown && !IsPlain(words[i]) ? kMixed : state) << (i - 2) * 2;
				}
				const unsigned int a = way & 3;
				const unsigned int b = (way >> 2) & 3;
				const unsigned int c = (way >> 4) & 3;
				const bool mixed = a == kMixed || b == kMixed || c == kMixed;
				const bool straight = opcode == D3DSIO_MOV || opcode == D3DSIO_ADD || ((opcode == D3DSIO_MUL || opcode == D3DSIO_MAD) && (a == kFree || b == kFree)) ||
					((opcode == D3DSIO_LRP || opcode == D3DSIO_CMP) && a == kFree);
				states[part] = way == 0 ? kFree : !mixed && straight ? kKnown : kMixed;
				if (GetType(to) == D3DSPR_COLOROUT)
				{
					// the picture of what shines: as it is, times 1 / (0.5 + it)
					if (temp == 0 && part < 3 && opcode == D3DSIO_MUL && ((a == kKnown && b == kMixed) || (a == kMixed && b == kKnown)))
					{
						m_found = true;
						if (m_share < 0)
						{
							m_share = Take();
						}
						Write(D3DSIO_MOV, { To(m_share, D3DSP_WRITEMASK_0 << part), Share(words[a == kKnown ? 2 : 3], true) });
					}
					else if (temp == 0 && way != 0)
					{
						return false;
					}
					continue;  // (a little of it may be in the colour that is lit, too: that stays)
				}
				if (states[part] == kKnown)
				{
					const size_t known = std::find(ways.begin(), ways.end(), way) - ways.begin();
					if (known == ways.size())
					{
						ways.push_back(way);
					}
					masks[known] |= D3DSP_WRITEMASK_0 << part;
				}
			}
			if (GetType(to) != D3DSPR_TEMP)
			{
				copy();
				return true;
			}
			for (size_t i = 0; i < ways.size(); ++i)
			{
				const DWORD share = To(GetShare(temp), masks[i]);
				const bool a = (ways[i] & 3) != 0;
				const bool b = ((ways[i] >> 2) & 3) != 0;
				const bool c = ((ways[i] >> 4) & 3) != 0;
				if (ways.size() > 1 && ((a && GetNumber(words[2]) == temp) || (b && GetNumber(words[3]) == temp) || (c && GetNumber(words[4]) == temp)))
				{
					return false;  // (one would read what the other wrote)
				}
				switch (opcode)
				{
				case D3DSIO_MOV:
					Write(D3DSIO_MOV, { share, Share(words[2], a) });
					break;
				case D3DSIO_ADD:
					Write(D3DSIO_ADD, { share, Share(words[2], a), Share(words[3], b) });
					break;
				case D3DSIO_MUL:
					Write(D3DSIO_MUL, { share, a ? Share(words[2], true) : words[2], b ? Share(words[3], true) : words[3] });
					break;
				case D3DSIO_MAD:
					if (!a && !b)
					{
						Write(D3DSIO_MOV, { share, Share(words[4], true) });
					}
					else
					{
						Write(D3DSIO_MAD, { share, a ? Share(words[2], true) : words[2], b ? Share(words[3], true) : words[3], Share(words[4], c) });
					}
					break;
				default:
					Write(opcode, { share, words[2], Share(words[3], b), Share(words[4], c) });
					break;
				}
			}
			for (unsigned int part = 0; part < 4; ++part)
			{
				if ((to & (D3DSP_WRITEMASK_0 << part)) != 0)
				{
					m_states[temp][part] = states[part];
				}
			}
			copy();
			return !m_short;
		}

		void WriteTarget()
		{
			const DWORD x = D3DSP_WRITEMASK_0;
			const DWORD y = D3DSP_WRITEMASK_1;
			const DWORD w = D3DSP_WRITEMASK_3;
			const DWORD yx = 1 | 0 << 2 | 2 << 4 | 3 << 6;
			const unsigned int other = Take();
			const auto constant = [](unsigned int number, unsigned int part) { return From(D3DSPR_CONST, kOwn + number, One(part)); };
			const auto minus = [](DWORD source) { return source | D3DSPSM_NEG; };
			// numbers from 0 to 1 in a register, made whole numbers to that many
			const auto makeWhole = [&](unsigned int temp, DWORD mask, DWORD most)
			{
				Write(D3DSIO_MAD, { To(temp, mask), FromTemp(temp), most, constant(0, 2) });
				Write(D3DSIO_FRC, { To(other, mask), FromTemp(temp) });
				Write(D3DSIO_ADD, { To(temp, mask), FromTemp(temp), minus(FromTemp(other)) });
			};
			// the way, folded onto a square
			Write(D3DSIO_DP3, { To(other, w), FromTemp(m_way) | D3DSPSM_ABS, constant(0, 3) });
			Write(D3DSIO_RCP, { To(other, w), FromTemp(other, One(3)) });
			Write(D3DSIO_MUL, { To(m_way, kXyz), FromTemp(m_way), FromTemp(other, One(3)) });
			Write(D3DSIO_ADD, { To(other, x | y), constant(0, 3), FromTemp(m_way, yx) | D3DSPSM_ABSNEG });
			Write(D3DSIO_CMP, { To(other, x | y), FromTemp(m_way), FromTemp(other), minus(FromTemp(other)) });
			Write(D3DSIO_CMP, { To(m_way, x | y), FromTemp(m_way, One(2)), FromTemp(m_way), FromTemp(other) });
			Write(D3DSIO_MAD, { To(m_way, x | y), FromTemp(m_way), constant(0, 2), constant(0, 2) });
			makeWhole(m_way, x | y, constant(0, 0));
			Write(D3DSIO_MAD, { ToTarget(x), FromTemp(m_way, One(0)), constant(2, 2), FromTemp(m_way, One(1)) });
			// how much: the most of the three colours, and the three over that
			Write(D3DSIO_MAX, { To(m_share, w), FromTemp(m_share, One(0)), FromTemp(m_share, One(1)) });
			Write(D3DSIO_MAX, { To(m_share, w), FromTemp(m_share, One(3)), FromTemp(m_share, One(2)) });
			Write(D3DSIO_MAX, { To(m_share, w), FromTemp(m_share, One(3)), constant(2, 3) });
			Write(D3DSIO_RCP, { To(other, w), FromTemp(m_share, One(3)) });
			Write(D3DSIO_MUL, { To(m_share, kXyz) | D3DSPDM_SATURATE, FromTemp(m_share), FromTemp(other, One(3)) });
			makeWhole(m_share, kXyz, constant(0, 1));
			Write(D3DSIO_DP3, { ToTarget(y), FromTemp(m_share), From(D3DSPR_CONST, kOwn + 1) });
			Write(D3DSIO_MUL, { To(m_share, w), FromTemp(m_share, One(3)), constant(2, 0) });
			Write(D3DSIO_MIN, { To(m_share, w), FromTemp(m_share, One(3)), constant(2, 1) });
			Write(D3DSIO_FRC, { To(other, w), FromTemp(m_share, One(3)) });
			Write(D3DSIO_ADD, { To(m_share, w), FromTemp(m_share, One(3)), minus(FromTemp(other, One(3))) });
			// 1 / (1 + distance), by 1 / distance
			Write(D3DSIO_ADD, { To(other, kXyz), From(D3DSPR_CONST, m_eye), minus(From(D3DSPR_INPUT, m_place)) });
			Write(D3DSIO_DP3, { To(other, x), FromTemp(other), FromTemp(other) });
			Write(D3DSIO_RSQ, { To(other, x), FromTemp(other, One(0)) });
			Write(D3DSIO_ADD, { To(other, y), FromTemp(other, One(0)), constant(0, 3) });
			Write(D3DSIO_RCP, { To(other, y), FromTemp(other, One(1)) });
			Write(D3DSIO_MAD, { ToTarget(w), FromTemp(other, One(0)), FromTemp(other, One(1)), FromTemp(m_share, One(3)) });
			// the colour
			Write(D3DSIO_MOV, { To(m_colour, kXyz) | D3DSPDM_SATURATE, FromTemp(m_colour) });
			makeWhole(m_colour, kXyz, constant(0, 1));
			Write(D3DSIO_DP3, { ToTarget(D3DSP_WRITEMASK_2), FromTemp(m_colour), From(D3DSPR_CONST, kOwn + 1) });
		}

		std::vector<DWORD>& m_out;
		bool m_used[kTemps];
		unsigned int m_shares[kTemps];
		bool m_hasShare[kTemps] = { };
		unsigned int m_states[kTemps][4] = { };
		unsigned int m_cube = 0;   // the sampler
		unsigned int m_eye = 0;    // the constant with the camera's place, and the input with the surface's
		unsigned int m_place = 0;
		int m_way = -1;            // the registers kept to the end
		int m_colour = -1;
		int m_share = -1;
		int m_spare[2] = { -1, -1 };  // for constants
		bool m_found = false;
		bool m_short = false;      // of registers
	};
}

bool SlRayTracedShine_Change(const DWORD* code, std::vector<DWORD>& changed)
{
	changed.clear();
	return Changer(changed).Change(code);
}
