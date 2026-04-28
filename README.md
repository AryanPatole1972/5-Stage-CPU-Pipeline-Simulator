# 5-Stage RISC-V Pipeline Simulator

A cycle-accurate, functional simulator of a **5-stage pipelined RISC-V (RV32I)** processor written in modern C++17.

## Architecture Overview

```
┌──────┐   ┌──────┐   ┌──────┐   ┌──────┐   ┌──────┐
│  IF  │──▶│  ID  │──▶│  EX  │──▶│ MEM  │──▶│  WB  │
└──────┘   └──────┘   └──────┘   └──────┘   └──────┘
   │           │           │          │          │
   │  IF/ID    │  ID/EX    │  EX/MEM  │  MEM/WB  │
   │  Latch    │  Latch    │  Latch   │  Latch   │
   │           │           │          │          │
   │    ┌──────────────────┘          │          │
   │    │  Forwarding Unit            │          │
   │    │  (EX→EX, MEM→EX)           │          │
   │    └─────────────────────────────┘          │
   │                                             │
   │    ┌────────────────────────────────────┐   │
   │    │     Hazard Detection Unit          │   │
   │    │  (load-use stall, branch flush)    │   │
   │    └────────────────────────────────────┘   │
   │                                             │
   └─── Branch Predictor (2-bit + BTB) ─────────┘
```

## Features

| Feature | Implementation |
|---|---|
| **Pipeline Stages** | IF → ID → EX → MEM → WB |
| **ISA** | RV32I subset (R/I/S/B/U/J types) |
| **Register File** | 32 × 32-bit registers, x0 hardwired to 0 |
| **Memory** | Separate instruction & data memory (Harvard) |
| **Hazard Detection** | Load-use stall (1-cycle bubble insertion) |
| **Data Forwarding** | EX→EX and MEM→EX with proper priority |
| **Branch Prediction** | 2-bit saturating counter + Branch Target Buffer |
| **Control Hazards** | Flush on misprediction |
| **Assembler** | Built-in 2-pass assembler with label support |

## Supported Instructions

### R-Type
`ADD`, `SUB`, `AND`, `OR`, `XOR`, `SLL`, `SRL`, `SRA`, `SLT`, `SLTU`

### I-Type
`ADDI`, `ANDI`, `ORI`, `XORI`, `SLTI`, `SLTIU`, `SLLI`, `SRLI`, `SRAI`

### Load/Store
`LW`, `LH`, `LB`, `SW`, `SH`, `SB`

### Branch
`BEQ`, `BNE`, `BLT`, `BGE`, `BLTU`, `BGEU`

### Upper Immediate
`LUI`, `AUIPC`

### Jump
`JAL`, `JALR`

### Special
`NOP`, `HALT`

## Project Structure

```
5-Stage CPU Pipeline Simulator/
├── include/
│   ├── common.h            # Enums, constants, type definitions
│   ├── instruction.h       # Decoded instruction struct & decoder
│   ├── register_file.h     # 32-entry register file
│   ├── memory.h            # Instruction & data memory
│   ├── pipeline_regs.h     # IF/ID, ID/EX, EX/MEM, MEM/WB latches
│   ├── hazard_unit.h       # Hazard detection & stall/flush logic
│   ├── forwarding_unit.h   # Data forwarding resolution
│   ├── branch_predictor.h  # 2-bit counter + BTB
│   ├── assembler.h         # Text assembly → machine code
│   └── cpu.h               # Top-level CPU class
├── src/
│   ├── instruction.cpp     # RISC-V instruction decoder
│   ├── register_file.cpp   # Register read/write logic
│   ├── memory.cpp          # Byte-addressed memory model
│   ├── hazard_unit.cpp     # Load-use & control hazard detection
│   ├── forwarding_unit.cpp # EX-EX / MEM-EX forwarding
│   ├── branch_predictor.cpp# Branch prediction & BTB update
│   ├── assembler.cpp       # Two-pass assembler with labels
│   ├── cpu.cpp             # 5-stage pipeline execution engine
│   └── main.cpp            # Test driver with validation cases
├── Makefile                # Build system
└── README.md               # This file
```

## Build & Run

### Prerequisites
- **g++** with C++17 support (GCC 7+ or Clang 5+)
- **make**
- Linux/macOS (or WSL on Windows)

### Commands

```bash
# Build the simulator
make

# Build and run all test cases
make run

# Build with debug symbols (for GDB)
make debug

# Clean build artifacts
make clean
```

### Debugging with GDB

```bash
make debug
gdb ./build/pipeline_sim

# Useful GDB commands:
(gdb) break CPU::step          # Break at each pipeline cycle
(gdb) break CPU::stageEX       # Break at Execute stage
(gdb) run                      # Start execution
(gdb) print regFile_.dump()    # Inspect register file
(gdb) print cycleCount_        # Current cycle number
```

## Test Cases

The simulator includes **10 structured test cases** that validate correctness across all pipeline features:

| # | Test | Validates |
|---|------|-----------|
| 1 | Basic Arithmetic | ADD, SUB, AND, OR, XOR with ADDI |
| 2 | Load / Store | SW → LW round-trip, memory correctness |
| 3 | EX-EX Forwarding | Back-to-back dependent instructions |
| 4 | Load-Use Stall | LW followed by dependent ADDI |
| 5 | Branch (BEQ/BNE) | Taken/not-taken control flow |
| 6 | Loop (Sum 1..10) | Repeated BNE, accumulator pattern |
| 7 | JAL / JALR | Function call and return |
| 8 | Fibonacci | Complex loop with memory stores |
| 9 | LUI | Large constant construction |
| 10 | Shifts | SLL, SRL, SRA, SLLI, SRLI, SRAI |

## Pipeline Statistics

After each test, the simulator reports:
- **Total Cycles** and **Instructions Completed**
- **CPI** (Cycles Per Instruction)
- **Pipeline Stalls** (load-use hazards)
- **Data Forwards** (EX→EX, MEM→EX)
- **Branch Predictions** and **Accuracy %**

## Technologies

- **C++17** — Modern C++ with OOP design
- **Makefile** — Build automation
- **Linux / GDB** — Debug-ready build target
- **No external dependencies** — pure standard library

## Design Principles

1. **OOP Encapsulation**: Each hardware unit (register file, ALU, memory, hazard unit, forwarding unit, branch predictor) is a separate class.
2. **Cycle-Accurate**: Pipeline registers are double-buffered (current/next) for correct simultaneous stage execution.
3. **Coverage-Driven Validation**: Test cases are structured to exercise specific pipeline features and corner cases, analogous to coverage-driven verification in hardware design.

## License

MIT License — Educational project for CPU architecture study.
