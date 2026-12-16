// ---------------------------------------------------------------------------------------- //
//   test_common.hpp                                                                        //
// ---------------------------------------------------------------------------------------- //
//   Common test infrastructure for VHBitPtr tests                                          //
// ---------------------------------------------------------------------------------------- //

#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cassert>

// Include the library headers (unified package path and legacy forwarding headers)
#include <vhlibbitptr/VHBitPtr.hpp>
#include <vhlibbitptr.hpp>
#include <vhlibbitptr/version_bitptr.h>
#include <version_bitptr.h>

using namespace vhlib;

// Test macros
#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, msg); \
            return 1; \
        } \
    } while (0)

#define TEST_ASSERT_EQ(actual, expected, msg) \
    do { \
        if ((actual) != (expected)) { \
            fprintf(stderr, "[FAIL] %s:%d: %s (got %u, expected %u)\n", \
                    __FILE__, __LINE__, msg, (unsigned)(actual), (unsigned)(expected)); \
            return 1; \
        } \
    } while (0)

#define TEST_ASSERT_EQ_U16(actual, expected, msg) \
    do { \
        if ((actual) != (expected)) { \
            fprintf(stderr, "[FAIL] %s:%d: %s (got 0x%04X, expected 0x%04X)\n", \
                    __FILE__, __LINE__, msg, (unsigned)(actual), (unsigned)(expected)); \
            return 1; \
        } \
    } while (0)

#define TEST_PASS(msg) \
    do { \
        fprintf(stderr, "[PASS] %s\n", msg); \
    } while (0)

// Helper to reset buffer
inline void clear_buffer(u8* buf, size_t len) {
    memset(buf, 0, len);
}
