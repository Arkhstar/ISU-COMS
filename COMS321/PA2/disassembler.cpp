#include<iostream>
#include<fstream>
#include<string>
#include<unordered_set>
#include<cstdint>

/*
	Instruction struct that stores all potential fields of a LEGv8 assembly instruction independently.
*/
struct instr {
	uint16_t op_11;
	uint16_t op_10;
	uint8_t op_8;
	uint8_t op_6;
	uint8_t rm;
	uint8_t rn;
	uint8_t rt_d;
	uint8_t shamt;
	uint16_t alu_imm;
	int16_t dt_add;
	uint8_t op;
	int32_t br_add;
	int32_t cond_br_add;
	uint16_t mov_imm;
};

// Macros for converting instructions to strings
#define register(x) ( std::string(x == 28 ? "SP" : (x == 29 ? "FP" : (x == 30 ? "LR" : (x == 31 ? "XZR" : ("X" + std::to_string(x)))))) )
#define RType(i) ( register(i.rt_d) + ", " + register(i.rn) + ", " + register(i.rm) )
#define DType(i) ( register(i.rt_d) + ", [" + register(i.rn) + ", #" + std::to_string(i.dt_add) + ']' )
#define IType(i) ( register(i.rt_d) + ", " + register(i.rn) + ", #" + std::to_string(i.alu_imm) )
#define CBType(i, label) ( register(i.rt_d) + ", " + label )
#define BCond(i) ( std::string(i.rt_d == 0 ? "EQ" : (i.rt_d == 1 ? "NE" : (i.rt_d == 2 ? "HS" : (i.rt_d == 3 ? "LO" : (i.rt_d == 4 ? "MI" : (i.rt_d == 5 ? "PL" : (i.rt_d == 6 ? "VS" : (i.rt_d == 7 ? "VC" : (i.rt_d == 8 ? "HI" : (i.rt_d == 9 ? "LS" : (i.rt_d == 10 ? "GE" : (i.rt_d == 11 ? "LT" : (i.rt_d == 12 ? "GT" : (i.rt_d == 13 ? "LE" : "")))))))))))))) )
#define LSX(i) ( register(i.rt_d) + ", " + register(i.rn) + ", #" + std::to_string(i.shamt) )

const uint32_t* readFile(char*, uint64_t&);
const instr* parseBinary(uint32_t const*, const uint64_t&);
const std::string decodeInstruction(const instr, const int&, int**);
const std::string* toAssembly(instr const*, const uint64_t&);
const void print(std::string const*, const uint64_t&);
const inline int32_t signExtend(uint32_t, int);

int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cout << "Please provide a file path." << std::endl;
		return -1;
	}

	uint64_t length;
	uint32_t const* bprgm = readFile(argv[1], length);
	if (bprgm == nullptr) {
		std::cout << "File could not be read." << std::endl;
		return -1;
	}

	instr const* prgm = parseBinary(bprgm, length);
	delete[] bprgm;

	std::string const* aprgm = toAssembly(prgm, length);
	delete[] prgm;

	print(aprgm, length);
	delete[] aprgm;

	return 0;
}

/*
	Reads a binary file at the location given by path.

	-- Parameters --
		- char* path:
			The file path.
		- uint64_t length:
			Output value. The length of the returned pointer array.

	-- Returns --
		- uint32_t*:
			Pointer array of binary instructions.
*/
const uint32_t* readFile(char* path, uint64_t& length) {
	std::ifstream ifs (path, std::ifstream::binary);
	if (ifs) {
		ifs.seekg(0, ifs.end);
		int len = ifs.tellg(); // get the length of the file
		ifs.seekg(0, ifs.beg);
		uint8_t* bytes = new uint8_t[len];
		ifs.read(reinterpret_cast<char*>(bytes), len); // read expects char array, not byte array
		ifs.close();
		length = len / 4;
		uint32_t* instr = new uint32_t[length];
		// combine bytes into instructions
		for (int i = 0; i < length; ++i) {
			instr[i] = (bytes[i * 4] << 24) | (bytes[i * 4 + 1] << 16) | (bytes[i * 4 + 2] << 8) | bytes[i * 4 + 3];
		}
		delete[] bytes;
		return instr;
	}
	return nullptr;
}

/*
	Parses binary instructions for their fields.

	-- Parameters --
		- uint32_t* bprogram:
			The program as an array of binary instructions.
		- uint64_t length:
			The length of the bprogram array.

	-- Returns --
		- instr*:
			Pointer array of instruction structs.
*/
const instr* parseBinary(uint32_t const* bprogram, const uint64_t& length) {
	instr* program = new instr[length];
	for (int i = 0; i < length; ++i) {
		// determine all of the potential fields for this binary instruction
		uint32_t binstr = bprogram[i];
		instr instruction = {
			(binstr & 0xFFE00000) >> 21,
			(binstr & 0xFFC00000) >> 22,
			(binstr & 0xFF000000) >> 24,
			(binstr & 0xFC000000) >> 26,
			(binstr & 0x001F0000) >> 16,
			(binstr & 0x000003E0) >> 5,
			(binstr & 0x0000001F),
			(binstr & 0x0000FC00) >> 10,
			(binstr & 0x003FFC00) >> 10,
			signExtend((binstr & 0x001FF000) >> 12, 9),
			(binstr & 0x00000C00) >> 10,
			signExtend((binstr & 0x03FFFFFF), 26),
			signExtend((binstr & 0x00FFFFE0) >> 5, 19),
			(binstr & 0x001FFFE0) >> 5,
		};
		program[i] = instruction;
	}
	return program;
}

