/*
 * cpu.cpp — 5-stage pipelined RISC-V processor.
 *
 * Stages execute in reverse order each cycle (WB → MEM → EX → ID → IF)
 * so that write-back results are available to later stages within the
 * same cycle (combinational read-after-write in the register file).
 *
 * Pipeline hazards handled:
 *   • Load-use data hazard → 1-cycle stall + bubble
 *   • RAW data hazard      → EX-EX / MEM-EX forwarding
 *   • Control hazard       → 2-bit branch predictor + flush on mispredict
 */

#include "cpu.h"
#include <iostream>
#include <iomanip>
#include <sstream>

/* ================================================================== */
/*  PipelineStats                                                     */
/* ================================================================== */

PipelineStats::PipelineStats()
    : totalCycles(0), instructionsCompleted(0),
      stalls(0), forwards(0),
      branchPredictions(0), branchMispredictions(0),
      cpi(0.0), branchAccuracy(0.0) {}

std::string PipelineStats::toString() const {
    std::ostringstream os;
    os << "\n";
    os << "╔══════════════════════════════════════════════════════════╗\n";
    os << "║              PIPELINE EXECUTION STATISTICS              ║\n";
    os << "╠══════════════════════════════════════════════════════════╣\n";
    os << "║  Total Cycles            : " << std::setw(10) << totalCycles
       << "                   ║\n";
    os << "║  Instructions Completed  : " << std::setw(10) << instructionsCompleted
       << "                   ║\n";
    os << "║  CPI                     : " << std::setw(10) << std::fixed
       << std::setprecision(3) << cpi << "                   ║\n";
    os << "╠══════════════════════════════════════════════════════════╣\n";
    os << "║  Pipeline Stalls         : " << std::setw(10) << stalls
       << "                   ║\n";
    os << "║  Data Forwards           : " << std::setw(10) << forwards
       << "                   ║\n";
    os << "║  Branch Predictions      : " << std::setw(10) << branchPredictions
       << "                   ║\n";
    os << "║  Branch Mispredictions   : " << std::setw(10) << branchMispredictions
       << "                   ║\n";
    os << "║  Branch Accuracy         : " << std::setw(9) << std::fixed
       << std::setprecision(1) << branchAccuracy << "%"
       << "                   ║\n";
    os << "╚══════════════════════════════════════════════════════════╝\n";
    return os.str();
}

/* ================================================================== */
/*  CPU public interface                                              */
/* ================================================================== */

CPU::CPU()
    : pc_(0), nextPc_(0), halted_(false), haltFetched_(false),
      cycleCount_(0), instrCount_(0) {}

void CPU::loadProgram(const std::vector<uint32_t>& prog) {
    reset();
    memory_.loadProgram(prog);
}

void CPU::reset() {
    regFile_.reset();
    memory_.reset();
    hazardUnit_.reset();
    fwdUnit_.reset();
    branchPred_.reset();
    ifId_.clear();  ifIdNext_.clear();
    idEx_.clear();  idExNext_.clear();
    exMem_.clear(); exMemNext_.clear();
    memWb_.clear(); memWbNext_.clear();
    pc_ = nextPc_ = 0;
    halted_ = false;
    haltFetched_ = false;
    cycleCount_ = instrCount_ = 0;
}

void CPU::setRegister(uint8_t r, int32_t v) { regFile_.write(r, v); }
void CPU::setDataMemory(uint32_t a, int32_t v) { memory_.writeWord(a, v); }
int32_t CPU::readDataMemory(uint32_t a) const { return memory_.readWord(a); }

/* ================================================================== */
/*  run() — execute until HALT or maxCycles                           */
/* ================================================================== */

