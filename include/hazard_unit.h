/*
 * hazard_unit.h — Detects data and control hazards; issues stall / flush signals.
 */

#ifndef HAZARD_UNIT_H
#define HAZARD_UNIT_H

#include "pipeline_regs.h"

struct HazardSignals {
    bool stallIF;
    bool stallID;
    bool flushID;
    bool flushEX;
};

class HazardUnit {
public:
    HazardUnit();

    HazardSignals detect(const IF_ID_Register&  ifId,
                         const ID_EX_Register&  idEx,
                         const EX_MEM_Register& exMem,
                         const MEM_WB_Register& memWb,
                         bool branchTaken,
                         bool branchMispredicted) const;

    int  getStallCount() const { return stallCount_; }
    int  getFlushCount() const { return flushCount_; }
    void reset();

    mutable int stallCount_;
    mutable int flushCount_;
};

#endif // HAZARD_UNIT_H
