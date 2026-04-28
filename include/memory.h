/*
 * memory.h — Separate instruction memory and data memory.
 */

#ifndef MEMORY_H
#define MEMORY_H

#include "common.h"
#include <vector>
#include <string>

class Memory {
public:
    Memory(size_t instrSize = INSTRUCTION_MEM_SIZE,
           size_t dataSize  = DATA_MEM_SIZE);

    /* Instruction memory */
    void     writeInstruction(uint32_t addr, uint32_t instr);
    uint32_t fetchInstruction(uint32_t addr) const;
    void     loadProgram(const std::vector<uint32_t>& program);
    size_t   programSize() const;

    /* Data memory */
    int32_t  readWord (uint32_t addr) const;
    int16_t  readHalf (uint32_t addr) const;
    int8_t   readByte (uint32_t addr) const;
    void     writeWord(uint32_t addr, int32_t  val);
    void     writeHalf(uint32_t addr, int16_t  val);
    void     writeByte(uint32_t addr, int8_t   val);

    void        reset();
    std::string dumpData(uint32_t start, uint32_t count) const;

private:
    std::vector<uint8_t> instrMem_;
    std::vector<uint8_t> dataMem_;
    size_t               progSize_;
};

#endif // MEMORY_H
