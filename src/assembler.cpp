/*
 * assembler.cpp — Minimal RISC-V RV32I assembler.
 *
 * Supports:  ADD, SUB, AND, OR, XOR, SLL, SRL, SRA, SLT, SLTU,
 *            ADDI, ANDI, ORI, XORI, SLTI, SLTIU, SLLI, SRLI, SRAI,
 *            LW, LH, LB, SW, SH, SB,
 *            BEQ, BNE, BLT, BGE, BLTU, BGEU,
 *            LUI, AUIPC, JAL, JALR,
 *            NOP, HALT
 *
 * Labels are supported (alphanumeric + '_', terminated by ':').
 */

#include "assembler.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_map>

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

void Assembler::trim(std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end   = s.find_last_not_of(" \t\r\n");
    s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

std::vector<std::string> Assembler::split(const std::string& s, char d) {
    std::vector<std::string> toks;
    std::istringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, d)) {
        trim(tok);
        if (!tok.empty()) toks.push_back(tok);
    }
    return toks;
}

int Assembler::parseReg(const std::string& s) {
    std::string r = s;
    trim(r);
    if (r == "zero") return 0;
    if (r == "ra")   return 1;
    if (r == "sp")   return 2;
    if (r == "gp")   return 3;
    if (r == "tp")   return 4;
    if (r.size() >= 2 && r[0] == 'x')
        return std::stoi(r.substr(1));
    if (r.size() >= 2 && r[0] == 't') {
        int n = std::stoi(r.substr(1));
        return (n <= 2) ? (n + 5) : (n + 25);  // t0-t2→x5-x7, t3-t6→x28-x31
    }
    if (r.size() >= 2 && r[0] == 's') {
        int n = std::stoi(r.substr(1));
        return (n <= 1) ? (n + 8) : (n + 16);  // s0-s1→x8-x9, s2-s11→x18-x27
    }
    if (r.size() >= 2 && r[0] == 'a') {
        int n = std::stoi(r.substr(1));
        return n + 10;   // a0-a7→x10-x17
    }
    throw std::runtime_error("Unknown register: " + s);
}

int Assembler::parseImm(const std::string& s) {
    std::string v = s;
    trim(v);
    if (v.size() > 2 && v[0] == '0' && (v[1] == 'x' || v[1] == 'X'))
        return static_cast<int>(std::stoul(v, nullptr, 16));
    return std::stoi(v);
}

/* ------------------------------------------------------------------ */
/*  Multi-line assembler (two-pass for labels)                        */
/* ------------------------------------------------------------------ */

