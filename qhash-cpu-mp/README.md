# QHash CPU-Only Implementation (OpenMP Parallelized)

This is a CPU-only port of the QHash quantum-inspired hash function, originally implemented using NVIDIA's custatevec (cuQuantum) library. This version uses **OpenMP** for multi-threaded parallelization.

## Overview

QHash simulates a 16-qubit variational quantum circuit that transforms SHA256 hash outputs into a quantum state, measures Pauli Z expectations, and combines them with another SHA256 hash to produce the final output.

The circuit structure:
- 16 qubits (2^16 = 65,536 complex amplitudes)
- 2 layers of parametric gates:
  - Pauli Y rotation gates (parameters from input data)
  - Pauli Z rotation gates (parameters from input data)
  - CNOT entangling gates between adjacent qubits
- Pauli Z expectation measurements on all qubits

**Important:** This implementation uses the custatevec convention for Pauli rotations:
- `exp(i·θ·Y)` instead of the standard quantum gate `exp(-i·θ/2·Y)`
- `exp(i·θ·Z)` instead of the standard quantum gate `exp(-i·θ/2·Z)`

## Building

```bash
make
```

This produces:
- `libqhash.a` - Static library
- `test_qhash` - Test program

## Requirements

- C++20 compiler (GCC 10+ or Clang 12+)
- OpenMP support (included in GCC by default)
- No GPU or CUDA dependencies required

## Thread Control

Set the number of threads via environment variable:
```bash
export OMP_NUM_THREADS=8
./test_qhash
```

Or programmatically:
```cpp
#include <omp.h>
omp_set_num_threads(8);
```

## Usage

```cpp
#include "qhash.h"

// Create hasher with timestamp
QHash hasher(nTime);

// Write data (like SHA256)
hasher.Write(data, length);

// Finalize to get 32-byte hash
unsigned char hash[QHash::OUTPUT_SIZE];
hasher.Finalize(hash);

// Optionally reset for reuse
hasher.Reset();
```

## API

### `QHash(uint32_t nTime)`
Constructor. The `nTime` parameter affects circuit behavior (threshold at 1758762000).

### `QHash& Write(const unsigned char* data, size_t len)`
Write data to be hashed. Can be called multiple times.

### `void Finalize(unsigned char hash[OUTPUT_SIZE])`
Compute the final 32-byte hash.

### `QHash& Reset()`
Reset the hasher state for reuse.

## Verification

This implementation produces **identical** outputs to the CUDA/custatevec version:

```
QHash of 'Hello, QHash!' (nTime=1700000000):
21efada6af1e6abfcb868ca1e78586d08350bf73a41f69a7ee44467bebb9fbc7

QHash of 'Hello, QHash!' (nTime=1760000000):
6e63471df548385de4543fe134f744ff1131f9a1d51f4aed3be9aa9d2a3196f9
```

## Performance

Parallelized operations:
- `applyRY()` - Y-axis Pauli rotation
- `applyRZ()` - Z-axis Pauli rotation  
- `applyCNOT()` - Controlled-NOT gate
- `getExpectations()` - Pauli Z expectation values

Each operation parallelizes across the 65,536 state vector amplitudes.

## License

Same as the original QHash implementation.