PipelineStats CPU::run(int maxCycles, bool verbose) {
    if (verbose) {
        std::cout << "═══════════════════════════════════════════\n"
                  << "  PIPELINE SIMULATION START\n"
                  << "═══════════════════════════════════════════\n\n";
    }

    while (!halted_ && cycleCount_ < maxCycles) {
        step(verbose);
    }

    PipelineStats st;
    st.totalCycles          = cycleCount_;
    st.instructionsCompleted= instrCount_;
    st.cpi = (instrCount_ > 0)
             ? static_cast<double>(cycleCount_) / instrCount_ : 0.0;
    st.stalls               = hazardUnit_.getStallCount();
    st.forwards             = fwdUnit_.getForwardCount();
    st.branchPredictions    = branchPred_.getPredictions();
    st.branchMispredictions = st.branchPredictions
                            - branchPred_.getCorrectPredictions();
    st.branchAccuracy       = branchPred_.getAccuracy();

    if (verbose) {
        std::cout << st.toString();
        std::cout << regFile_.dump();
    }
    return st;
}

/* ================================================================== */
/*  step() — one pipeline cycle                                       */
/* ================================================================== */

bool CPU::step(bool verbose) {
    if (halted_) return false;
    ++cycleCount_;

    /* ---------- Detect hazards ----------------------------------- */
    bool branchMispredicted = false;
    bool branchTaken = false;

    // Check EX/MEM for resolved branches / jumps
    if (exMem_.valid && (exMem_.instr.branch || exMem_.instr.jump)) {
        branchTaken = exMem_.branchTaken;
        if (exMem_.instr.branch) {
            // We already called predict() in IF; just update the predictor
            // and check whether the prediction was correct.
            int idx = static_cast<int>((exMem_.instr.pc >> 2) % 64);
            (void)idx;
            bool predicted = branchPred_.predictNoCount(exMem_.instr.pc);
            branchMispredicted =
                (branchTaken != predicted) ||
                (branchTaken && exMem_.branchTarget !=
                 branchPred_.getTarget(exMem_.instr.pc));
            branchPred_.update(exMem_.instr.pc, branchTaken,
                               exMem_.branchTarget);
        }
        if (exMem_.instr.jump) {
            // Jumps are always "mispredicted" in our simple model
            branchMispredicted = true;
        }
    }

    HazardSignals hz = hazardUnit_.detect(
        ifId_, idEx_, exMem_, memWb_, branchTaken, branchMispredicted);

    /* ---------- Execute stages in reverse order ------------------- */
    stageWB();
    stageMEM();
    stageEX(hz.flushEX);
    stageID(hz.stallID, hz.flushID);
    stageIF(hz.stallIF);

    /* ---------- Fix PC on mispredict ----------------------------- */
    if (branchMispredicted && exMem_.valid) {
        if (exMem_.branchTaken)
            nextPc_ = exMem_.branchTarget;
        else
            nextPc_ = exMem_.instr.pc + 4;
    }

    /* ---------- Advance pipeline registers ----------------------- */
    advancePipeline(hz);

    if (verbose) printPipelineState();

    return !halted_;
}

/* ================================================================== */
/*  IF — Instruction Fetch                                            */
/* ================================================================== */

void CPU::stageIF(bool stall) {
    if (stall || haltFetched_) return;  // stop fetching after HALT decoded

    uint32_t raw = memory_.fetchInstruction(pc_);
    ifIdNext_.pc          = pc_;
    ifIdNext_.instruction = raw;
    ifIdNext_.valid       = true;

    // Default: advance PC sequentially
    nextPc_ = pc_ + 4;

    // If raw encodes a branch, consult the predictor
    Opcode op = static_cast<Opcode>(raw & 0x7F);
    if (op == OP_BRANCH) {
        bool pred = branchPred_.predict(pc_);
        if (pred) {
            uint32_t tgt = branchPred_.getTarget(pc_);
            if (tgt != pc_ + 4) nextPc_ = tgt;
        }
    }
}

/* ================================================================== */
/*  ID — Instruction Decode / Register Read                           */
/* ================================================================== */

