# RiskWise: step-by-step guide (Group 15: Haris Shabbir, Muhammad Bin Zahid Gul)

## The idea in plain words
You own a mix of assets and ask: "How much could I lose?" The program imagines millions of
possible futures, records the loss in each, and looks at the bad end.
- **VaR 95%**: 95% of futures lose less than this amount.
- **Expected shortfall**: the average loss in the worst futures (VaR and beyond).
- **Expected loss**: the average over all futures. Negative means a gain.

## Step 1: Set up (Ubuntu, or WSL on Windows)
    sudo apt update && sudo apt install build-essential openmpi-bin libopenmpi-dev python3-flask

## Step 2: Build, test, run (inside the riskwise folder)
    make
    python3 test.py
    python3 app.py        # open http://127.0.0.1:5000

## Step 3: Requirements and design (phase 1)
User stories: as an investor I can enter assets, run a simulation, see VaR, expected loss,
a histogram and price charts, and save a PDF.

    Browser -> app.py (Flask) -> mpirun engine (C + MPI) -> JSON -> charts

Storage: none; each run is independent. The page sketch is: input form, VaR, two charts.

## Step 4: How the maths works
For each asset: end = start * exp((mu - sigma^2/2)*T + sigma*sqrt(T)*Z), with T = days/252.
Z is a normal random number (Box-Muller). Loss = start value - total end value.
Assumption to state in the report: assets move independently (no correlation).

## Step 5: How the code works
| File | Job | Phase |
|---|---|---|
| risk.h | random numbers, one path, final statistics | 2, 3 |
| serial.c | one loop over all paths | 2 |
| engine.c | the same loop split across processes | 3 |
| app.py, index.html | user interface | 4 |
| test.py | correctness and bad input | 5 |
| bench.py | speedup and efficiency | 6 |

In engine.c: rank 0 reads input, `MPI_Bcast` shares it, each rank takes paths
N*r/p to N*(r+1)/p, `MPI_Ireduce` adds the sums and histograms, `MPI_Waitall` waits.

**Why any process count gives the same answer:** path number i always uses the same counters,
whichever process runs it. Money is summed as whole cents and the histogram as integers, so
the order of addition does not matter. (The interval width may differ in the last decimals.)

## Step 6: Performance (phase 6)
    python3 bench.py > results.csv
Graph speedup and efficiency against processes. speedup = T1/Tp, efficiency = speedup/p.
Explain from your own numbers: process start-up is not timed, the histogram reduce is a fixed
communication cost (it matters more for small N), and more processes than cores stops helping.

## Step 7: Release and viva (phases 5 and 7)
Put the folder in Git with both of you committing. The test output is the base of the test report.

Suggested split (both must understand everything): Haris takes engine.c and risk.h,
Muhammad takes app.py, the page and testing. Then each explains their part to the other.

- *Why Monte Carlo suits parallel computing?* Paths are independent.
- *Why not rand()?* Separate processes could repeat or overlap streams, and results would change with p.
- *Why Reduce and not Send/Recv?* It is shorter and MPI combines the data in an efficient tree.
- *Why a histogram instead of sorting?* Fixed memory, and only counts are sent. VaR is accurate to
  one bin (0.001% of the portfolio value).
- *Bcast of a struct as bytes?* Fine when all machines have the same architecture.
