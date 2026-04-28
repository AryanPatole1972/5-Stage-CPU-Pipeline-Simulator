/*
 * instruction.h — Decoded-instruction representation and the decoder.
 */

#ifndef INSTRUCTION_H
#define INSTRUCTION_H

#include "common.h"
#include <string>

/* A fully-decoded RISC-V instruction with control signals. */
struct DecodedInstruction {
    uint32_t  raw;            // original 32-bit encoding
    Opcode    opcode;
    uint8_t   rd, rs1, rs2;
    uint8_t   funct3, funct7;
    int32_t   imm;            // sign-extended immediate
    InstrType type;
    ALUOp     aluOp;

    /* Control signals */
    bool regWrite;
    bool memRead;
    bool memWrite;
    bool branch;
    bool jump;
    bool aluSrc;              // false → reg, true → imm
    bool memToReg;            // false → ALU result, true → mem data
    bool halt;

    uint32_t    pc;
    std::string disassembly;

    DecodedInstruction();
    void clear();
};

/* Decode a raw 32-bit RISC-V instruction at the given PC. */
DecodedInstruction decode(uint32_t raw, uint32_t pc);

/* Pretty-print a register index ("x0" .. "x31"). */
std::string regName(uint8_t reg);

#endif // INSTRUCTION_H
