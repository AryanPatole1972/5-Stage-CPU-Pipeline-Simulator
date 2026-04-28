/*
 * branch_predictor.cpp — 2-bit saturating counter with Branch Target Buffer.
 */

#include "branch_predictor.h"

BranchPredictor::BranchPredictor(int tableSize)
    : tableSize_(tableSize),
      stateTable_(tableSize, WEAKLY_NOT_TAKEN),
      totalPredictions_(0), correctPredictions_(0) {}

void BranchPredictor::reset() {
    std::fill(stateTable_.begin(), stateTable_.end(), WEAKLY_NOT_TAKEN);
    btb_.clear();
    totalPredictions_ = correctPredictions_ = 0;
}

int BranchPredictor::getIndex(uint32_t pc) const {
    return static_cast<int>((pc >> 2) % tableSize_);
}

bool BranchPredictor::predict(uint32_t pc) const {
    ++totalPredictions_;
    int idx = getIndex(pc);
    return stateTable_[idx] >= WEAKLY_TAKEN;
}

bool BranchPredictor::predictNoCount(uint32_t pc) const {
    int idx = getIndex(pc);
    return stateTable_[idx] >= WEAKLY_TAKEN;
}

uint32_t BranchPredictor::getTarget(uint32_t pc) const {
    auto it = btb_.find(pc);
    return (it != btb_.end()) ? it->second : (pc + 4);
}

void BranchPredictor::update(uint32_t pc, bool taken, uint32_t target) {
    int idx = getIndex(pc);
    bool predicted = (stateTable_[idx] >= WEAKLY_TAKEN);
    if (predicted == taken) ++correctPredictions_;

    // Update 2-bit counter
    if (taken) {
        if (stateTable_[idx] < STRONGLY_TAKEN)
            stateTable_[idx] = static_cast<BPState>(stateTable_[idx] + 1);
    } else {
        if (stateTable_[idx] > STRONGLY_NOT_TAKEN)
            stateTable_[idx] = static_cast<BPState>(stateTable_[idx] - 1);
    }

    // Update BTB
    if (taken) btb_[pc] = target;
}

double BranchPredictor::getAccuracy() const {
    if (totalPredictions_ == 0) return 0.0;
    return 100.0 * correctPredictions_ / totalPredictions_;
}
