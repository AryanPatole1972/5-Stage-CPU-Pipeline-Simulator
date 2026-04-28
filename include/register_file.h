/*
 * register_file.h — 32-entry RISC-V integer register file (x0 hard-wired to 0).
 */

#ifndef REGISTER_FILE_H
#define REGISTER_FILE_H

#include "common.h"
#include <array>
#include <string>

class RegisterFile {
public:
    RegisterFile();
    int32_t     read(uint8_t reg) const;
    void        write(uint8_t reg, int32_t value);
    void        reset();
    std::string dump() const;

private:
    std::array<int32_t, NUM_REGISTERS> regs_;
};

#endif // REGISTER_FILE_H
