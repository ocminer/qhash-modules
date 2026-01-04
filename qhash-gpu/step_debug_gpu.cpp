#include "qhash.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <numbers>
#include <complex>
#include <vector>
#include <cuda_runtime_api.h>
#include <custatevec.h>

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

class QSimDebugGPU {
public:
    static const size_t nQubits = 16;
    static const size_t stateSize = 1ULL << nQubits;
    
    custatevecHandle_t handle;
    cuDoubleComplex* dStateVec;
    std::size_t extraSize;
    void* extra;
    
    static const cuDoubleComplex matrixX[4];
    
    QSimDebugGPU() {
        custatevecCreate(&handle);
        cudaMalloc(reinterpret_cast<void**>(&dStateVec), stateSize * sizeof(cuDoubleComplex));
        
        custatevecApplyMatrixGetWorkspaceSize(handle, CUDA_C_64F, nQubits,
                                              matrixX, CUDA_C_64F,
                                              CUSTATEVEC_MATRIX_LAYOUT_ROW,
                                              0, 1, 1,
                                              CUSTATEVEC_COMPUTE_DEFAULT,
                                              &extraSize);
        if (extraSize) cudaMalloc(&extra, extraSize);
        else extra = nullptr;
        
        initialize();
    }
    
    ~QSimDebugGPU() {
        custatevecDestroy(handle);
        cudaFree(dStateVec);
        if (extraSize) cudaFree(extra);
    }
    
    void initialize() {
        custatevecInitializeStateVector(handle, dStateVec, CUDA_C_64F, nQubits,
                                        CUSTATEVEC_STATE_VECTOR_TYPE_ZERO);
    }
    
    void applyRY(int32_t qubit, double angle) {
        static const custatevecPauli_t pauliY[] = {CUSTATEVEC_PAULI_Y};
        custatevecApplyPauliRotation(handle, dStateVec, CUDA_C_64F, nQubits,
                                     angle, pauliY, &qubit, 1, nullptr, nullptr, 0);
    }
    
    void applyRZ(int32_t qubit, double angle) {
        static const custatevecPauli_t pauliZ[] = {CUSTATEVEC_PAULI_Z};
        custatevecApplyPauliRotation(handle, dStateVec, CUDA_C_64F, nQubits,
                                     angle, pauliZ, &qubit, 1, nullptr, nullptr, 0);
    }
    
    void applyCNOT(int32_t control, int32_t target) {
        custatevecApplyMatrix(handle, dStateVec, CUDA_C_64F, nQubits,
                              matrixX, CUDA_C_64F,
                              CUSTATEVEC_MATRIX_LAYOUT_ROW, 0, &target,
                              1, &control, nullptr, 1,
                              CUSTATEVEC_COMPUTE_DEFAULT, extra, extraSize);
    }
    
    double getExpectationZ(int32_t qubit) {
        static const custatevecPauli_t pauliZ[] = {CUSTATEVEC_PAULI_Z};
        const custatevecPauli_t* paulis[] = {pauliZ};
        const int32_t* basisBits[] = {&qubit};
        uint32_t nBasisBits[] = {1};
        double expectation;
        
        custatevecComputeExpectationsOnPauliBasis(handle, dStateVec, CUDA_C_64F, nQubits,
                                                   &expectation, paulis, 1,
                                                   basisBits, nBasisBits);
        return expectation;
    }
    
    void printState(const char* label, int maxStates = 8) {
        printf("%s:\n", label);
        
        // Copy state vector to host
        std::vector<cuDoubleComplex> hostState(stateSize);
        cudaMemcpy(hostState.data(), dStateVec, stateSize * sizeof(cuDoubleComplex), cudaMemcpyDeviceToHost);
        
        for (int i = 0; i < maxStates; i++) {
            if (std::abs(hostState[i].x) > 1e-10 || std::abs(hostState[i].y) > 1e-10) {
                printf("  |%d> = (%.10f, %.10f)\n", i, hostState[i].x, hostState[i].y);
            }
        }
        printf("  Z_0 = %.15f\n", getExpectationZ(0));
        printf("  Z_1 = %.15f\n", getExpectationZ(1));
        printf("\n");
    }
};

const cuDoubleComplex QSimDebugGPU::matrixX[4] = {
    {0.0, 0.0}, {1.0, 0.0}, {1.0, 0.0}, {0.0, 0.0}
};

int main() {
    printf("=== Step-by-step GPU Quantum Debug ===\n\n");
    
    // Compute the nibbles for "Hello, QHash!"
    CSHA256 sha;
    const char* testData = "Hello, QHash!";
    sha.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    std::array<unsigned char, 32> inHash;
    sha.Finalize(inHash.data());
    auto nibbles = splitNibblesLocal(inHash);
    
    uint32_t nTime = 1700000000;
    
    QSimDebugGPU sim;
    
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
    for (int i = 2; i < 16; i++) {
        double ryAngle = -(2 * nibbles[i] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRY(i, ryAngle);
        double rzAngle = -(2 * nibbles[16 + i] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRZ(i, rzAngle);
    }
    printf("Applied RY/RZ to qubits 2-15\n");
    sim.printState("After all RY/RZ in layer 0");
    
    // Apply CNOTs
    printf("Applying CNOTs: ");
    for (int i = 0; i < 15; i++) {
        printf("CNOT(%d,%d) ", i, i+1);
        sim.applyCNOT(i, i + 1);
    }
    printf("\n");
    sim.printState("After all CNOTs in layer 0");
    
    // Layer 1
    printf("=== Layer 1 ===\n\n");
    for (int i = 0; i < 16; i++) {
        int dataIdxRY = (2 * 1 * 16 + i) % 64;
        int dataIdxRZ = ((2 * 1 + 1) * 16 + i) % 64;
        double ryAngle = -(2 * nibbles[dataIdxRY] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRY(i, ryAngle);
        double rzAngle = -(2 * nibbles[dataIdxRZ] + (nTime >= 1758762000)) * std::numbers::pi / 32;
        sim.applyRZ(i, rzAngle);
    }
    printf("Applied RY/RZ to all qubits\n");
    
    for (int i = 0; i < 15; i++) {
        sim.applyCNOT(i, i + 1);
    }
    printf("Applied all CNOTs\n\n");
    
    printf("=== Final Expectations ===\n");
    for (int i = 0; i < 16; i++) {
        printf("  Z_%d = %.15f\n", i, sim.getExpectationZ(i));
    }
    
    return 0;
}