void CPU::stageID(bool stall, bool flush) {
    if (flush) { idExNext_.clear(); return; }
    if (stall) return;             // hold current ID/EX
    if (!ifId_.valid) { idExNext_.clear(); return; }

    DecodedInstruction d = decode(ifId_.instruction, ifId_.pc);
    idExNext_.instr     = d;
    idExNext_.readData1 = regFile_.read(d.rs1);
    idExNext_.readData2 = regFile_.read(d.rs2);
    idExNext_.valid     = true;

    // Don't halt immediately — just stop fetching new instructions.
    // The HALT will drain through EX→MEM→WB and trigger halted_ in WB.
    if (d.halt) haltFetched_ = true;
}

/* ================================================================== */
/*  EX — Execute / ALU                                                */
/* ================================================================== */

void CPU::stageEX(bool flush) {
    if (flush) { exMemNext_.clear(); return; }
    if (!idEx_.valid) { exMemNext_.clear(); return; }

    const DecodedInstruction& d = idEx_.instr;

    /* --- Resolve forwarding -------------------------------------- */
    ForwardSignals fs = fwdUnit_.resolve(idEx_, exMem_, memWb_);

    int32_t opA = idEx_.readData1;
    int32_t opB = idEx_.readData2;

    switch (fs.forwardA) {
        case FWD_EX_MEM: opA = exMem_.aluResult; break;
        case FWD_MEM_WB: opA = memWb_.instr.memToReg
                              ? memWb_.memData : memWb_.aluResult; break;
        default: break;
    }
    switch (fs.forwardB) {
        case FWD_EX_MEM: opB = exMem_.aluResult; break;
        case FWD_MEM_WB: opB = memWb_.instr.memToReg
                              ? memWb_.memData : memWb_.aluResult; break;
        default: break;
    }

    int32_t aluB = d.aluSrc ? d.imm : opB;

    // For AUIPC the first operand is PC, not rs1
    int32_t aluA = (d.opcode == OP_AUIPC) ? static_cast<int32_t>(d.pc) : opA;

    /* --- ALU ----------------------------------------------------- */
    int32_t result = 0;
    switch (d.aluOp) {
        case ALU_ADD:    result = aluA + aluB; break;
        case ALU_SUB:    result = aluA - aluB; break;
        case ALU_AND:    result = aluA & aluB; break;
        case ALU_OR:     result = aluA | aluB; break;
        case ALU_XOR:    result = aluA ^ aluB; break;
        case ALU_SLL:    result = aluA << (aluB & 0x1F); break;
        case ALU_SRL:    result = static_cast<int32_t>(
                             static_cast<uint32_t>(aluA) >> (aluB & 0x1F));
                         break;
        case ALU_SRA:    result = aluA >> (aluB & 0x1F); break;
        case ALU_SLT:    result = (aluA < aluB) ? 1 : 0; break;
        case ALU_SLTU:   result = (static_cast<uint32_t>(aluA)
                                 < static_cast<uint32_t>(aluB)) ? 1 : 0;
                         break;
        case ALU_PASS_B: result = aluB; break;
        default:         result = 0; break;
    }

    /* --- Branch / Jump resolution -------------------------------- */
    bool taken = false;
    uint32_t target = 0;

    if (d.branch) {
        switch (d.funct3) {
            case 0x0: taken = (opA == opB); break;         // BEQ
            case 0x1: taken = (opA != opB); break;         // BNE
            case 0x4: taken = (opA <  opB); break;         // BLT
            case 0x5: taken = (opA >= opB); break;         // BGE
            case 0x6: taken = (static_cast<uint32_t>(opA)
                             < static_cast<uint32_t>(opB)); break; // BLTU
            case 0x7: taken = (static_cast<uint32_t>(opA)
                            >= static_cast<uint32_t>(opB)); break; // BGEU
        }
        target = d.pc + d.imm;
    }
    if (d.jump) {
        taken = true;
        if (d.opcode == OP_JAL)
            target = d.pc + d.imm;
        else // JALR
            target = (opA + d.imm) & ~1u;
        result = d.pc + 4;         // link address → rd
    }

    /* --- Write EX/MEM -------------------------------------------- */
    exMemNext_.instr        = d;
    exMemNext_.aluResult    = result;
    exMemNext_.writeData    = opB;   // for stores
    exMemNext_.branchTaken  = taken;
    exMemNext_.branchTarget = target;
    exMemNext_.valid        = true;
}

