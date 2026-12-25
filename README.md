## Overview

This project simulates and compares Slotted ALOHA and
Priority-Based TDMA in an autonomous port network.

The network consists of 10 AGVs and 2 crane control
units sharing a single wireless channel.

Both protocols are evaluated under low, medium,
and high traffic conditions using identical packet
arrival tables.

## Project Structure

- `sim.c`: Simulation, protocol implementations and tests.
- `config.h`: Simulation parameters and random seeds.
- `Makefile`: Build instructions.
- `results/results.csv`: Results of the six experiments.
- `plots/plot_results.py`: Performance visualization script.
- `plots/`: Generated graphs.

## Requirements

- C11 compatible C compiler
- Make
- Python 3
- Matplotlib

## Build and Run

Compile the simulation:

```bash
make
```

Run the simulation:

```bash
./sim
```

Remove the compiled executable:

```bash
make clean
```

## Generate Plots

Install Matplotlib if necessary:

```bash
python3 -m pip install matplotlib
```

Generate the performance comparison graphs:

```bash
python3 plots/plot_results.py
```

## Reproducibility

The arrival seed is 150240082.
The ALOHA transmission seed is 150240083.

The same arrival table is used for both protocols
under each traffic condition.

Exact random sequences may differ between platforms
with different C library implementations.

## Validation

The simulation includes:

- Deterministic six-slot ALOHA test.
- Packet conservation invariant.
- Slot conservation invariant.
- Empty queue test.
- Same-slot delivery delay test.

## Output

The six simulation results are saved to:

`results/results.csv`

The performance plots are saved in the `plots/` directory.