#include "SlMotionProgram.h"
#include <string.h>

// Not in the original game. The instructions a vertex program's position comes from are kept and the rest dropped, then
// they are written twice: once with this frame's constants and once with the previous frame's. The first copy is the
// game's own arithmetic, so its depth is the depth the scene was drawn with and can be compared for equality.

namespace
{
	enum
	{
		kOp_Mov = 1, kOp_Add = 2, kOp_Sub = 3, kOp_Mad = 4, kOp_Mul = 5, kOp_Dp3 = 8, kOp_Min = 10, kOp_Max = 11, kOp_Slt = 12,
		kOp_Sge = 13, kOp_Lrp = 18, kOp_Frc = 19, kOp_M4x4 = 20, kOp_M3x2 = 24, kOp_Call = 25, kOp_Ret = 28, kOp_Label = 30,
		kOp_Dcl = 31, kOp_Crs = 33, kOp_Abs = 35, kOp_Nrm = 36, kOp_Rep = 38, kOp_BreakC = 45, kOp_DefB = 47, kOp_DefI = 48,
		kOp_Def = 81, kOp_SetP = 94, kOp_TexLdl = 95, kOp_BreakP = 96, kOp_Comment = 0xFFFE, kOp_End = 0xFFFF
	};
	enum { kReg_Temp = 0, kReg_Input = 1, kReg_Const = 2, kReg_Output = 6 };
	enum { kUsage_Position = 0, kUsage_TexCoord = 5 };

	unsigned int RegisterType(unsigned long token)
	{
		return (token >> 28 & 7) | (token >> 8 & 0x18);
	}

	unsigned int RegisterNumber(unsigned long token)
	{
		return token & 0x7FF;
	}

	struct Instruction
	{
		const unsigned long* m_pTokens;
		unsigned int m_length;
		unsigned int m_op;
	};

	// the components of a source read for the components written
	unsigned int SourceMask(unsigned int op, unsigned int written, unsigned long source)
	{
		unsigned int read = 0xF;
		switch (op)
		{
		case kOp_Mov: case kOp_Add: case kOp_Sub: case kOp_Mad: case kOp_Mul: case kOp_Min: case kOp_Max: case kOp_Slt: case kOp_Sge:
		case kOp_Lrp: case kOp_Frc: case kOp_Abs:
			read = written;
			break;
		case kOp_Dp3: case kOp_Nrm: case kOp_Crs:
			read = 7;
			break;
		}
		unsigned int mask = 0;
		for (unsigned int i = 0; i < 4; ++i)
		{
			if ((read >> i & 1) != 0)
			{
				mask |= 1u << (source >> (16 + i * 2) & 3);
			}
		}
		return mask;
	}

	// the program's constant table: whether a constant holds a matrix the game has multiplied out for one object
	bool HasObjectMatrix(const unsigned long* comment, unsigned int length, unsigned int constant)
	{
		if (length < 8 || comment[0] != 0x42415443)  // "CTAB"
		{
			return false;
		}
		const char* const base = reinterpret_cast<const char*>(comment + 1);
		const unsigned int size = (length - 1) * 4;
		const unsigned long count = comment[4];
		const unsigned long offset = comment[5];
		for (unsigned long i = 0; i < count && offset + (i + 1) * 20 <= size; ++i)
		{
			unsigned long name;
			unsigned short set;
			unsigned short first;
			unsigned short registers;
			const char* const entry = base + offset + i * 20;
			memcpy(&name, entry, 4);
			memcpy(&set, entry + 4, 2);
			memcpy(&first, entry + 6, 2);
			memcpy(&registers, entry + 8, 2);
			if (set == 2 && constant >= first && constant < static_cast<unsigned int>(first) + registers && name < size)
			{
				return strstr(base + name, "orldView") != 0;  // (worldViewProj, g_worldView...)
			}
		}
		return false;
	}
}

