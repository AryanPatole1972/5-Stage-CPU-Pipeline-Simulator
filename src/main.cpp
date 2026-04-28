/*
 * main.cpp — Entry point: runs structured test cases and validates
 *            pipeline correctness against expected output.
 *
 * Test suite:
 *   1. Basic arithmetic (R-type, I-type)
 *   2. Load / Store
 *   3. Data hazard with forwarding
 *   4. Load-use hazard (stall)
 *   5. Branch (BEQ / BNE) with prediction
 *   6. Loop (sum 1..10)
 *   7. JAL / JALR
 *   8. Mixed program — Fibonacci
 */

#include "cpu.h"
#include "assembler.h"
#include <iostream>
#include <string>
#include <vector>
#include <functional>

/* ================================================================== */
/*  Test infrastructure                                               */
/* ================================================================== */

struct TestCase {
    std::string name;
    std::string program;
    std::function<bool(CPU&)> validate;
};

static int passed = 0, failed = 0;

static void runTest(const TestCase& tc) {
    std::cout << "\n══════════════════════════════════════════\n"
              << "  TEST: " << tc.name << "\n"
              << "══════════════════════════════════════════\n";
    try {
        auto code = Assembler::assemble(tc.program);
        CPU cpu;
        cpu.loadProgram(code);
        PipelineStats stats = cpu.run(5000, /*verbose=*/true);

        bool ok = tc.validate(const_cast<CPU&>(cpu));
        std::cout << "\n  ➤ Result: " << (ok ? "PASS ✓" : "FAIL ✗") << "\n";
        if (ok) ++passed; else ++failed;
        (void)stats;
    } catch (const std::exception& e) {
        std::cout << "  ➤ EXCEPTION: " << e.what() << "\n";
        ++failed;
    }
}

/* ================================================================== */
/*  Test cases                                                        */
/* ================================================================== */

