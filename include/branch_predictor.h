/*
 * branch_predictor.h — 2-bit saturating counter predictor with a
 *                       Branch Target Buffer (BTB).
 */

#ifndef BRANCH_PREDICTOR_H
#define BRANCH_PREDICTOR_H

#include "common.h"
#include <vector>
#include <unordered_map>

class BranchPredictor {
public:
    explicit BranchPredictor(int tableSize = 64);

    bool     predict(uint32_t pc) const;
    bool     predictNoCount(uint32_t pc) const;  // query without counting
    uint32_t getTarget(uint32_t pc) const;
    void     update(uint32_t pc, bool taken, uint32_t target);

    int    getPredictions()        const { return totalPredictions_; }
    int    getCorrectPredictions() const { return correctPredictions_; }
    double getAccuracy()           const;
    void   reset();

private:
    int                                    tableSize_;
    std::vector<BPState>                   stateTable_;
    std::unordered_map<uint32_t, uint32_t> btb_;
    mutable int                            totalPredictions_;
    int                                    correctPredictions_;

    int getIndex(uint32_t pc) const;
};

#endif // BRANCH_PREDICTOR_H
