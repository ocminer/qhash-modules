#include "qhash.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <numbers>
#include <complex>
#include <vector>

// Standalone quantum simulation for debugging
class QSimDebug {
public:
    static const size_t nQubits = 16;
    static const size_t stateSize = 1ULL << nQubits;
    
    std::vector<std::complex<double>> stateVec;
    
    QSimDebug() : stateVec(stateSize) {
        initialize();
    }
    
    void initialize() {
        std::fill(stateVec.begin(), stateVec.end(), std::complex<double>(0.0, 0.0));
        stateVec[0] = std::complex<double>(1.0, 0.0);
    }
    
    void applyRY(size_t qubit, double angle) {
        // custatevec uses exp(i * theta * Y), which gives matrix:
        // [cos(θ)   sin(θ)]
        // [-sin(θ)  cos(θ)]
        const double cosA = std::cos(angle);
        const double sinA = std::sin(angle);
        const size_t stride = 1ULL << qubit;

        for (size_t i = 0; i < stateSize; i += 2 * stride) {
            for (size_t j = 0; j < stride; ++j) {
                const size_t idx0 = i + j;
                const size_t idx1 = i + j + stride;
                const auto a0 = stateVec[idx0];
                const auto a1 = stateVec[idx1];
                stateVec[idx0] = cosA * a0 + sinA * a1;
                stateVec[idx1] = -sinA * a0 + cosA * a1;
            }
        }
    }
    
    void applyRZ(size_t qubit, double angle) {
        // custatevec uses exp(i * theta * Z), which gives:
        // |0⟩ → exp(i*θ) |0⟩
        // |1⟩ → exp(-i*θ) |1⟩
        const std::complex<double> phase0(std::cos(angle),  std::sin(angle));
        const std::complex<double> phase1(std::cos(angle), -std::sin(angle));
        const size_t stride = 1ULL << qubit;

        for (size_t i = 0; i < stateSize; i += 2 * stride) {
            for (size_t j = 0; j < stride; ++j) {
                const size_t idx0 = i + j;
                const size_t idx1 = i + j + stride;
                stateVec[idx0] *= phase0;
                stateVec[idx1] *= phase1;
            }
        }
    }
    
    void applyCNOT(size_t control, size_t target) {
        const size_t controlMask = 1ULL << control;
        const size_t targetMask = 1ULL << target;

        for (size_t i = 0; i < stateSize; ++i) {
            if ((i & controlMask) && !(i & targetMask)) {
                const size_t j = i | targetMask;
                std::swap(stateVec[i], stateVec[j]);
            }
        }
    }
    
    double getExpectationZ(size_t qubit) {
        double exp = 0.0;
        const size_t mask = 1ULL << qubit;
        for (size_t k = 0; k < stateSize; ++k) {
            double prob = std::norm(stateVec[k]);
            if (k & mask) {
                exp -= prob;
            } else {
                exp += prob;
            }
        }
        return exp;
    }
    
    void printState(const char* label, int maxStates = 8) {
        printf("%s:\n", label);
        for (int i = 0; i < maxStates; i++) {
            if (std::abs(stateVec[i]) > 1e-10) {
                printf("  |%d> = (%.10f, %.10f)\n", i, stateVec[i].real(), stateVec[i].imag());
            }
        }
        printf("  Z_0 = %.15f\n", getExpectationZ(0));
        printf("  Z_1 = %.15f\n", getExpectationZ(1));
        printf("\n");
    }
};

int main() {
    printf("=== Step-by-step CPU Quantum Debug ===\n\n");
    
    // Compute the nibbles for "Hello, QHash!"
    CSHA256 sha;
    const char* testData = "Hello, QHash!";
    sha.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    std::array<unsigned char, 32> inHash;
    sha.Finalize(inHash.data());
    auto nibbles = splitNibbles(inHash);
    
    uint32_t nTime = 1700000000;
    
    QSimDebug sim;
    
    sim.printState("Initial state");
    
    // Apply first few gates of layer 0
    printf("=== Layer 0 ===\n\n");
    
    // Qubit 0: RY then RZ
    {
        double ryAngle = -(2 * nibbles[0] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("Applying RY(qubit=0, angle=%.10f) [data=%d]\n", ryAngle, nibbles[0]);
        sim.applyRY(0, ryAngle);
        sim.printState("After RY on qubit 0");
        
        double rzAngle = -(2 * nibbles[16] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("Applying RZ(qubit=0, angle=%.10f) [data=%d]\n", rzAngle, nibbles[16]);
        sim.applyRZ(0, rzAngle);
        sim.printState("After RZ on qubit 0");
    }
    
    // Qubit 1: RY then RZ
    {
        double ryAngle = -(2 * nibbles[1] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("Applying RY(qubit=1, angle=%.10f) [data=%d]\n", ryAngle, nibbles[1]);
        sim.applyRY(1, ryAngle);
        sim.printState("After RY on qubit 1");
        
        double rzAngle = -(2 * nibbles[17] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("Applying RZ(qubit=1, angle=%.10f) [data=%d]\n", rzAngle, nibbles[17]);
        sim.applyRZ(1, rzAngle);
        sim.printState("After RZ on qubit 1");
    }
    
    // Apply remaining qubits 2-15 silently
    for (size_t i = 2; i < 16; i++) {
        double ryAngle = -(2 * nibbles[i] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRY(i, ryAngle);
        double rzAngle = -(2 * nibbles[16 + i] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRZ(i, rzAngle);
    }
    printf("Applied RY/RZ to qubits 2-15\n");
    sim.printState("After all RY/RZ in layer 0");
    
    // Apply CNOTs
    printf("Applying CNOTs: ");
    for (size_t i = 0; i < 15; i++) {
        printf("CNOT(%zu,%zu) ", i, i+1);
        sim.applyCNOT(i, i + 1);
    }
    printf("\n");
    sim.printState("After all CNOTs in layer 0");
    
    // Layer 1
    printf("=== Layer 1 ===\n\n");
    for (size_t i = 0; i < 16; i++) {
        int dataIdxRY = (2 * 1 * 16 + i) % 64;
        int dataIdxRZ = ((2 * 1 + 1) * 16 + i) % 64;
        double ryAngle = -(2 * nibbles[dataIdxRY] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRY(i, ryAngle);
        double rzAngle = -(2 * nibbles[dataIdxRZ] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRZ(i, rzAngle);
    }
    printf("Applied RY/RZ to all qubits\n");
    
    for (size_t i = 0; i < 15; i++) {
        sim.applyCNOT(i, i + 1);
    }
    printf("Applied all CNOTs\n\n");
    
    printf("=== Final Expectations ===\n");
    for (int i = 0; i < 16; i++) {
        printf("  Z_%d = %.15f\n", i, sim.getExpectationZ(i));
    }
    
    return 0;
}
