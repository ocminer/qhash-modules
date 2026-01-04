#include "qhash.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <numbers>
#include <array>

void printHash(const unsigned char* hash, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

template <size_t N>
std::array<unsigned char, 2 * N> splitNibblesLocal(const std::array<unsigned char, N>& input)
{
    std::array<unsigned char, 2 * N> output;
    static const unsigned char nibbleMask = 0xF;
    for (size_t i = 0; i < N; ++i) {
        output[2 * i] = (input[i] >> 4) & nibbleMask;
        output[2 * i + 1] = input[i] & nibbleMask;
    }
    return output;
}

int main() {
    const char* testData = "Hello, QHash!";
    unsigned char hash[QHash::OUTPUT_SIZE];

    printf("=== GPU QHash Debug ===\n\n");

    // First, let's manually compute the SHA256 and nibbles
    CSHA256 sha;
    sha.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    std::array<unsigned char, 32> inHash;
    sha.Finalize(inHash.data());
    
    printf("Input: '%s'\n", testData);
    printf("SHA256(input): ");
    for (int i = 0; i < 32; i++) printf("%02x", inHash[i]);
    printf("\n");
    
    auto nibbles = splitNibblesLocal(inHash);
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
    auto nibblesCopy = nibbles;
    auto exps = hasher.debugRunCircuit(nibblesCopy);
    
    printf("\nExpectations (all 16 qubits):\n");
    for (int i = 0; i < 16; i++) {
        printf("  Z_%d = %.15f\n", i, exps[i]);
    }
    
    // Reset and run the actual Finalize
    hasher.Reset();
    hasher.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    hasher.Finalize(hash);

    printf("\nFinal QHash: ");
    printHash(hash, QHash::OUTPUT_SIZE);

    return 0;
}
