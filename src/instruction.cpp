/*
 * instruction.cpp — RISC-V instruction decoder.
 *
 * Takes a raw 32-bit word and produces a DecodedInstruction with all
 * control signals ready for the pipeline.
 */

#include "instruction.h"
#include <sstream>

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

static int32_t signExtend(uint32_t val, int bits) {
    int shift = 32 - bits;
    return static_cast<int32_t>(val << shift) >> shift;
}

std::string regName(uint8_t r) { return "x" + std::to_string(r); }

/* ------------------------------------------------------------------ */
/*  DecodedInstruction                                                */
/* ------------------------------------------------------------------ */

DecodedInstruction::DecodedInstruction() { clear(); }

void DecodedInstruction::clear() {
    raw = 0; opcode = OP_NOP;
    rd = rs1 = rs2 = funct3 = funct7 = 0;
    imm = 0; type = TYPE_NOP; aluOp = ALU_NOP;
    regWrite = memRead = memWrite = branch = jump = false;
    aluSrc = memToReg = halt = false;
    pc = 0; disassembly = "NOP";
}

/* ------------------------------------------------------------------ */
/*  Main decoder                                                      */
/* ------------------------------------------------------------------ */

DecodedInstruction decode(uint32_t raw, uint32_t pc) {
    DecodedInstruction d;
    d.raw = raw;
    d.pc  = pc;

    /* --- special sentinels ---------------------------------------- */
    if (raw == 0x00000013) {                       // ADDI x0,x0,0 = NOP
        d.type = TYPE_NOP; d.opcode = OP_NOP;
        d.disassembly = "NOP"; return d;
    }
    if (raw == 0) {
        d.type = TYPE_NOP; d.opcode = OP_NOP;
        d.disassembly = "NOP"; return d;
    }
    if (raw == 0xFFFFFFFF) {
        d.type = TYPE_HALT; d.opcode = OP_HALT;
        d.halt = true; d.disassembly = "HALT"; return d;
    }

    /* --- common field extraction ---------------------------------- */
    d.opcode = static_cast<Opcode>(raw & 0x7F);
    d.rd     = (raw >> 7)  & 0x1F;
    d.funct3 = (raw >> 12) & 0x7;
    d.rs1    = (raw >> 15) & 0x1F;
    d.rs2    = (raw >> 20) & 0x1F;
    d.funct7 = (raw >> 25) & 0x7F;

    std::ostringstream dis;

    switch (d.opcode) {

    /* ============================================================== */
    /*  R-type                                                        */
    /* ============================================================== */
    case OP_R_TYPE: {
        d.type = TYPE_R; d.regWrite = true; d.aluSrc = false;
        switch (d.funct3) {
            case 0x0: d.aluOp = (d.funct7==0x20)?ALU_SUB:ALU_ADD;
                      dis << ((d.funct7==0x20)?"SUB":"ADD"); break;
            case 0x1: d.aluOp = ALU_SLL;  dis << "SLL";  break;
            case 0x2: d.aluOp = ALU_SLT;  dis << "SLT";  break;
            case 0x3: d.aluOp = ALU_SLTU; dis << "SLTU"; break;
            case 0x4: d.aluOp = ALU_XOR;  dis << "XOR";  break;
            case 0x5: d.aluOp = (d.funct7==0x20)?ALU_SRA:ALU_SRL;
                      dis << ((d.funct7==0x20)?"SRA":"SRL"); break;
            case 0x6: d.aluOp = ALU_OR;   dis << "OR";   break;
            case 0x7: d.aluOp = ALU_AND;  dis << "AND";  break;
        }
        dis << " " << regName(d.rd) << ", "
            << regName(d.rs1) << ", " << regName(d.rs2);
        break;
    }

    /* ============================================================== */
    /*  I-type ALU                                                    */
    /* ============================================================== */
    case OP_I_TYPE: {
        d.type = TYPE_I; d.regWrite = true; d.aluSrc = true;
        d.imm = signExtend((raw >> 20) & 0xFFF, 12);
        switch (d.funct3) {
            case 0x0: d.aluOp = ALU_ADD;  dis << "ADDI";  break;
            case 0x1: d.aluOp = ALU_SLL;  dis << "SLLI";
                      d.imm = d.rs2; break;
            case 0x2: d.aluOp = ALU_SLT;  dis << "SLTI";  break;
            case 0x3: d.aluOp = ALU_SLTU; dis << "SLTIU"; break;
            case 0x4: d.aluOp = ALU_XOR;  dis << "XORI";  break;
            case 0x5: d.aluOp = (d.funct7==0x20)?ALU_SRA:ALU_SRL;
                      dis << ((d.funct7==0x20)?"SRAI":"SRLI");
                      d.imm = d.rs2; break;
            case 0x6: d.aluOp = ALU_OR;   dis << "ORI";   break;
            case 0x7: d.aluOp = ALU_AND;  dis << "ANDI";  break;
        }
        dis << " " << regName(d.rd) << ", "
            << regName(d.rs1) << ", " << d.imm;
        break;
    }

    /* ============================================================== */
    /*  Load (I-type)                                                 */
    /* ============================================================== */
    case OP_LOAD: {
        d.type = TYPE_I; d.regWrite = true;
        d.memRead = true; d.aluSrc = true; d.memToReg = true;
        d.aluOp = ALU_ADD;
        d.imm = signExtend((raw >> 20) & 0xFFF, 12);
        switch (d.funct3) {
            case 0x0: dis << "LB"; break;
            case 0x1: dis << "LH"; break;
            case 0x2: dis << "LW"; break;
            default:  dis << "L?"; break;
        }
        dis << " " << regName(d.rd) << ", " << d.imm
            << "(" << regName(d.rs1) << ")";
        break;
    }

    /* ============================================================== */
    /*  Store (S-type)                                                */
    /* ============================================================== */
    case OP_STORE: {
        d.type = TYPE_S; d.memWrite = true; d.aluSrc = true;
        d.aluOp = ALU_ADD;
        d.imm = signExtend(
            (((raw >> 25) & 0x7F) << 5) | ((raw >> 7) & 0x1F), 12);
        switch (d.funct3) {
            case 0x0: dis << "SB"; break;
            case 0x1: dis << "SH"; break;
            case 0x2: dis << "SW"; break;
            default:  dis << "S?"; break;
        }
        dis << " " << regName(d.rs2) << ", " << d.imm
            << "(" << regName(d.rs1) << ")";
        break;
    }

    /* ============================================================== */
    /*  Branch (B-type)                                               */
    /* ============================================================== */
    case OP_BRANCH: {
        d.type = TYPE_B; d.branch = true; d.aluSrc = false;
        uint32_t b12  = (raw >> 31) & 0x1;
        uint32_t b105 = (raw >> 25) & 0x3F;
        uint32_t b41  = (raw >> 8)  & 0xF;
        uint32_t b11  = (raw >> 7)  & 0x1;
        d.imm = signExtend(
            (b12 << 12) | (b11 << 11) | (b105 << 5) | (b41 << 1), 13);
        switch (d.funct3) {
            case 0x0: d.aluOp = ALU_SUB; dis << "BEQ";  break;
            case 0x1: d.aluOp = ALU_SUB; dis << "BNE";  break;
            case 0x4: d.aluOp = ALU_SLT; dis << "BLT";  break;
            case 0x5: d.aluOp = ALU_SLT; dis << "BGE";  break;
            case 0x6: d.aluOp = ALU_SLTU;dis << "BLTU"; break;
            case 0x7: d.aluOp = ALU_SLTU;dis << "BGEU"; break;
            default:  d.aluOp = ALU_SUB; dis << "B?";   break;
        }
        dis << " " << regName(d.rs1) << ", " << regName(d.rs2)
            << ", " << d.imm;
        break;
    }

    /* ============================================================== */
    /*  LUI (U-type)                                                  */
    /* ============================================================== */
    case OP_LUI: {
        d.type = TYPE_U; d.regWrite = true; d.aluSrc = true;
        d.aluOp = ALU_PASS_B;
        d.imm = static_cast<int32_t>(raw & 0xFFFFF000U);
        dis << "LUI " << regName(d.rd) << ", " << (d.imm >> 12);
        break;
    }

    /* ============================================================== */
    /*  AUIPC (U-type)                                                */
    /* ============================================================== */
    case OP_AUIPC: {
        d.type = TYPE_U; d.regWrite = true; d.aluSrc = true;
        d.aluOp = ALU_ADD;
        d.imm = static_cast<int32_t>(raw & 0xFFFFF000U);
        dis << "AUIPC " << regName(d.rd) << ", " << (d.imm >> 12);
        break;
    }

    /* ============================================================== */
    /*  JAL (J-type)                                                  */
    /* ============================================================== */
    case OP_JAL: {
        d.type = TYPE_J; d.regWrite = true; d.jump = true;
        d.aluOp = ALU_ADD;
        uint32_t j20  = (raw >> 31) & 0x1;
        uint32_t j101 = (raw >> 21) & 0x3FF;
        uint32_t j11  = (raw >> 20) & 0x1;
        uint32_t j1912= (raw >> 12) & 0xFF;
        d.imm = signExtend(
            (j20 << 20)|(j1912 << 12)|(j11 << 11)|(j101 << 1), 21);
        dis << "JAL " << regName(d.rd) << ", " << d.imm;
        break;
    }

    /* ============================================================== */
    /*  JALR (I-type)                                                 */
    /* ============================================================== */
    case OP_JALR: {
        d.type = TYPE_I; d.regWrite = true; d.jump = true;
        d.aluSrc = true; d.aluOp = ALU_ADD;
        d.imm = signExtend((raw >> 20) & 0xFFF, 12);
        dis << "JALR " << regName(d.rd) << ", "
            << regName(d.rs1) << ", " << d.imm;
        break;
    }

    default:
        d.type = TYPE_UNKNOWN;
        dis << "UNKNOWN (0x" << std::hex << raw << ")";
        break;
    }

    d.disassembly = dis.str();
    return d;
}