bool SlMotionProgram::Build(const unsigned long* code, bool previousPosition)
{
	m_code.clear();
	m_animated = false;
	m_pError = 0;
	if (code == 0 || code[0] != 0xFFFE0300)
	{
		m_pError = "not vs_3_0";
		return false;
	}
	std::vector<Instruction> body;
	std::vector<unsigned long> declarations;
	const unsigned long* table = 0;
	unsigned int tableLength = 0;
	unsigned int position = ~0u;
	unsigned int positionInput = ~0u;
	unsigned int inputs = 0;
	unsigned int temps = 0;
	bool defined[256] = {};
	for (const unsigned long* at = code + 1; (*at & 0xFFFF) != kOp_End;)
	{
		const unsigned int op = *at & 0xFFFF;
		if (op == kOp_Comment)
		{
			const unsigned int length = *at >> 16 & 0x7FFF;
			if (table == 0)
			{
				table = at + 1;
				tableLength = length;
			}
			at += length + 1;
			continue;
		}
		const unsigned int length = *at >> 24 & 0xF;
		if (op == kOp_Dcl)
		{
			const unsigned int usage = at[1] & 0xF;
			const unsigned int index = at[1] >> 16 & 0xF;
			const unsigned int number = RegisterNumber(at[2]);
			if (RegisterType(at[2]) == kReg_Input)
			{
				declarations.insert(declarations.end(), at, at + length + 1);
				inputs |= 1u << number;
				if (usage == kUsage_Position && index == 0)
				{
					positionInput = number;
				}
			}
			else if (RegisterType(at[2]) == kReg_Output && usage == kUsage_Position && index == 0)
			{
				position = number;
			}
		}
		else if (op == kOp_Def)
		{
			declarations.insert(declarations.end(), at, at + length + 1);
			if (RegisterNumber(at[1]) < 256)
			{
				defined[RegisterNumber(at[1])] = true;
			}
		}
		else if (op == kOp_DefB || op == kOp_DefI)
		{
			declarations.insert(declarations.end(), at, at + length + 1);
		}
		else if (op != 0 && op != kOp_Ret)
		{
			if ((op >= kOp_Call && op <= kOp_Label) || (op >= kOp_Rep && op <= kOp_BreakC) || op == kOp_SetP || op == kOp_BreakP || (*at & 0x10000000) != 0)
			{
				m_pError = "flow control";
				return false;
			}
			const Instruction instruction = { at, length + 1, op };
			body.push_back(instruction);
			for (unsigned int i = 1; i <= length; ++i)
			{
				if ((at[i] & 0x2000) != 0)
				{
					m_pError = "relative addressing";
					return false;
				}
				if (RegisterType(at[i]) == kReg_Temp && RegisterNumber(at[i]) < 32)
				{
					temps |= 1u << RegisterNumber(at[i]);
				}
			}
		}
		at += length + 1;
	}
	unsigned int result = 0;
	while (result < 32 && (temps >> result & 1) != 0)
	{
		++result;
	}
	unsigned int previousInput = 0;
	while (previousInput < 16 && (inputs >> previousInput & 1) != 0)
	{
		++previousInput;
	}
	if (position == ~0u || result == 32 || (previousPosition && (positionInput == ~0u || previousInput == 16)))
	{
		m_pError = "no position or no free register";
		return false;
	}

	// from the end back: the components of the temporaries the position still needs
	unsigned char live[32] = {};
	unsigned int livePosition = 0xF;
	std::vector<Instruction> kept;
	for (size_t i = body.size(); i-- != 0;)
	{
		const Instruction& instruction = body[i];
		const unsigned long target = instruction.m_pTokens[1];
		const unsigned int type = RegisterType(target);
		const unsigned int number = RegisterNumber(target);
		unsigned int written = target >> 16 & 0xF;
		if (type == kReg_Temp)
		{
			const unsigned int all = written;
			written &= live[number];
			live[number] = static_cast<unsigned char>(live[number] & ~all);
		}
		else if (type == kReg_Output && number == position)
		{
			const unsigned int all = written;
			written &= livePosition;
			livePosition &= ~all;
		}
		else
		{
			written = 0;
		}
		if (written == 0)
		{
			continue;
		}
		if (instruction.m_op == kOp_TexLdl || (instruction.m_op >= kOp_M4x4 && instruction.m_op <= kOp_M3x2))
		{
			m_pError = "texture or matrix instruction";
			return false;
		}
		for (unsigned int s = 2; s < instruction.m_length; ++s)
		{
			const unsigned long source = instruction.m_pTokens[s];
			const unsigned int from = RegisterNumber(source);
			switch (RegisterType(source))
			{
			case kReg_Temp:
				live[from] = static_cast<unsigned char>(live[from] | SourceMask(instruction.m_op, written, source));
				break;
			case kReg_Input:
				break;
			case kReg_Const:
				if (from < 256 && defined[from])
				{
					break;
				}
				if (HasObjectMatrix(table, tableLength, from) || (from >= kFirstMoved && from > kLastMoved))
				{
					m_pError = "an object's own matrix";
					return false;
				}
				// (c128 to c130 the world, c138 to c141 the view and projection: the rest of the view's turn or time it)
				if ((from >= 131 && from <= 137) || from >= 142)
				{
					m_animated = true;
				}
				break;
			default:
				m_pError = "another kind of register";
				return false;
			}
		}
		kept.push_back(instruction);
	}

	m_code.push_back(0xFFFE0300);
	m_code.insert(m_code.end(), declarations.begin(), declarations.end());
	const unsigned long kDeclare = 0x02000000 | kOp_Dcl;
	const unsigned long kOutput = 0x80000000 | static_cast<unsigned long>(kReg_Output) << 28 | 0xF0000;
	const unsigned long outputs[] = {
		kDeclare, 0x80000000 | kUsage_Position, kOutput,
		kDeclare, 0x80000000 | kUsage_TexCoord, kOutput | 1,
		kDeclare, 0x80010000 | kUsage_TexCoord, kOutput | 2 };
	m_code.insert(m_code.end(), outputs, outputs + sizeof(outputs) / sizeof(outputs[0]));
	if (previousPosition)
	{
		m_code.push_back(kDeclare);
		m_code.push_back(0x80010000 | kUsage_Position);
		m_code.push_back(0x80000000 | static_cast<unsigned long>(kReg_Input) << 28 | 0xF0000 | previousInput);
	}
	const unsigned long kMove = 0x02000000 | kOp_Mov;
	const unsigned long from = 0x80E40000 | result;
	for (unsigned int copy = 0; copy < 2; ++copy)
	{
		for (size_t i = kept.size(); i-- != 0;)
		{
			const Instruction& instruction = kept[i];
			m_code.push_back(instruction.m_pTokens[0]);
			const unsigned long target = instruction.m_pTokens[1];
			// (an output can't be read, so the position is made in a temporary)
			m_code.push_back(RegisterType(target) == kReg_Output ? (target & 0x8FFFE000) | result : target);
			for (unsigned int s = 2; s < instruction.m_length; ++s)
			{
				unsigned long source = instruction.m_pTokens[s];
				const unsigned int number = RegisterNumber(source);
				if (copy == 1 && RegisterType(source) == kReg_Const && number >= kFirstMoved && number <= kLastMoved && !defined[number])
				{
					source += kMovedBy;
				}
				else if (copy == 1 && previousPosition && RegisterType(source) == kReg_Input && number == positionInput)
				{
					source = (source & ~0x7FFul) | previousInput;
				}
				m_code.push_back(source);
			}
		}
		if (copy == 0)
		{
			m_code.push_back(kMove);
			m_code.push_back(kOutput);
			m_code.push_back(from);
		}
		m_code.push_back(kMove);
		m_code.push_back(kOutput | (copy + 1));
		m_code.push_back(from);
	}
	m_code.push_back(kOp_End);
	return true;
}
