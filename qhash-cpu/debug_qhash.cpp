#include "qhash.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <numbers>

// Expose internals for debugging
class QHashDebug : public QHash {
public:
    using QHash::QHash;
    
    void debugRun(const unsigned char* inputData, size_t len) {
        // First, compute SHA256 of input
        CSHA256 sha;
        sha.Write(inputData, len);
        std::array<unsigned char, 32> inHash;
        sha.Finalize(inHash.data());
        
        printf("Input SHA256: ");
        for (int i = 0; i < 32; i++) printf("%02x", inHash[i]);
        printf("\n");
        
        // Split into nibbles
        auto nibbles = splitNibbles(inHash);
        printf("First 16 nibbles: ");
        for (int i = 0; i < 16; i++) printf("%d ", nibbles[i]);
        printf("\n");
        
        // Now we need to manually run the circuit with debug output
        // This requires access to the state vector
    }
};

void printHash(const unsigned char* hash, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

int main() {
    const char* testData = "Hello, QHash!";
    unsigned char hash[QHash::OUTPUT_SIZE];

    printf("=== CPU QHash Debug ===\n\n");

    // First, let's manually compute the SHA256 and nibbles
    CSHA256 sha;
    sha.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    std::array<unsigned char, 32> inHash;
    sha.Finalize(inHash.data());
    
    printf("Input: '%s'\n", testData);
    printf("SHA256(input): ");
    for (int i = 0; i < 32; i++) printf("%02x", inHash[i]);
    printf("\n");
    
    auto nibbles = splitNibbles(inHash);
    printf("Nibbles (all 64): ");
    for (int i = 0; i < 64; i++) printf("%d ", nibbles[i]);
    printf("\n\n");

    // Test with nTime = 1700000000
    uint32_t nTime = 1700000000;
    printf("nTime = %u (threshold check: %d)\n", nTime, nTime >= 1758762000);
    
    // Print the angles that will be used
    printf("\nLayer 0 RY angles (first 4 qubits):\n");
    for (int i = 0; i < 4; i++) {
        int dataIdx = (2 * 0 * 16 + i) % 64;
        double angle = -(2 * nibbles[dataIdx] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("  Qubit %d: data[%d]=%d, angle=%.10f\n", i, dataIdx, nibbles[dataIdx], angle);
    }
    
    printf("\nLayer 0 RZ angles (first 4 qubits):\n");
    for (int i = 0; i < 4; i++) {
        int dataIdx = ((2 * 0 + 1) * 16 + i) % 64;
        double angle = -(2 * nibbles[dataIdx] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        printf("  Qubit %d: data[%d]=%d, angle=%.10f\n", i, dataIdx, nibbles[dataIdx], angle);
    }

    // Now run the actual hash
    QHash hasher(nTime);
    
    // Get expectations for debugging
    auto nibblesCopy = nibbles; // make a copy
    auto exps = hasher.debugRunCircuit(nibblesCopy);
    
    printf("\nExpectations (all 16 qubits):\n");
    for (int i = 0; i < 16; i++) {
        printf("  Z_%d = %.15f\n", i, exps[i]);
    }
    
    // Print first few state vector amplitudes
    const auto& sv = hasher.getStateVec();
    printf("\nFirst 8 state vector amplitudes:\n");
    for (int i = 0; i < 8; i++) {
        printf("  |%d> = (%.10f, %.10f)\n", i, sv[i].real(), sv[i].imag());
    }
    
    // Reset and run the actual Finalize
    hasher.Reset();
    hasher.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    hasher.Finalize(hash);

    printf("\nFinal QHash: ");
    printHash(hash, QHash::OUTPUT_SIZE);

    return 0;
}
