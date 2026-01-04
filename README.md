# QHash - Quantum-Inspired Hash Function

[![License: PolyForm Noncommercial](https://img.shields.io/badge/License-PolyForm%20Noncommercial-blue.svg)](LICENSE)

QHash is a quantum-inspired cryptographic hash function that simulates a 16-qubit variational quantum circuit to produce 256-bit hash outputs. Originally developed for the QuBitcoin project, this repository provides multiple implementations optimized for different hardware configurations.

## Table of Contents

- [Overview](#overview)
- [How It Works](#how-it-works)
- [Implementations](#implementations)
  - [GPU (CUDA/cuQuantum)](#gpu-cudacuquantum)
  - [CPU (Single-threaded)](#cpu-single-threaded)
  - [CPU-MP (OpenMP Multi-threaded)](#cpu-mp-openmp-multi-threaded)
- [Performance Comparison](#performance-comparison)
- [Building](#building)
- [API Reference](#api-reference)
- [Integration Examples](#integration-examples)
- [Technical Details](#technical-details)
- [License](#license)
- [Credits](#credits)

---

## Overview

QHash combines classical SHA-256 hashing with quantum circuit simulation to create a unique proof-of-work hash function. The algorithm:

1. Computes SHA-256 of the input data
2. Uses the hash bytes as rotation parameters for quantum gates
3. Simulates a variational quantum circuit with 16 qubits
4. Measures Pauli-Z expectation values
5. Combines expectations with original hash via SHA-256 to produce final output

This creates a hash function that is computationally intensive (due to quantum simulation) while remaining deterministic and verifiable.

## How It Works

### Quantum Circuit Structure

```
Input → SHA-256 → [Nibble Extraction] → Quantum Circuit → [Expectations] → SHA-256 → Output
                                              ↓
                                    ┌─────────────────┐
                                    │  16 Qubits      │
                                    │  2 Layers of:   │
                                    │  - RY rotations │
                                    │  - RZ rotations │
                                    │  - CNOT gates   │
                                    └─────────────────┘
```

### State Vector

The quantum state is represented as a complex vector of 2^16 = 65,536 amplitudes:

```
|ψ⟩ = Σ αᵢ|i⟩  where i ∈ {0, 1, ..., 65535}
```

### Gate Operations

| Gate | Operation | Matrix |
|------|-----------|--------|
| RY(θ) | Y-axis Pauli rotation | `[[cos(θ), sin(θ)], [-sin(θ), cos(θ)]]` |
| RZ(θ) | Z-axis Pauli rotation | `[[e^(iθ), 0], [0, e^(-iθ)]]` |
| CNOT | Controlled-NOT | Flips target if control is \|1⟩ |

**Note:** This implementation uses the custatevec convention `exp(i·θ·P)` rather than the standard quantum gate convention `exp(-i·θ/2·P)`.

---

## Implementations

### GPU (CUDA/cuQuantum)

**Branch:** `main` or `gpu`

The reference implementation using NVIDIA's custatevec library from the cuQuantum SDK. Leverages GPU parallelism for maximum throughput.

#### Requirements
- NVIDIA GPU (Compute Capability 7.0+)
- CUDA Toolkit 11.x or 12.x
- cuQuantum SDK (custatevec)

#### Best For
- High-throughput mining operations
- Production pool servers with GPU infrastructure
- Maximum hash rate requirements

#### Build
```bash
# Adjust CUDA_PATH and CUQUANTUM_PATH in Makefile if needed
make
```

---

### CPU (Single-threaded)

**Branch:** `cpu`

Pure C++ implementation with no external dependencies beyond the standard library. Portable across all platforms with a C++20 compiler.

#### Requirements
- C++20 compiler (GCC 10+, Clang 12+, MSVC 2019+)
- No GPU required
- No additional libraries

#### Best For
- Development and testing
- Platforms without GPU support
- Embedded systems
- Hash verification
- Low-volume operations

#### Build
```bash
make
```

---

### CPU-MP (OpenMP Multi-threaded)

**Branch:** `cpu-mp`

OpenMP-parallelized implementation that scales across multiple CPU cores. Provides significant speedup over single-threaded version on multi-core systems.

#### Requirements
- C++20 compiler with OpenMP support
- Multi-core CPU (scales with core count)
- No GPU required

#### Best For
- Production environments without GPU
- Multi-core server deployments
- Mining pool validation nodes
- Balanced performance/portability

#### Build
```bash
make
```

#### Thread Configuration
```bash
# Set thread count (defaults to all available cores)
export OMP_NUM_THREADS=8
./your_application
```

Or programmatically:
```cpp
#include <omp.h>
omp_set_num_threads(8);
```

---

## Performance Comparison

| Implementation | Relative Speed | Hardware Required | Use Case |
|----------------|----------------|-------------------|----------|
| GPU (cuQuantum) | ~100-1000x | NVIDIA GPU + CUDA | Production mining |
| CPU-MP (OpenMP) | ~4-16x | Multi-core CPU | Pool validation |
| CPU (Single) | 1x (baseline) | Any CPU | Testing/verification |

*Actual performance varies based on specific hardware configuration.*

### Factors Affecting Performance

- **GPU:** CUDA cores, memory bandwidth, compute capability
- **CPU-MP:** Core count, cache size, memory bandwidth
- **CPU:** Single-core clock speed, cache size

---

## Building

### Quick Start

```bash
# Clone the repository
git clone https://github.com/user/qhash.git
cd qhash

# Checkout desired branch
git checkout cpu-mp  # or: cpu, gpu

# Build
make

# Test
./test_qhash
```

### Build Options

#### GPU Build
```makefile
# Makefile variables to adjust:
CUDA_PATH = /usr/local/cuda
CUQUANTUM_PATH = /usr/local/cuquantum
NVCC_FLAGS = -arch=sm_120  # Adjust for your GPU
```

#### CPU/CPU-MP Build
```makefile
CXX = g++
CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -fopenmp  # -fopenmp for CPU-MP only
```

---

## API Reference

All implementations share the same public API:

### Class: `QHash`

```cpp
class QHash {
public:
    static const size_t OUTPUT_SIZE = 32;  // 256-bit output
    
    explicit QHash(uint32_t nTime);
    QHash& Write(const unsigned char* data, size_t len);
    void Finalize(unsigned char hash[OUTPUT_SIZE]);
    QHash& Reset();
    ~QHash();
};
```

### Constructor

```cpp
QHash(uint32_t nTime)
```

Creates a new QHash instance. The `nTime` parameter is a Unix timestamp that affects the circuit behavior (threshold at 1758762000).

### Write

```cpp
QHash& Write(const unsigned char* data, size_t len)
```

Feeds data into the hasher. Can be called multiple times for streaming input. Returns `*this` for method chaining.

### Finalize

```cpp
void Finalize(unsigned char hash[OUTPUT_SIZE])
```

Computes the final 32-byte (256-bit) hash and writes it to the provided buffer.

### Reset

```cpp
QHash& Reset()
```

Resets the hasher state for reuse. More efficient than creating a new instance.

---

## Integration Examples

### Basic Usage

```cpp
#include "qhash.h"
#include <cstring>

int main() {
    const char* data = "Hello, World!";
    unsigned char hash[QHash::OUTPUT_SIZE];
    
    QHash hasher(1700000000);  // nTime parameter
    hasher.Write(reinterpret_cast<const unsigned char*>(data), strlen(data));
    hasher.Finalize(hash);
    
    // hash now contains the 32-byte result
    return 0;
}
```

### Streaming Input

```cpp
QHash hasher(nTime);

// Feed data in chunks
hasher.Write(header, header_len);
hasher.Write(payload, payload_len);
hasher.Write(footer, footer_len);

hasher.Finalize(hash);
```

### Reusing Hasher

```cpp
QHash hasher(nTime);

for (const auto& block : blocks) {
    hasher.Write(block.data(), block.size());
    hasher.Finalize(hash);
    process(hash);
    hasher.Reset();  // Reuse for next iteration
}
```

### Node.js Native Addon (N-API)

```cpp
#include <napi.h>
#include "qhash.h"

Napi::Value HashData(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    Napi::Buffer<unsigned char> input = info[0].As<Napi::Buffer<unsigned char>>();
    uint32_t nTime = info[1].As<Napi::Number>().Uint32Value();
    
    unsigned char hash[QHash::OUTPUT_SIZE];
    
    QHash hasher(nTime);
    hasher.Write(input.Data(), input.Length());
    hasher.Finalize(hash);
    
    return Napi::Buffer<unsigned char>::Copy(env, hash, QHash::OUTPUT_SIZE);
}
```

### CMake Integration

```cmake
add_library(qhash STATIC
    qhash.cpp
    crypto/sha256.cpp
)

target_include_directories(qhash PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(qhash PUBLIC cxx_std_20)

# For CPU-MP version:
find_package(OpenMP REQUIRED)
target_link_libraries(qhash PUBLIC OpenMP::OpenMP_CXX)
```

---

## Technical Details

### Hash Verification

All implementations produce identical outputs for the same inputs:

```
Input: "Hello, QHash!"
nTime: 1700000000
Output: 21efada6af1e6abfcb868ca1e78586d08350bf73a41f69a7ee44467bebb9fbc7

Input: "Hello, QHash!"
nTime: 1760000000
Output: 6e63471df548385de4543fe134f744ff1131f9a1d51f4aed3be9aa9d2a3196f9
```

### Memory Requirements

- **State Vector:** 65,536 × 16 bytes = 1 MB (complex<double>)
- **GPU:** Additional VRAM for custatevec workspace
- **CPU/CPU-MP:** Stack allocation, minimal heap usage

### Thread Safety

- Individual `QHash` instances are **not thread-safe**
- Create separate instances for concurrent hashing
- The OpenMP parallelization is internal to each hash operation

### Numerical Precision

- Uses `double` precision (64-bit) floating-point
- Fixed-point conversion (Q15) for expectation values
- Deterministic across platforms with IEEE 754 compliance

---

## File Structure

```
qhash/
├── qhash.h              # Public header
├── qhash.cpp            # Implementation (varies by branch)
├── test_qhash.cpp       # Test program
├── Makefile             # Build configuration
├── README.md            # This file
├── LICENSE              # License terms
├── crypto/
│   ├── sha256.cpp       # SHA-256 implementation
│   ├── sha256.h
│   ├── common.h         # Endian utilities
│   └── fpm/             # Fixed-point math library
│       ├── fixed.hpp
│       └── math.hpp
├── compat/
│   └── endian.h         # Portable endian conversion
└── config/
    └── bitcoin-config.h # Build configuration
```

---

## License

This project is licensed under the **PolyForm Noncommercial License 1.0.0**.

### You ARE permitted to:

- Use for personal, educational, and research purposes
- Modify and create derivative works
- Distribute copies and modifications
- Use in non-commercial open source projects

### You are NOT permitted to:

- Use for commercial purposes
- Sell or offer paid services using this software
- Use in commercial mining operations without a separate license

### Attribution Required

If you use QHash in any publicly accessible project, service, or publication, you **must** provide clear attribution:

```
QHash - Quantum-Inspired Hash Function
Copyright (c) 2024-2025 Suprnova / ocminer
https://github.com/user/qhash
```

### Commercial Licensing

For commercial use, mining pool operations, or enterprise deployments, please contact:
- **Email:** [admin at suprnova.cc]
- **GitHub:** [@ocminer](https://github.com/ocminer)

See [LICENSE](LICENSE) for full terms.

---

## Credits

### Authors

- **ocminer / Suprnova** - Original implementation, CUDA version, project maintainer

### Dependencies

- **SHA-256** - Based on Bitcoin Core's implementation (MIT License)
- **fpm** - Fixed-point math library (MIT License)
- **cuQuantum** - NVIDIA's quantum simulation library (GPU version only)

### Acknowledgments

- QuBitcoin project for the original concept
- NVIDIA for the custatevec library
- The Bitcoin Core developers for the SHA-256 implementation

---

## Support

- **Issues:** [GitHub Issues](https://github.com/user/qhash/issues)
- **Discussions:** [GitHub Discussions](https://github.com/user/qhash/discussions)
- **Pool:** [Suprnova Mining Pools](https://qtc.suprnova.cc)

---

## Changelog

### v1.0.0 (2025-01-03)

- Initial public release
- GPU implementation (CUDA/cuQuantum)
- CPU implementation (single-threaded)
- CPU-MP implementation (OpenMP multi-threaded)
- Full API documentation
- Test suite

---