/* ================================================================== */
/*  MEM — Memory Access                                               */
/* ================================================================== */

void CPU::stageMEM() {
    if (!exMem_.valid) { memWbNext_.clear(); return; }
    const DecodedInstruction& d = exMem_.instr;

    int32_t memData = 0;
    if (d.memRead) {
        uint32_t addr = static_cast<uint32_t>(exMem_.aluResult);
        switch (d.funct3) {
            case 0x0: memData = memory_.readByte(addr); break;
            case 0x1: memData = memory_.readHalf(addr); break;
            case 0x2: memData = memory_.readWord(addr); break;
        }
    }
    if (d.memWrite) {
        uint32_t addr = static_cast<uint32_t>(exMem_.aluResult);
        switch (d.funct3) {
            case 0x0: memory_.writeByte(addr,
                          static_cast<int8_t>(exMem_.writeData)); break;
            case 0x1: memory_.writeHalf(addr,
                          static_cast<int16_t>(exMem_.writeData)); break;
            case 0x2: memory_.writeWord(addr, exMem_.writeData); break;
        }
    }

    memWbNext_.instr     = d;
    memWbNext_.aluResult = exMem_.aluResult;
    memWbNext_.memData   = memData;
    memWbNext_.valid     = true;
}

/* ================================================================== */
/*  WB — Write-Back                                                   */
/* ================================================================== */

void CPU::stageWB() {
    if (!memWb_.valid) return;
    const DecodedInstruction& d = memWb_.instr;

    if (d.regWrite && d.rd != 0) {
        int32_t val = d.memToReg ? memWb_.memData : memWb_.aluResult;
        regFile_.write(d.rd, val);
    }
    if (d.halt) halted_ = true;   // halt only after HALT reaches WB
    if (d.type != TYPE_NOP && !d.halt) ++instrCount_;
}

/* ================================================================== */
/*  Pipeline register advance                                         */
/* ================================================================== */

void CPU::advancePipeline(const HazardSignals& hz) {
    // MEM/WB always advances
    memWb_ = memWbNext_;
    memWbNext_.clear();

    // EX/MEM always advances
    exMem_ = exMemNext_;
    exMemNext_.clear();

    // ID/EX — stall holds, flush clears
    if (!hz.stallID) idEx_ = idExNext_;
    idExNext_.clear();

    // IF/ID — stall holds, flush clears
    if (hz.flushID) ifId_.clear();
    else if (!hz.stallIF) ifId_ = ifIdNext_;
    ifIdNext_.clear();

    // Advance PC
    if (!hz.stallIF) pc_ = nextPc_;
}

/* ================================================================== */
/*  Debug: print current pipeline contents                            */
/* ================================================================== */

void CPU::printPipelineState() const {
    std::cout << "──── Cycle " << std::setw(4) << cycleCount_
              << " ──────────────────────────────────────\n";
    std::cout << "  IF  : PC=0x" << std::hex << std::setw(4)
              << std::setfill('0') << pc_ << std::dec << "\n";
    std::cout << "  ID  : "
              << (ifId_.valid
                  ? decode(ifId_.instruction, ifId_.pc).disassembly
                  : "---")
              << "\n";
    std::cout << "  EX  : "
              << (idEx_.valid ? idEx_.instr.disassembly : "---") << "\n";
    std::cout << "  MEM : "
              << (exMem_.valid ? exMem_.instr.disassembly : "---") << "\n";
    std::cout << "  WB  : "
              << (memWb_.valid ? memWb_.instr.disassembly : "---") << "\n";
    std::cout << std::setfill(' ');
}
