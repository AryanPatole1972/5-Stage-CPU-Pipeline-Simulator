/*
 * assembler.h — Minimal RISC-V assembler: text assembly → 32-bit machine code.
 */

#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <vector>
#include <string>
#include <cstdint>

class Assembler {
public:
    /* Assemble a multi-line program string.  Returns encoded instructions. */
    static std::vector<uint32_t> assemble(const std::string& source);

    /* Assemble a single line (no labels). */
    static uint32_t assembleLine(const std::string& line);

private:
    static int  parseReg(const std::string& s);
    static int  parseImm(const std::string& s);
    static void trim(std::string& s);
    static std::vector<std::string> split(const std::string& s, char delim);
};

#endif // ASSEMBLER_H
