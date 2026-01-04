#include <array>
#include "qhash.h"
#include <cmath>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <omp.h>

QHash::QHash(uint32_t nTime) : nTime(nTime), ctx(), stateVec(stateSize)
{
    initializeStateVector();
}

void QHash::initializeStateVector()
{
    // Initialize to |0...0⟩ state: amplitude 1 at index 0, 0 elsewhere
    std::fill(stateVec.begin(), stateVec.end(), std::complex<double>(0.0, 0.0));
    stateVec[0] = std::complex<double>(1.0, 0.0);
}

void QHash::applyRY(size_t qubit, double angle)
{
    // custatevec uses exp(i * theta * Y), which gives matrix:
    // [cos(θ)   sin(θ)]
    // [-sin(θ)  cos(θ)]
    // Note: This is NOT the standard RY gate (which uses θ/2)
    const double cosA = std::cos(angle);
    const double sinA = std::sin(angle);

    const size_t stride = 1ULL << qubit;
    const size_t numPairs = stateSize / (2 * stride);

    #pragma omp parallel for schedule(static)
    for (size_t p = 0; p < numPairs; ++p) {
        const size_t i = p * 2 * stride;
        for (size_t j = 0; j < stride; ++j) {
            const size_t idx0 = i + j;          // qubit = 0
            const size_t idx1 = i + j + stride; // qubit = 1

            const auto a0 = stateVec[idx0];
            const auto a1 = stateVec[idx1];

            stateVec[idx0] = cosA * a0 + sinA * a1;
            stateVec[idx1] = -sinA * a0 + cosA * a1;
        }
    }
}

void QHash::applyRZ(size_t qubit, double angle)
{
    // custatevec uses exp(i * theta * Z), which gives:
    // |0⟩ → exp(i*θ) |0⟩
    // |1⟩ → exp(-i*θ) |1⟩
    // Note: This is NOT the standard RZ gate (which uses θ/2)
    const std::complex<double> phase0(std::cos(angle),  std::sin(angle));  // exp(i*θ)
    const std::complex<double> phase1(std::cos(angle), -std::sin(angle));  // exp(-i*θ)

    const size_t stride = 1ULL << qubit;
    const size_t numPairs = stateSize / (2 * stride);

    #pragma omp parallel for schedule(static)
    for (size_t p = 0; p < numPairs; ++p) {
        const size_t i = p * 2 * stride;
        for (size_t j = 0; j < stride; ++j) {
            const size_t idx0 = i + j;          // qubit = 0
            const size_t idx1 = i + j + stride; // qubit = 1

            stateVec[idx0] *= phase0;
            stateVec[idx1] *= phase1;
        }
    }
}

void QHash::applyCNOT(size_t control, size_t target)
{
    // CNOT: if control is |1⟩, flip target
    // We swap amplitudes where control bit is 1 and target bit differs
    const size_t controlMask = 1ULL << control;
    const size_t targetMask = 1ULL << target;

    #pragma omp parallel for schedule(static)
    for (size_t i = 0; i < stateSize; ++i) {
        // Only process states where control is 1 and target is 0
        // (we swap with the state where target is 1)
        if ((i & controlMask) && !(i & targetMask)) {
            const size_t j = i | targetMask; // flip target bit to 1
            std::swap(stateVec[i], stateVec[j]);
        }
    }
}

std::array<double, QHash::nQubits> QHash::runSimulation(const std::array<unsigned char, 2 * CSHA256::OUTPUT_SIZE>& data)
{
    runCircuit(data);
    return getExpectations();
}

void QHash::runCircuit(const std::array<unsigned char, 2 * CSHA256::OUTPUT_SIZE>& data)
{
    for (size_t l = 0; l < nLayers; ++l) {
        for (size_t i = 0; i < nQubits; ++i) {
            // RY gates - note the negative sign to match custatevec convention
            double ryAngle = -(2 * data[(2 * l * nQubits + i) % data.size()] + (nTime >= 1758762000)) * std::numbers::pi / 32;
            applyRY(i, ryAngle);

            // RZ gates - note the negative sign to match custatevec convention
            double rzAngle = -(2 * data[((2 * l + 1) * nQubits + i) % data.size()] + (nTime >= 1758762000)) * std::numbers::pi / 32;
            applyRZ(i, rzAngle);
        }

        // CNOT gates between adjacent qubits
        for (size_t i = 0; i < nQubits - 1; ++i) {
            applyCNOT(i, i + 1);
        }
    }
}

std::array<double, QHash::nQubits> QHash::getExpectations()
{
    // Compute Pauli Z expectation for each qubit
    // ⟨Z_i⟩ = Σ_k |α_k|² × (-1)^(bit i of k)
    // = (sum of probabilities where qubit i = 0) - (sum of probabilities where qubit i = 1)
    std::array<double, nQubits> expectations;
    expectations.fill(0.0);

    // Use thread-local accumulators to avoid false sharing
    #pragma omp parallel
    {
        std::array<double, nQubits> localExp;
        localExp.fill(0.0);

        #pragma omp for schedule(static) nowait
        for (size_t k = 0; k < stateSize; ++k) {
            const double prob = std::norm(stateVec[k]); // |amplitude|²

            for (size_t i = 0; i < nQubits; ++i) {
                // If bit i of k is 0, add prob; if 1, subtract prob
                if ((k >> i) & 1) {
                    localExp[i] -= prob;
                } else {
                    localExp[i] += prob;
                }
            }
        }

        #pragma omp critical
        {
            for (size_t i = 0; i < nQubits; ++i) {
                expectations[i] += localExp[i];
            }
        }
    }

    return expectations;
}

QHash& QHash::Write(const unsigned char* data, size_t len)
{
    ctx.Write(data, len);
    return *this;
}

void QHash::Finalize(unsigned char hash[OUTPUT_SIZE])
{
    std::array<unsigned char, CSHA256::OUTPUT_SIZE> inHash;
    ctx.Finalize(inHash.data());
    const auto inHashNibbles = splitNibbles(inHash);

    auto exps = runSimulation(inHashNibbles);
    auto hasher = CSHA256().Write(inHash.data(), inHash.size());

    // Convert expectations to fixed-point and feed to SHA256
    std::size_t zeroes = 0;
    for (auto exp : exps) {
        auto fixedExp{fixedFloat{exp}.raw_value()};
        unsigned char byte;
        for (size_t i = 0; i < sizeof(fixedExp); ++i) {
            // Little endian representation
            byte = static_cast<unsigned char>(fixedExp);
            if (byte == 0) ++zeroes;
            hasher.Write(&byte, 1);
            fixedExp >>= std::numeric_limits<unsigned char>::digits;
        }
    }

    hasher.Finalize(hash);
}

QHash& QHash::Reset()
{
    ctx.Reset();
    initializeStateVector();
    return *this;
}
