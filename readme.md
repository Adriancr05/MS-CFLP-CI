# MS-CFLP-CI

**Course:** Design and Analysis of Algorithms (Diseño y Análisis de Algoritmos)  
**University:** Universidad de La Laguna  
**Degree:** Computer Engineering (Grado en Ingeniería Informática)  
**Academic year:** 2025/2026  
**Date:** April 7, 2026

## Description

C++20 implementation of three algorithms for the **Multi-Source Capacitated Facility Location Problem with
Customer Incompatibilities (MS-CFLP-CI)**: decide which facilities to open and how to split every client's
demand among them, minimizing fixed opening costs plus transport costs, without exceeding capacities and
without serving two incompatible clients from the same facility.

| Algorithm | Description |
|-----------|-------------|
| `greedy`  | Opens the cheapest facilities until the total demand is covered (plus `slack` extra ones) and assigns every client to its cheapest compatible facilities. Deterministic. |
| `grasp`   | Randomized constructive phase with a Restricted Candidate List (facilities sorted by fixed cost per unit of capacity), followed by a local search (RVND by default). |
| `gvns`    | General VNS: shaking with `k` random shift moves and a VND with Reinforcement Learning (VND-RL) as improvement phase. |

The local searches use four neighborhood operators: shift, client swap, facility swap and incompatibility
elimination. Every solution returned by the program is checked to be feasible and its costs are recomputed
from scratch before being printed. The complete solution (open facilities and how every customer's demand is
split among them) is written to a file in the `output/` folder.

## Project structure

```
.
├── docs
│   ├── report                    # Report (PDF and LaTeX sources)
│   └── statement                 # Assignment statement and reference paper
├── include
│   ├── algorithm
│   │   ├── algorithm.h           # Abstract Algorithm interface
│   │   ├── alg_params.h          # Configurable parameters (struct alg_params)
│   │   ├── greedy_cflp.h
│   │   ├── grasp_cflp.h
│   │   ├── gvns_cflp.h
│   │   └── local_search.h        # Neighborhood operators, VND, RVND and VND-RL
│   ├── instance
│   │   ├── instance.h            # Abstract base class
│   │   └── cflp_instance.h       # MS-CFLP-CI instance (.dzn parser)
│   ├── solution
│   │   ├── solution.h            # Abstract base class
│   │   └── cflp_solution.h       # Open facilities, assignments and costs
│   └── utils
│       ├── chronometer.h         # Chronometer (microseconds)
│       ├── random.h              # Shared, seedable random number generator
│       └── tools.h               # Argument parsing and execution
├── src                           # Implementations (.cc) and main.cc
├── tests                         # Instances wlp01 to wlp20 (.dzn; wlp19 and wlp20 are zipped)
├── output                        # Solution files (created by the program)
├── old                           # Previous versions of the project
├── Makefile
└── readme.md
```

## Building

Requirements: `g++` with **C++20** support and `make`.

```bash
make          # builds the ./MS-CFLP-CI executable (objects in build/; edited headers trigger a rebuild)
make clean    # removes build/ and the executable
```

## Running

```bash
./MS-CFLP-CI <instance.dzn> [options]
./MS-CFLP-CI --help
```

### Options

Every parameter is stored in the `alg_params` struct (`include/algorithm/alg_params.h`), whose default values
are the ones used in the experiments. All of them can be changed from the command line, **without
recompiling**. Invalid values (negative numbers, text, probabilities outside [0, 1], unknown options, etc.)
are rejected with an error message.

