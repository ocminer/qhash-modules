# QHash CPU-Only Implementation

This is a CPU-only port of the QHash quantum-inspired hash function, originally implemented using NVIDIA's custatevec (cuQuantum) library.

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
- No GPU or CUDA dependencies required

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

## Performance Notes

The CPU implementation iterates over 65,536 state amplitudes for each gate operation. For production use with high throughput requirements, consider:

1. **Multi-threading**: The quantum gates can be parallelized with OpenMP
2. **SIMD**: State vector operations can benefit from AVX2/AVX-512
3. **Memory layout**: Amplitude storage could be optimized for cache locality

## License

Same as the original QHash implementation.