std::vector<uint32_t> Assembler::assemble(const std::string& source) {
    std::istringstream ss(source);
    std::string line;
    std::vector<std::string> lines;
    std::unordered_map<std::string, int> labels;

    /* --- Pass 1: collect labels ----------------------------------- */
    int addr = 0;
    while (std::getline(ss, line)) {
        // Strip comments
        size_t cpos = line.find('#');
        if (cpos != std::string::npos) line = line.substr(0, cpos);
        trim(line);
        if (line.empty()) continue;

        // Check for label
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string lbl = line.substr(0, colon);
            trim(lbl);
            labels[lbl] = addr;
            line = line.substr(colon + 1);
            trim(line);
            if (line.empty()) continue;
        }
        lines.push_back(line);
        addr += 4;
    }

    /* --- Pass 2: assemble each instruction ------------------------ */
    std::vector<uint32_t> program;
    for (size_t i = 0; i < lines.size(); ++i) {
        line = lines[i];
        std::string upper = line;
        // Get opcode mnemonic (first token, uppercase)
        size_t sp = line.find_first_of(" \t");
        std::string mnem = (sp != std::string::npos) ? line.substr(0, sp) : line;
        std::string rest = (sp != std::string::npos) ? line.substr(sp) : "";
        std::transform(mnem.begin(), mnem.end(), mnem.begin(), ::toupper);
        trim(rest);

        auto ops = split(rest, ',');

        uint32_t instr = 0;

        /* ---- NOP / HALT ----------------------------------------- */
        if (mnem == "NOP") {
            instr = 0x00000013;   // ADDI x0, x0, 0
        }
        else if (mnem == "HALT") {
            instr = 0xFFFFFFFF;
        }

        /* ---- R-type --------------------------------------------- */
        else if (mnem == "ADD" || mnem == "SUB" || mnem == "AND" ||
                 mnem == "OR"  || mnem == "XOR" || mnem == "SLL" ||
                 mnem == "SRL" || mnem == "SRA" || mnem == "SLT" ||
                 mnem == "SLTU")
        {
            int rd  = parseReg(ops[0]);
            int rs1 = parseReg(ops[1]);
            int rs2 = parseReg(ops[2]);
            uint8_t f3 = 0, f7 = 0;
            if      (mnem == "ADD")  { f3 = 0; f7 = 0x00; }
            else if (mnem == "SUB")  { f3 = 0; f7 = 0x20; }
            else if (mnem == "SLL")  { f3 = 1; f7 = 0x00; }
            else if (mnem == "SLT")  { f3 = 2; f7 = 0x00; }
            else if (mnem == "SLTU") { f3 = 3; f7 = 0x00; }
            else if (mnem == "XOR")  { f3 = 4; f7 = 0x00; }
            else if (mnem == "SRL")  { f3 = 5; f7 = 0x00; }
            else if (mnem == "SRA")  { f3 = 5; f7 = 0x20; }
            else if (mnem == "OR")   { f3 = 6; f7 = 0x00; }
            else if (mnem == "AND")  { f3 = 7; f7 = 0x00; }
            instr = (f7 << 25) | (rs2 << 20) | (rs1 << 15) |
                    (f3 << 12) | (rd << 7) | 0x33;
        }

        /* ---- I-type ALU ----------------------------------------- */
        else if (mnem == "ADDI" || mnem == "ANDI" || mnem == "ORI"  ||
                 mnem == "XORI" || mnem == "SLTI" || mnem == "SLTIU"||
                 mnem == "SLLI" || mnem == "SRLI" || mnem == "SRAI")
        {
            int rd  = parseReg(ops[0]);
            int rs1 = parseReg(ops[1]);
            int imm = parseImm(ops[2]);
            uint8_t f3 = 0;
            uint32_t immField = static_cast<uint32_t>(imm) & 0xFFF;

            if      (mnem == "ADDI")  f3 = 0;
            else if (mnem == "SLTI")  f3 = 2;
            else if (mnem == "SLTIU") f3 = 3;
            else if (mnem == "XORI")  f3 = 4;
            else if (mnem == "ORI")   f3 = 6;
            else if (mnem == "ANDI")  f3 = 7;
            else if (mnem == "SLLI")  { f3 = 1; immField = imm & 0x1F; }
            else if (mnem == "SRLI")  { f3 = 5; immField = imm & 0x1F; }
            else if (mnem == "SRAI")  { f3 = 5; immField = (0x20 << 5) | (imm & 0x1F); }

            instr = (immField << 20) | (rs1 << 15) |
                    (f3 << 12) | (rd << 7) | 0x13;
        }

        /* ---- Load ----------------------------------------------- */
        else if (mnem == "LW" || mnem == "LH" || mnem == "LB") {
            int rd = parseReg(ops[0]);
            // Parse "offset(rs1)"
            size_t lp = ops[1].find('(');
            size_t rp = ops[1].find(')');
            int imm = parseImm(ops[1].substr(0, lp));
            int rs1 = parseReg(ops[1].substr(lp + 1, rp - lp - 1));
            uint8_t f3 = (mnem == "LW") ? 2 : (mnem == "LH") ? 1 : 0;
            instr = ((static_cast<uint32_t>(imm) & 0xFFF) << 20) |
                    (rs1 << 15) | (f3 << 12) | (rd << 7) | 0x03;
        }

        /* ---- Store ---------------------------------------------- */
        else if (mnem == "SW" || mnem == "SH" || mnem == "SB") {
            int rs2 = parseReg(ops[0]);
            size_t lp = ops[1].find('(');
            size_t rp = ops[1].find(')');
            int imm = parseImm(ops[1].substr(0, lp));
            int rs1 = parseReg(ops[1].substr(lp + 1, rp - lp - 1));
            uint8_t f3 = (mnem == "SW") ? 2 : (mnem == "SH") ? 1 : 0;
            uint32_t uimm = static_cast<uint32_t>(imm) & 0xFFF;
            uint32_t imm115 = (uimm >> 5) & 0x7F;
            uint32_t imm40  = uimm & 0x1F;
            instr = (imm115 << 25) | (rs2 << 20) | (rs1 << 15) |
                    (f3 << 12) | (imm40 << 7) | 0x23;
        }

        /* ---- Branch --------------------------------------------- */
        else if (mnem == "BEQ"  || mnem == "BNE"  || mnem == "BLT" ||
                 mnem == "BGE"  || mnem == "BLTU" || mnem == "BGEU")
        {
            int rs1 = parseReg(ops[0]);
            int rs2 = parseReg(ops[1]);
            int offset;
            // Check if label
            std::string target = ops[2];
            trim(target);
            if (labels.count(target))
                offset = labels[target] - static_cast<int>(i * 4);
            else
                offset = parseImm(target);

            uint8_t f3 = 0;
            if      (mnem == "BEQ")  f3 = 0;
            else if (mnem == "BNE")  f3 = 1;
            else if (mnem == "BLT")  f3 = 4;
            else if (mnem == "BGE")  f3 = 5;
            else if (mnem == "BLTU") f3 = 6;
            else if (mnem == "BGEU") f3 = 7;

            uint32_t uoff = static_cast<uint32_t>(offset);
            uint32_t b12  = (uoff >> 12) & 0x1;
            uint32_t b105 = (uoff >> 5)  & 0x3F;
            uint32_t b41  = (uoff >> 1)  & 0xF;
            uint32_t b11  = (uoff >> 11) & 0x1;
            instr = (b12 << 31) | (b105 << 25) | (rs2 << 20) |
                    (rs1 << 15) | (f3 << 12) | (b41 << 8) |
                    (b11 << 7) | 0x63;
        }

        /* ---- LUI / AUIPC ---------------------------------------- */
        else if (mnem == "LUI" || mnem == "AUIPC") {
            int rd  = parseReg(ops[0]);
            int imm = parseImm(ops[1]);
            uint32_t opcode = (mnem == "LUI") ? 0x37u : 0x17u;
            instr = (static_cast<uint32_t>(imm) << 12) | (rd << 7) | opcode;
        }

        /* ---- JAL ------------------------------------------------ */
        else if (mnem == "JAL") {
            int rd = parseReg(ops[0]);
            int offset;
            std::string target = ops[1];
            trim(target);
            if (labels.count(target))
                offset = labels[target] - static_cast<int>(i * 4);
            else
                offset = parseImm(target);

            uint32_t uoff  = static_cast<uint32_t>(offset);
            uint32_t j20   = (uoff >> 20) & 0x1;
            uint32_t j101  = (uoff >> 1)  & 0x3FF;
            uint32_t j11   = (uoff >> 11) & 0x1;
            uint32_t j1912 = (uoff >> 12) & 0xFF;
            instr = (j20 << 31) | (j101 << 21) | (j11 << 20) |
                    (j1912 << 12) | (rd << 7) | 0x6F;
        }

        /* ---- JALR ----------------------------------------------- */
        else if (mnem == "JALR") {
            int rd  = parseReg(ops[0]);
            int rs1 = parseReg(ops[1]);
            int imm = parseImm(ops[2]);
            instr = ((static_cast<uint32_t>(imm) & 0xFFF) << 20) |
                    (rs1 << 15) | (rd << 7) | 0x67;
        }
        else {
            throw std::runtime_error("Unknown mnemonic: " + mnem);
        }

        program.push_back(instr);
    }

    return program;
}

uint32_t Assembler::assembleLine(const std::string& line) {
    auto prog = assemble(line);
    return prog.empty() ? 0 : prog[0];
}
