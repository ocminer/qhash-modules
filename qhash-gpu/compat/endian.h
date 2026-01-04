// Portable endian conversion functions
#ifndef COMPAT_ENDIAN_H
#define COMPAT_ENDIAN_H

#include <cstdint>

#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define IS_LITTLE_ENDIAN 1
#elif defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define IS_BIG_ENDIAN 1
#elif defined(_WIN32) || defined(__i386__) || defined(__x86_64__) || defined(__amd64__)
#define IS_LITTLE_ENDIAN 1
#else
// Default to little endian for most modern systems
#define IS_LITTLE_ENDIAN 1
#endif

inline uint16_t bswap_16(uint16_t x) {
    return (x >> 8) | (x << 8);
}

inline uint32_t bswap_32(uint32_t x) {
    return ((x >> 24) & 0x000000FF) |
           ((x >> 8)  & 0x0000FF00) |
           ((x << 8)  & 0x00FF0000) |
           ((x << 24) & 0xFF000000);
}

inline uint64_t bswap_64(uint64_t x) {
    return ((x >> 56) & 0x00000000000000FFULL) |
           ((x >> 40) & 0x000000000000FF00ULL) |
           ((x >> 24) & 0x0000000000FF0000ULL) |
           ((x >> 8)  & 0x00000000FF000000ULL) |
           ((x << 8)  & 0x000000FF00000000ULL) |
           ((x << 24) & 0x0000FF0000000000ULL) |
           ((x << 40) & 0x00FF000000000000ULL) |
           ((x << 56) & 0xFF00000000000000ULL);
}

#ifdef IS_LITTLE_ENDIAN

inline uint16_t htobe16_internal(uint16_t x) { return bswap_16(x); }
inline uint16_t htole16_internal(uint16_t x) { return x; }
inline uint16_t be16toh_internal(uint16_t x) { return bswap_16(x); }
inline uint16_t le16toh_internal(uint16_t x) { return x; }

inline uint32_t htobe32_internal(uint32_t x) { return bswap_32(x); }
inline uint32_t htole32_internal(uint32_t x) { return x; }
inline uint32_t be32toh_internal(uint32_t x) { return bswap_32(x); }
inline uint32_t le32toh_internal(uint32_t x) { return x; }

inline uint64_t htobe64_internal(uint64_t x) { return bswap_64(x); }
inline uint64_t htole64_internal(uint64_t x) { return x; }
inline uint64_t be64toh_internal(uint64_t x) { return bswap_64(x); }
inline uint64_t le64toh_internal(uint64_t x) { return x; }

#else // Big endian

inline uint16_t htobe16_internal(uint16_t x) { return x; }
inline uint16_t htole16_internal(uint16_t x) { return bswap_16(x); }
inline uint16_t be16toh_internal(uint16_t x) { return x; }
inline uint16_t le16toh_internal(uint16_t x) { return bswap_16(x); }

inline uint32_t htobe32_internal(uint32_t x) { return x; }
inline uint32_t htole32_internal(uint32_t x) { return bswap_32(x); }
inline uint32_t be32toh_internal(uint32_t x) { return x; }
inline uint32_t le32toh_internal(uint32_t x) { return bswap_32(x); }

inline uint64_t htobe64_internal(uint64_t x) { return x; }
inline uint64_t htole64_internal(uint64_t x) { return bswap_64(x); }
inline uint64_t be64toh_internal(uint64_t x) { return x; }
inline uint64_t le64toh_internal(uint64_t x) { return bswap_64(x); }

#endif

#endif // COMPAT_ENDIAN_H
