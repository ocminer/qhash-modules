#include "qhash.h"
#include <cstdio>
#include <cstring>

void printHash(const unsigned char* hash, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        printf("%02x", hash[i]);
    }
    printf("\n");
}

int main() {
    // Test data
    const char* testData = "Hello, QHash!";
    unsigned char hash[QHash::OUTPUT_SIZE];

    // Create hasher with a sample nTime value
    uint32_t nTime = 1700000000;
    QHash hasher(nTime);

    // Hash the test data
    hasher.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    hasher.Finalize(hash);

    printf("QHash of '%s' (nTime=%u):\n", testData, nTime);
    printHash(hash, QHash::OUTPUT_SIZE);

    // Test reset and hash again
    hasher.Reset();
    hasher.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    hasher.Finalize(hash);

    printf("\nAfter Reset and rehash:\n");
    printHash(hash, QHash::OUTPUT_SIZE);

    // Test with different nTime (above threshold)
    uint32_t nTime2 = 1760000000;
    QHash hasher2(nTime2);
    hasher2.Write(reinterpret_cast<const unsigned char*>(testData), strlen(testData));
    hasher2.Finalize(hash);

    printf("\nQHash of '%s' (nTime=%u, above threshold):\n", testData, nTime2);
    printHash(hash, QHash::OUTPUT_SIZE);

    printf("\nAll tests completed!\n");
    return 0;
}
