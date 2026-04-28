/*
 * forwarding_unit.h — Resolves EX→EX and MEM→EX data forwarding paths.
 */

#ifndef FORWARDING_UNIT_H
#define FORWARDING_UNIT_H

#include "pipeline_regs.h"

struct ForwardSignals {
    ForwardSrc forwardA;   // mux select for rs1
    ForwardSrc forwardB;   // mux select for rs2
};

class ForwardingUnit {
public:
    ForwardingUnit();

    ForwardSignals resolve(const ID_EX_Register&  idEx,
                           const EX_MEM_Register& exMem,
                           const MEM_WB_Register& memWb) const;

    int  getForwardCount() const { return forwardCount_; }
    void reset();

    mutable int forwardCount_;
};

#endif // FORWARDING_UNIT_H
