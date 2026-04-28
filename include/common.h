/*
 * common.h — Shared types, enums, and constants for the RISC-V pipeline simulator.
 *
 * Defines the fundamental building blocks: opcodes, ALU operations,
 * instruction formats, forwarding sources, and branch-predictor states.
 */

#ifndef COMMON_H
#define COMMON_H

#include <cstdint>
#include <string>

/* ---------- Architecture constants ---------- */
constexpr int NUM_REGISTERS         = 32;
constexpr int INSTRUCTION_MEM_SIZE  = 4096;   // bytes
constexpr int DATA_MEM_SIZE         = 4096;   // bytes

/* ---------- RISC-V opcodes (7-bit) ---------- */
enum Opcode : uint8_t {
    OP_R_TYPE  = 0x33,  // R-type   (ADD, SUB, AND, OR …)
    OP_I_TYPE  = 0x13,  // I-type   (ADDI, ANDI, ORI …)
    OP_LOAD    = 0x03,  // I-type   (LW, LH, LB)
    OP_STORE   = 0x23,  // S-type   (SW, SH, SB)
    OP_BRANCH  = 0x63,  // B-type   (BEQ, BNE, BLT, BGE)
    OP_LUI     = 0x37,  // U-type   (LUI)
    OP_AUIPC   = 0x17,  // U-type   (AUIPC)
    OP_JAL     = 0x6F,  // J-type   (JAL)
    OP_JALR    = 0x67,  // I-type   (JALR)
    OP_HALT    = 0x7F,  // custom   — stop the processor
    OP_NOP     = 0x00   // no-op
};

/* ---------- ALU operations ---------- */
enum ALUOp : uint8_t {
    ALU_ADD, ALU_SUB, ALU_AND, ALU_OR, ALU_XOR,
    ALU_SLL,      // shift left logical
    ALU_SRL,      // shift right logical
    ALU_SRA,      // shift right arithmetic
    ALU_SLT,      // set less than (signed)
    ALU_SLTU,     // set less than (unsigned)
    ALU_PASS_B,   // pass operand B (LUI)
    ALU_NOP
};

/* ---------- Instruction format ---------- */
enum InstrType : uint8_t {
    TYPE_R, TYPE_I, TYPE_S, TYPE_B, TYPE_U, TYPE_J,
    TYPE_NOP, TYPE_HALT, TYPE_UNKNOWN
};

/* ---------- Forwarding mux select ---------- */
enum ForwardSrc : uint8_t {
    FWD_NONE,      // read from register file
    FWD_EX_MEM,    // forward from EX/MEM
    FWD_MEM_WB     // forward from MEM/WB
};

/* ---------- 2-bit saturating counter states ---------- */
enum BPState : uint8_t {
    STRONGLY_NOT_TAKEN = 0,
    WEAKLY_NOT_TAKEN   = 1,
    WEAKLY_TAKEN       = 2,
    STRONGLY_TAKEN     = 3
};

#endif // COMMON_H