| Long option      | Short  | Value                          | Default  | Description |
|------------------|--------|--------------------------------|----------|-------------|
| `--algorithm`    | `-alg` | `greedy` \| `grasp` \| `gvns`  | `gvns`   | Algorithm to run. `--greedy`, `--grasp` and `--gvns` are accepted as shortcuts. |
| `--seed`         | `-s`   | unsigned integer               | random   | Seed of the random number generator. The seed used is printed, so any run can be reproduced. |
| `--slack`        | `-sl`  | integer ≥ 0                    | `5`      | Extra facilities opened by the constructive phase (Greedy and GRASP) to handle incompatibilities. |
| `--iterations`   | `-it`  | integer ≥ 1                    | `1000`   | Iterations of the GRASP / GVNS main loop. |
| `--rcl`          | `-rcl` | integer ≥ 1                    | `10`     | Size of the GRASP Restricted Candidate List. |
| `--grasp-ls`     | `-gls` | `vnd` \| `rvnd` \| `vnd-rl`    | `rvnd`   | Improvement phase of GRASP. |
| `--kmax`         | `-k`   | integer ≥ 1                    | `3`      | Maximum shaking intensity of GVNS. |
| `--gvns-ls`      | `-vls` | `vnd` \| `rvnd` \| `vnd-rl`    | `vnd-rl` | Improvement phase of GVNS. |
| `--alpha`        | `-a`   | real in [0, 1]                 | `0.2`    | VND-RL learning rate: `Q ← Q + α·(reward − Q)`. |
| `--epsilon`      | `-e`   | real in [0, 1]                 | `0.1`    | VND-RL probability of exploring a random operator order. |
| `--initial-q`    | `-q`   | real                           | `0.5`    | VND-RL initial Q-value of every operator. |
| `--output`       | `-o`   | file name                      | `<instance>.out` | Name of the output file. It is always written inside the `output/` folder (any directory part of the name is ignored). |
| `--help`         | `-h`   |                                |          | Shows the help. |

### Examples

```bash
# GVNS with the default parameters
./MS-CFLP-CI tests/wlp01.dzn

# Greedy algorithm
./MS-CFLP-CI tests/wlp05.dzn -alg greedy

# GRASP with an RCL of size 5, 100 iterations, VND as local search and seed 7
./MS-CFLP-CI tests/wlp02.dzn -alg grasp -rcl 5 -it 100 -gls vnd -s 7

# GVNS with k_max = 2, 200 iterations and a more exploratory VND-RL
./MS-CFLP-CI tests/wlp03.dzn -alg gvns -k 2 -it 200 -a 0.3 -e 0.25

# Greedy algorithm writing the solution to output/greedy_wlp04.txt instead of output/wlp04.out
./MS-CFLP-CI tests/wlp04.dzn --greedy -o greedy_wlp04.txt
```

### Output

Every execution prints a summary in the terminal and writes the **complete solution** to a file in the
`output/` folder, which is created if it does not exist (it is relative to the directory the program is run
from). By default the file is named after the instance with the `.out` extension
(`tests/wlp01.dzn` → `output/wlp01.out`); the `--output` option sets a different name, and the file is still
written inside `output/`.

Terminal output (`./MS-CFLP-CI tests/wlp01.dzn -alg grasp -it 10 -s 1`):

```
Open facilities   : 29
Fixed Cost        : 16160
Transport Cost    : 16192
Total Cost        : 32352
Incompatibilities : 0 violated
Time (s)          : 0.476575
Seed              : 1
Output file       : output/wlp01.out
```

`Incompatibilities` is the number of incompatible client pairs sharing a facility, which is always 0 for a
feasible solution. `Seed` is printed for the randomized algorithms (GRASP and GVNS).

Output file (`output/wlp01.out`, shortened):

```
# MS-CFLP-CI solution. Facilities and customers are numbered from 1, as in the .dzn files.
Instance          : tests/wlp01.dzn
Algorithm         : GRASP
Parameters        : slack=5 seed=1 iterations=10 rcl=10 local_search=rvnd
Open facilities   : 29
Fixed Cost        : 16160
Transport Cost    : 16192
Total Cost        : 32352
Incompatibilities : 0 violated
Time (s)          : 0.476575

OPEN FACILITIES
# facility  fixed_cost  load/capacity  customers
         1         910       62/90             4
         3         350       40/40             3
         ...

ASSIGNMENT
# customer  demand  transport_cost  facility(units) ...
         1      18             252  21(18)
         2       9              27  45(9)
         ...
        15      17             110  19(16) 28(1)
         ...
```

The file has three parts:

1. **Header:** instance, algorithm, the parameters that affect that algorithm (so the run can be repeated
   exactly) and the same summary shown in the terminal.
2. **`OPEN FACILITIES`:** one line per open facility with its fixed cost, the units it serves compared with
   its capacity, and its number of customers.
3. **`ASSIGNMENT`:** one line per customer with its demand, its transport cost and how its demand is split
   among facilities: `19(16) 28(1)` means that customer 15 receives 16 units from facility 19 and 1 unit
   from facility 28.

Lines starting with `#` are comments, so the file is easy to parse.