static std::vector<TestCase> buildTests() {
    std::vector<TestCase> tests;

    /* ---- 1. Basic Arithmetic ------------------------------------ */
    tests.push_back({
        "Basic Arithmetic (ADD, SUB, AND, OR, XOR)",
        R"(
            ADDI x1, x0, 10
            ADDI x2, x0, 20
            ADD  x3, x1, x2
            SUB  x4, x2, x1
            AND  x5, x1, x2
            OR   x6, x1, x2
            XOR  x7, x1, x2
            HALT
        )",
        [](CPU& cpu) {
            bool ok = true;
            ok &= (cpu.getRegister(1) == 10);
            ok &= (cpu.getRegister(2) == 20);
            ok &= (cpu.getRegister(3) == 30);    // 10 + 20
            ok &= (cpu.getRegister(4) == 10);    // 20 - 10
            ok &= (cpu.getRegister(5) == 0);     // 10 & 20 = 0b01010 & 0b10100
            ok &= (cpu.getRegister(6) == 30);    // 10 | 20
            ok &= (cpu.getRegister(7) == 30);    // 10 ^ 20
            std::cout << "  x1=10? " << cpu.getRegister(1)
                      << "  x2=20? " << cpu.getRegister(2)
                      << "  x3=30? " << cpu.getRegister(3)
                      << "  x4=10? " << cpu.getRegister(4) << "\n";
            std::cout << "  x5=0?  " << cpu.getRegister(5)
                      << "  x6=30? " << cpu.getRegister(6)
                      << "  x7=30? " << cpu.getRegister(7) << "\n";
            return ok;
        }
    });

    /* ---- 2. Load / Store ---------------------------------------- */
    tests.push_back({
        "Load / Store (SW, LW)",
        R"(
            ADDI x1, x0, 42
            SW   x1, 0(x0)
            ADDI x1, x0, 99
            SW   x1, 4(x0)
            LW   x2, 0(x0)
            LW   x3, 4(x0)
            ADD  x4, x2, x3
            HALT
        )",
        [](CPU& cpu) {
            bool ok = true;
            ok &= (cpu.getRegister(2) == 42);
            ok &= (cpu.getRegister(3) == 99);
            ok &= (cpu.getRegister(4) == 141);  // 42 + 99
            std::cout << "  x2=42?  " << cpu.getRegister(2)
                      << "  x3=99?  " << cpu.getRegister(3)
                      << "  x4=141? " << cpu.getRegister(4) << "\n";
            return ok;
        }
    });

    /* ---- 3. Data Hazard with Forwarding ------------------------- */
    tests.push_back({
        "Data Hazard — EX-EX Forwarding",
        R"(
            ADDI x1, x0, 5
            ADDI x2, x1, 10
            ADD  x3, x1, x2
            HALT
        )",
        [](CPU& cpu) {
            // x1 = 5, x2 = 5+10 = 15 (forwarded from x1),
            // x3 = 5+15 = 20 (forwarded from both)
            bool ok = true;
            ok &= (cpu.getRegister(1) == 5);
            ok &= (cpu.getRegister(2) == 15);
            ok &= (cpu.getRegister(3) == 20);
            std::cout << "  x1=5?  " << cpu.getRegister(1)
                      << "  x2=15? " << cpu.getRegister(2)
                      << "  x3=20? " << cpu.getRegister(3) << "\n";
            return ok;
        }
    });

    /* ---- 4. Load-Use Hazard (must stall) ------------------------ */
    tests.push_back({
        "Load-Use Hazard — Stall Detection",
        R"(
            ADDI x1, x0, 77
            SW   x1, 0(x0)
            LW   x2, 0(x0)
            ADDI x3, x2, 1
            HALT
        )",
        [](CPU& cpu) {
            // x2 loaded = 77, x3 = 77 + 1 = 78  (needs 1-cycle stall)
            bool ok = true;
            ok &= (cpu.getRegister(2) == 77);
            ok &= (cpu.getRegister(3) == 78);
            std::cout << "  x2=77? " << cpu.getRegister(2)
                      << "  x3=78? " << cpu.getRegister(3) << "\n";
            return ok;
        }
    });

    /* ---- 5. Branching (BEQ / BNE) ------------------------------- */
    tests.push_back({
        "Branch — BEQ taken, BNE not-taken",
        R"(
            ADDI x1, x0, 5
            ADDI x2, x0, 5
            BEQ  x1, x2, equal
            ADDI x3, x0, 1
        equal:
            ADDI x4, x0, 99
            BNE  x1, x2, skip
            ADDI x5, x0, 42
        skip:
            HALT
        )",
        [](CPU& cpu) {
            // BEQ taken → x3 should NOT be 1 (skipped)
            // BNE not taken (x1==x2) → x5 should be 42
            // x4 = 99
            bool ok = true;
            ok &= (cpu.getRegister(3) == 0);     // skipped by BEQ
            ok &= (cpu.getRegister(4) == 99);
            ok &= (cpu.getRegister(5) == 42);    // BNE falls through
            std::cout << "  x3=0?  " << cpu.getRegister(3)
                      << "  x4=99? " << cpu.getRegister(4)
                      << "  x5=42? " << cpu.getRegister(5) << "\n";
            return ok;
        }
    });

    /* ---- 6. Loop — Sum 1..10 ------------------------------------ */
    tests.push_back({
        "Loop — Sum integers 1 to 10",
        R"(
            ADDI x1, x0, 0
            ADDI x2, x0, 1
            ADDI x3, x0, 11
        loop:
            ADD  x1, x1, x2
            ADDI x2, x2, 1
            BNE  x2, x3, loop
            HALT
        )",
        [](CPU& cpu) {
            // sum = 1+2+...+10 = 55
            bool ok = (cpu.getRegister(1) == 55);
            std::cout << "  x1=55? " << cpu.getRegister(1) << "\n";
            return ok;
        }
    });

    /* ---- 7. JAL / JALR ------------------------------------------ */
    tests.push_back({
        "JAL / JALR — Jump and Link",
        R"(
            ADDI x10, x0, 7
            JAL  x1, func
            ADD  x11, x10, x0
            HALT
        func:
            ADDI x10, x10, 3
            JALR x0, x1, 0
        )",
        [](CPU& cpu) {
            // func adds 3 → x10 = 10, then returns
            // x11 = x10 = 10
            bool ok = true;
            ok &= (cpu.getRegister(10) == 10);
            ok &= (cpu.getRegister(11) == 10);
            std::cout << "  x10=10? " << cpu.getRegister(10)
                      << "  x11=10? " << cpu.getRegister(11) << "\n";
            return ok;
        }
    });

    /* ---- 8. Fibonacci ------------------------------------------- */
    tests.push_back({
        "Fibonacci — First 10 numbers stored to memory",
        R"(
            ADDI x1, x0, 0
            ADDI x2, x0, 1
            ADDI x5, x0, 0
            ADDI x6, x0, 10
            SW   x1, 0(x5)
            ADDI x5, x5, 4
            SW   x2, 0(x5)
            ADDI x5, x5, 4
            ADDI x7, x0, 2
        fib_loop:
            ADD  x3, x1, x2
            SW   x3, 0(x5)
            ADD  x1, x2, x0
            ADD  x2, x3, x0
            ADDI x5, x5, 4
            ADDI x7, x7, 1
            BNE  x7, x6, fib_loop
            HALT
        )",
        [](CPU& cpu) {
            // fib: 0 1 1 2 3 5 8 13 21 34
            int expected[] = {0, 1, 1, 2, 3, 5, 8, 13, 21, 34};
            bool ok = true;
            std::cout << "  Fibonacci stored in memory: ";
            for (int i = 0; i < 10; ++i) {
                int32_t val = cpu.readDataMemory(i * 4);
                std::cout << val << " ";
                if (val != expected[i]) ok = false;
            }
            std::cout << "\n  Expected:                   0 1 1 2 3 5 8 13 21 34\n";
            return ok;
        }
    });

    /* ---- 9. LUI + ADDI (large constant) ------------------------- */
    tests.push_back({
        "LUI — Load Upper Immediate",
        R"(
            LUI  x1, 1
            ADDI x1, x1, 5
            HALT
        )",
        [](CPU& cpu) {
            // LUI x1, 1 → x1 = 1 << 12 = 4096
            // ADDI x1, x1, 5 → x1 = 4101
            bool ok = (cpu.getRegister(1) == 4101);
            std::cout << "  x1=4101? " << cpu.getRegister(1) << "\n";
            return ok;
        }
    });

    /* ---- 10. Shift operations ----------------------------------- */
    tests.push_back({
        "Shift Operations (SLL, SRL, SRA, SLLI, SRLI)",
        R"(
            ADDI x1, x0, 8
            ADDI x2, x0, 2
            SLL  x3, x1, x2
            SRL  x4, x1, x2
            SLLI x5, x1, 3
            SRLI x6, x1, 1
            ADDI x7, x0, -16
            SRAI x8, x7, 2
            HALT
        )",
        [](CPU& cpu) {
            bool ok = true;
            ok &= (cpu.getRegister(3) == 32);   // 8 << 2
            ok &= (cpu.getRegister(4) == 2);    // 8 >> 2
            ok &= (cpu.getRegister(5) == 64);   // 8 << 3
            ok &= (cpu.getRegister(6) == 4);    // 8 >> 1
            ok &= (cpu.getRegister(8) == -4);   // -16 >>> 2 (arith)
            std::cout << "  x3=32? " << cpu.getRegister(3)
                      << "  x4=2?  " << cpu.getRegister(4)
                      << "  x5=64? " << cpu.getRegister(5)
                      << "  x6=4?  " << cpu.getRegister(6)
                      << "  x8=-4? " << cpu.getRegister(8) << "\n";
            return ok;
        }
    });

    return tests;
}

/* ================================================================== */
/*  Main                                                              */
/* ================================================================== */

int main() {
    std::cout << R"(
    ╔═══════════════════════════════════════════════════════════════╗
    ║   5-STAGE RISC-V PIPELINE SIMULATOR — Test & Validation     ║
    ║   Stages: IF → ID → EX → MEM → WB                         ║
    ║   Features: Hazard Detection · Forwarding · Branch Pred.    ║
    ╚═══════════════════════════════════════════════════════════════╝
)" << std::endl;

    auto tests = buildTests();
    for (auto& t : tests) runTest(t);

    std::cout << "\n\n══════════════════════════════════════════\n"
              << "  FINAL RESULTS: " << passed << " passed, "
              << failed << " failed, " << (passed + failed) << " total\n"
              << "══════════════════════════════════════════\n\n";

    return (failed == 0) ? 0 : 1;
}