/*
	Converts an instruction struct into its LEGv8 assembly instruction based off of its opcode.

	-- Parameters --
		- instr i:
			The instruction to decode.
		- int pos:
			The position of this instruction in the program. Used to place labels.
		- int** label:
			Output value. The identifier for the label referenced in the instruction, if one exists.

	-- Returns --
		- string:
			The LEGv8 instruction as a string.
*/
const std::string decodeInstruction(const instr i, const int& pos, int** label) {
	switch (i.op_6) {
	case 0b000101:
		*label = new int(pos + i.br_add);
		return "B label_" + std::to_string(**label);
	case 0b100101:
		*label = new int(pos + i.br_add);
		return "BL label_" + std::to_string(**label);
	}
	switch (i.op_8) {
	case 0b01010100:
		*label = new int(pos + i.cond_br_add);
		return "B." + BCond(i) + " label_" + std::to_string(**label);
	case 0b10110100:
		*label = new int(pos + i.cond_br_add);
		return "CBZ " + CBType(i, "label_" + std::to_string(**label));
	case 0b10110101:
		*label = new int(pos + i.cond_br_add);
		return "CBNZ " + CBType(i, "label_" + std::to_string(**label));
	}
	switch (i.op_10) {
	case 0b1001000100:
		return "ADDI " + IType(i);
	case 0b1001001000:
		return "ANDI " + IType(i);
	case 0b1011001000:
		return "ORRI " + IType(i);
	case 0b1101000100:
		return "SUBI " + IType(i);
	case 0b1101001000:
		return "EORI " + IType(i);
	case 0b1111000100:
		return "SUBIS " + IType(i);
	}
	switch (i.op_11) {
	case 0b10001010000:
		return "AND " + RType(i);
	case 0b10001011000:
		return "ADD " + RType(i);
	case 0b10011011000:
		return "MUL " + RType(i);
	case 0b10101010000:
		return "ORR " + RType(i);
	case 0b11001010000:
		return "EOR " + RType(i);
	case 0b11001011000:
		return "SUB " + RType(i);
	case 0b11010011010:
		return "LSR " + LSX(i);
	case 0b11010011011:
		return "LSL " + LSX(i);
	case 0b11010110000:
		return "BR " + register(i.rn);
	case 0b11101011000:
		return "SUBS " + RType(i);
	case 0b11111000000:
		return "STUR " + DType(i);
	case 0b11111000010:
		return "LDUR " + DType(i);
	case 0b11111111101:
		return "PRNT " + register(i.rt_d);
	case 0b11111111100:
		return "PRNL";
	case 0b11111111110:
		return "DUMP";
	case 0b11111111111:
		return "HALT";
	}
	return "NOP"; // default to something if an invalid opcode is provided
}

/*
	Converts the set of instructions into a LEGv8 assmebly program. This includes placing labels.

	-- Parameters --
		- instr* program:
			The set of instructions for the program.
		- size_t length:
			The length of the program array.

	-- Returns --
		- string*:
			Pointer array of string LEGv8 instructions.
*/
const std::string* toAssembly(instr const* program, const size_t& length) {
	std::string* assembly = new std::string[length];
	std::unordered_set<int> labels;
	for (int i = 0; i < length; ++i) {
		int* label = nullptr;
		assembly[i] = decodeInstruction(program[i], i, &label);
		if (label != nullptr) {
			labels.insert(*label);
			delete label;
		}
	}
	// place labels
	for (int l : labels) {
		assembly[l] = "label_" + std::to_string(l) + ":\n" + assembly[l];
	}
	return assembly;
}

/*
	Outputs an array of strings to the terminal.

	-- Parameters --
		- string* strings:
			Array of strings to output.
		- uint64_t length:
			The length of the string array.
*/
const void print(std::string const* strings, const uint64_t& length) {
	for (int i = 0; i < length; ++i) {
		std::cout << strings[i] << std::endl;
	}
}

/*
	Sign extends an integer value to the length of its field.

	-- Parameters --
		- uint32_t value:
			The integer value to sign extend.
		- int bits:
			The number of bits in the field.

	-- Returns --
		- int32_t:
			The sign extended integer value.
*/
const inline int32_t signExtend(uint32_t value, int bits) {
	uint32_t mask = 1U << (bits - 1);
	return (value ^ mask) - mask;
}
