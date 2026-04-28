/*
 * cpu.h — Top-level CPU: wires together all five stages plus hazard,
 *         forwarding, and branch-prediction logic.
 */

#ifndef CPU_H
#define CPU_H

#include "register_file.h"
#include "memory.h"
#include "pipeline_regs.h"
#include "hazard_unit.h"
#include "forwarding_unit.h"
#include "branch_predictor.h"
#include <vector>
#include <string>

struct PipelineStats {
    int    totalCycles;
    int    instructionsCompleted;
    int    stalls;
    int    forwards;
    int    branchPredictions;
    int    branchMispredictions;
    double cpi;
    double branchAccuracy;

    PipelineStats();
    std::string toString() const;
};

class CPU {
public:
    CPU();

    void          loadProgram(const std::vector<uint32_t>& program);
    PipelineStats run(int maxCycles = 10000, bool verbose = false);
    bool          step(bool verbose = false);
    void          reset();

    /* Accessors for test harness */
    const RegisterFile& getRegisterFile() const { return regFile_; }
    const Memory&       getMemory()       const { return memory_;  }
    int32_t  getRegister(uint8_t r)   const { return regFile_.read(r); }
    void     setRegister(uint8_t r, int32_t v);
    void     setDataMemory(uint32_t a, int32_t v);
    int32_t  readDataMemory(uint32_t a) const;

private:
    /* Components */
    RegisterFile    regFile_;
    Memory          memory_;
    HazardUnit      hazardUnit_;
    ForwardingUnit  fwdUnit_;
    BranchPredictor branchPred_;

    /* Pipeline registers (current & next) */
    IF_ID_Register  ifId_,  ifIdNext_;
    ID_EX_Register  idEx_,  idExNext_;
    EX_MEM_Register exMem_, exMemNext_;
    MEM_WB_Register memWb_, memWbNext_;

    uint32_t pc_, nextPc_;
    bool     halted_;
    bool     haltFetched_;   // HALT has been decoded; stop fetching
    int      cycleCount_, instrCount_;

    /* Stage logic */
    void stageIF (bool stall);
    void stageID (bool stall, bool flush);
    void stageEX (bool flush);
    void stageMEM();
    void stageWB ();

    void advancePipeline(const HazardSignals& hz);
    void printPipelineState() const;
};

#endif // CPU_H
