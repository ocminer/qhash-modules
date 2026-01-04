#ifndef QUBITCOIN_CRYPTO_QHASH_H
#define QUBITCOIN_CRYPTO_QHASH_H

#include "crypto/fpm/fixed.hpp"
#include "crypto/sha256.h"
#include <array>
#include <complex>
#include <cstdint>
#include <vector>

class QHash
{
private:
    const uint32_t nTime;
    CSHA256 ctx;
    std::vector<std::complex<double>> stateVec;

    static const size_t nQubits = 16;
    static const size_t nLayers = 2;
    static const size_t stateSize = 1ULL << nQubits; // 2^16 = 65536

    using fixedFloat = fpm::fixed<int16_t, int32_t, 15>;

    std::array<double, nQubits> runSimulation(const std::array<unsigned char, 2 * CSHA256::OUTPUT_SIZE>& data);
    void runCircuit(const std::array<unsigned char, 2 * CSHA256::OUTPUT_SIZE>& data);
    std::array<double, nQubits> getExpectations();

    // Quantum gate operations
    void initializeStateVector();
    void applyRY(size_t qubit, double angle);
    void applyRZ(size_t qubit, double angle);
    void applyCNOT(size_t control, size_t target);

public:
    static const size_t OUTPUT_SIZE = CSHA256::OUTPUT_SIZE;

    explicit QHash(uint32_t nTime);
    QHash& Write(const unsigned char* data, size_t len);
    void Finalize(unsigned char hash[OUTPUT_SIZE]);
    QHash& Reset();
    ~QHash() = default;
    
    // Debug: run circuit and return expectations without finalizing
    std::array<double, nQubits> debugRunCircuit(const std::array<unsigned char, 2 * CSHA256::OUTPUT_SIZE>& data) {
        initializeStateVector();
        return runSimulation(data);
    }
    
    // Debug: get raw state vector
    const std::vector<std::complex<double>>& getStateVec() const { return stateVec; }
};

template <size_t N>
std::array<unsigned char, 2 * N> splitNibbles(const std::array<unsigned char, N>& input)
{
    std::array<unsigned char, 2 * N> output;
    static const unsigned char nibbleMask = 0xF;
    for (size_t i = 0; i < N; ++i) {
        output[2 * i] = (input[i] >> 4) & nibbleMask;
        output[2 * i + 1] = input[i] & nibbleMask;
    }
    return output;
}

#endif
