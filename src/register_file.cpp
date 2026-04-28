/*
 * register_file.cpp — 32-entry integer register file (x0 ≡ 0).
 */

#include "register_file.h"
#include <sstream>
#include <iomanip>

RegisterFile::RegisterFile() { reset(); }

int32_t RegisterFile::read(uint8_t reg) const {
    if (reg >= NUM_REGISTERS) return 0;
    return regs_[reg];            // x0 is kept at 0 by write()
}

void RegisterFile::write(uint8_t reg, int32_t value) {
    if (reg == 0 || reg >= NUM_REGISTERS) return;   // x0 is hardwired
    regs_[reg] = value;
}

void RegisterFile::reset() { regs_.fill(0); }

std::string RegisterFile::dump() const {
    std::ostringstream os;
    os << "╔══════════════════════════════════════════════╗\n";
    os << "║           REGISTER FILE STATE                ║\n";
    os << "╠══════════════════════════════════════════════╣\n";
    for (int i = 0; i < NUM_REGISTERS; i += 4) {
        os << "║ ";
        for (int j = i; j < i + 4 && j < NUM_REGISTERS; ++j) {
            os << "x" << std::setw(2) << std::left << j
               << "=" << std::setw(11) << std::right << regs_[j] << " ";
        }
        os << "║\n";
    }
    os << "╚══════════════════════════════════════════════╝\n";
    return os.str();
}
