/*
 * memory.cpp — Byte-addressed instruction and data memory.
 */

#include "memory.h"
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cstring>

Memory::Memory(size_t instrSize, size_t dataSize)
    : instrMem_(instrSize, 0), dataMem_(dataSize, 0), progSize_(0) {}

/* ---------- Instruction memory ----------------------------------- */

void Memory::writeInstruction(uint32_t addr, uint32_t instr) {
    if (addr + 3 >= instrMem_.size())
        throw std::out_of_range("Instruction address out of range");
    std::memcpy(&instrMem_[addr], &instr, 4);
}

uint32_t Memory::fetchInstruction(uint32_t addr) const {
    if (addr + 3 >= instrMem_.size()) return 0xFFFFFFFF; // HALT sentinel
    uint32_t w;
    std::memcpy(&w, &instrMem_[addr], 4);
    return w;
}

void Memory::loadProgram(const std::vector<uint32_t>& prog) {
    progSize_ = prog.size();
    for (size_t i = 0; i < prog.size(); ++i)
        writeInstruction(static_cast<uint32_t>(i * 4), prog[i]);
}

size_t Memory::programSize() const { return progSize_; }

/* ---------- Data memory ------------------------------------------ */

int32_t Memory::readWord(uint32_t addr) const {
    if (addr + 3 >= dataMem_.size())
        throw std::out_of_range("Data read address out of range");
    int32_t w;
    std::memcpy(&w, &dataMem_[addr], 4);
    return w;
}

int16_t Memory::readHalf(uint32_t addr) const {
    if (addr + 1 >= dataMem_.size())
        throw std::out_of_range("Data read address out of range");
    int16_t h;
    std::memcpy(&h, &dataMem_[addr], 2);
    return h;
}

int8_t Memory::readByte(uint32_t addr) const {
    if (addr >= dataMem_.size())
        throw std::out_of_range("Data read address out of range");
    return static_cast<int8_t>(dataMem_[addr]);
}

void Memory::writeWord(uint32_t addr, int32_t val) {
    if (addr + 3 >= dataMem_.size())
        throw std::out_of_range("Data write address out of range");
    std::memcpy(&dataMem_[addr], &val, 4);
}

void Memory::writeHalf(uint32_t addr, int16_t val) {
    if (addr + 1 >= dataMem_.size())
        throw std::out_of_range("Data write address out of range");
    std::memcpy(&dataMem_[addr], &val, 2);
}

void Memory::writeByte(uint32_t addr, int8_t val) {
    if (addr >= dataMem_.size())
        throw std::out_of_range("Data write address out of range");
    dataMem_[addr] = static_cast<uint8_t>(val);
}

void Memory::reset() {
    std::fill(instrMem_.begin(), instrMem_.end(), 0);
    std::fill(dataMem_.begin(),  dataMem_.end(),  0);
    progSize_ = 0;
}

std::string Memory::dumpData(uint32_t start, uint32_t count) const {
    std::ostringstream os;
    os << "Data Memory [0x" << std::hex << start << " .. 0x"
       << (start + count * 4 - 4) << "]:\n";
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t a = start + i * 4;
        if (a + 3 >= dataMem_.size()) break;
        int32_t w;
        std::memcpy(&w, &dataMem_[a], 4);
        os << "  [0x" << std::setw(4) << std::setfill('0') << std::hex << a
           << "] = " << std::dec << w << "\n";
    }
    return os.str();
}
