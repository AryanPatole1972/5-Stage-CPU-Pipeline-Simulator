/*
 * hazard_unit.cpp — Data-hazard (load-use) and control-hazard detection.
 *
 * Load-use hazard:  stall IF + ID for one cycle when an instruction in
 *                   EX is a load whose rd matches rs1 or rs2 in ID.
 * Control hazard:   flush IF/ID and ID/EX on a branch misprediction.
 */

#include "hazard_unit.h"

HazardUnit::HazardUnit() : stallCount_(0), flushCount_(0) {}

void HazardUnit::reset() { stallCount_ = 0; flushCount_ = 0; }

HazardSignals HazardUnit::detect(
        const IF_ID_Register&  ifId,
        const ID_EX_Register&  idEx,
        const EX_MEM_Register& /*exMem*/,
        const MEM_WB_Register& /*memWb*/,
        bool  /*branchTaken*/,
        bool  branchMispredicted) const
{
    HazardSignals hz{false, false, false, false};

    /* ---- Load-use hazard (RAW with a load in EX) ---- */
    if (idEx.valid && idEx.instr.memRead) {
        uint8_t loadRd = idEx.instr.rd;
        if (loadRd != 0 && ifId.valid) {
            // Decode the instruction sitting in IF/ID to get rs1/rs2
            DecodedInstruction tmp = decode(ifId.instruction, ifId.pc);
            bool usesRs1 = (tmp.type == TYPE_R || tmp.type == TYPE_I ||
                            tmp.type == TYPE_S || tmp.type == TYPE_B);
            bool usesRs2 = (tmp.type == TYPE_R || tmp.type == TYPE_S ||
                            tmp.type == TYPE_B);

            if ((usesRs1 && tmp.rs1 == loadRd) ||
                (usesRs2 && tmp.rs2 == loadRd))
            {
                hz.stallIF = true;
                hz.stallID = true;
                hz.flushEX = true;      // bubble into EX
                ++stallCount_;
            }
        }
    }

    /* ---- Control hazard (branch misprediction) ---- */
    if (branchMispredicted) {
        hz.flushID = true;
        hz.flushEX = true;
        ++flushCount_;
    }

    return hz;
}
