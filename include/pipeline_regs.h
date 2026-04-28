/*
 * pipeline_regs.h — Inter-stage pipeline registers (IF/ID, ID/EX, EX/MEM, MEM/WB).
 */

#ifndef PIPELINE_REGS_H
#define PIPELINE_REGS_H

#include "instruction.h"

struct IF_ID_Register {
    uint32_t pc;
    uint32_t instruction;
    bool     valid;
    IF_ID_Register() : pc(0), instruction(0), valid(false) {}
    void clear() { pc = 0; instruction = 0; valid = false; }
};

struct ID_EX_Register {
    DecodedInstruction instr;
    int32_t readData1;   // rs1 value
    int32_t readData2;   // rs2 value
    bool    valid;
    ID_EX_Register() : readData1(0), readData2(0), valid(false) {}
    void clear() { instr.clear(); readData1 = 0; readData2 = 0; valid = false; }
};

struct EX_MEM_Register {
    DecodedInstruction instr;
    int32_t  aluResult;
    int32_t  writeData;      // store data
    bool     branchTaken;
    uint32_t branchTarget;
    bool     valid;
    EX_MEM_Register()
        : aluResult(0), writeData(0), branchTaken(false),
          branchTarget(0), valid(false) {}
    void clear() {
        instr.clear(); aluResult = 0; writeData = 0;
        branchTaken = false; branchTarget = 0; valid = false;
    }
};

struct MEM_WB_Register {
    DecodedInstruction instr;
    int32_t aluResult;
    int32_t memData;
    bool    valid;
    MEM_WB_Register() : aluResult(0), memData(0), valid(false) {}
    void clear() { instr.clear(); aluResult = 0; memData = 0; valid = false; }
};

#endif // PIPELINE_REGS_H
