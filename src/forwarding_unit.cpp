/*
 * forwarding_unit.cpp — EX-to-EX and MEM-to-EX data forwarding.
 *
 * Priority: EX/MEM forwarding has higher priority than MEM/WB
 * forwarding when both match (handles the double-write hazard).
 */

#include "forwarding_unit.h"

ForwardingUnit::ForwardingUnit() : forwardCount_(0) {}

void ForwardingUnit::reset() { forwardCount_ = 0; }

ForwardSignals ForwardingUnit::resolve(
        const ID_EX_Register&  idEx,
        const EX_MEM_Register& exMem,
        const MEM_WB_Register& memWb) const
{
    ForwardSignals fs{FWD_NONE, FWD_NONE};
    if (!idEx.valid) return fs;

    uint8_t rs1 = idEx.instr.rs1;
    uint8_t rs2 = idEx.instr.rs2;

    /* --- Forward A (rs1) ----------------------------------------- */
    // EX/MEM → EX  (highest priority)
    if (exMem.valid && exMem.instr.regWrite &&
        exMem.instr.rd != 0 && exMem.instr.rd == rs1)
    {
        fs.forwardA = FWD_EX_MEM;
        ++forwardCount_;
    }
    // MEM/WB → EX
    else if (memWb.valid && memWb.instr.regWrite &&
             memWb.instr.rd != 0 && memWb.instr.rd == rs1)
    {
        fs.forwardA = FWD_MEM_WB;
        ++forwardCount_;
    }

    /* --- Forward B (rs2) ----------------------------------------- */
    if (exMem.valid && exMem.instr.regWrite &&
        exMem.instr.rd != 0 && exMem.instr.rd == rs2)
    {
        fs.forwardB = FWD_EX_MEM;
        ++forwardCount_;
    }
    else if (memWb.valid && memWb.instr.regWrite &&
             memWb.instr.rd != 0 && memWb.instr.rd == rs2)
    {
        fs.forwardB = FWD_MEM_WB;
        ++forwardCount_;
    }

    return fs;
}
