// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_edge.cpp                                                                 //
// ---------------------------------------------------------------------------------------- //
//   Edge cases tests for VHBitPtr                                                          //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

int main() {
    // Test 1: P2Bts..P7Bts all bit widths
    {
        u8 buf[8] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        
        w.P2Bts(3);   // 11
        w.P3Bts(5);   // 101
        w.PHalf(9);   // 1001 (4 bits)
        w.P5Bts(21);  // 10101
        w.P6Bts(42);  // 101010
        w.P7Bts(85);  // 1010101
        
        TEST_ASSERT_EQ(w.bitscnt(), 2+3+4+5+6+7, "bitscnt after P2Bts..P7Bts");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.G2Bts(), 3u, "G2Bts");
        TEST_ASSERT_EQ(r.G3Bts(), 5u, "G3Bts");
        TEST_ASSERT_EQ(r.GHalf(), 9u, "GHalf");
        TEST_ASSERT_EQ(r.G5Bts(), 21u, "G5Bts");
        TEST_ASSERT_EQ(r.G6Bts(), 42u, "G6Bts");
        TEST_ASSERT_EQ(r.G7Bts(), 85u, "G7Bts");
        TEST_ASSERT_EQ(r.bitscnt(), 2+3+4+5+6+7, "bitscnt after G2Bts..G7Bts");
        TEST_PASS("P2Bts..P7Bts / G2Bts..G7Bts all widths");
    }
    
    // Test 2: PWord/GWord endianness in forward mode
    {
        u8 buf[4] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.PWord(0x1234);  // High byte 0x12, low byte 0x34
        
        // In forward mode, PWord writes high byte first, then low byte
        TEST_ASSERT_EQ(buf[0], 0x12u, "PWord high byte first");
        TEST_ASSERT_EQ(buf[1], 0x34u, "PWord low byte second");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ_U16(r.GWord(), 0x1234u, "GWord forward");
        TEST_PASS("PWord/GWord forward endianness");
    }
    
    // Test 3: PWord/GWord endianness in reverse mode
    // In reverse, must start at valid bit position (e.g., 16 for 2 bytes)
    {
        u8 buf[4] = {};
        VHBitPtr w(buf, 16, true, sizeof(buf) * 8);  // 2 bytes = 16 bits
        w.PWord(0x1234);
        
        // Verify by reading back
        VHBitPtr r(buf, 16, true, sizeof(buf) * 8);
        // In reverse, PWord writes high byte first (to higher address), then low byte
        // GWord reads low byte first (low address), then high byte
        // Result: bytes swapped and bit-reversed
        // 0x12 bit-reversed = 0x48, 0x34 bit-reversed = 0x2C
        // Byte order swapped: 0x48 | (0x2C<<8) = 0x2C48
        u16 result = r.GWord();
        TEST_ASSERT_EQ_U16(result, 0x2C48u, "GWord reverse (bit-reversed + swapped)");
        TEST_PASS("PWord/GWord reverse endianness");
    }
    
    // Test 4: Zero bit operations
    {
        u8 buf[1] = {0xFF};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        // Writing 0 bits should do nothing
        // (There's no P0Bts, but we can test set with 0 bits)
        p.set(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "set with 0 bits");
        
        p.align();  // align at 0 should stay 0
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "align at 0");
        TEST_PASS("Zero bit operations");
    }
    
    // Test 5: Boundary at exact byte
    {
        u8 buf[2] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        
        // Write exactly 8 bits
        for (int i = 0; i < 8; ++i) w.PBit1();
        TEST_ASSERT_EQ(w.bitscnt(), 8u, "exactly 8 bits");
        TEST_ASSERT_EQ(w.lastbyte(), 0u, "lastbyte at exact byte");
        TEST_ASSERT_EQ(w.bytescnt(), 1u, "bytescnt at exact byte");
        
        // Write exactly 16 bits
        for (int i = 0; i < 8; ++i) w.PBit0();
        TEST_ASSERT_EQ(w.bitscnt(), 16u, "exactly 16 bits");
        TEST_ASSERT_EQ(w.lastbyte(), 0u, "lastbyte at 2 bytes");
        TEST_ASSERT_EQ(w.bytescnt(), 2u, "bytescnt at 2 bytes");
        TEST_PASS("Exact byte boundaries");
    }
    
    // Test 6: Read past buffer (should not crash, but undefined behavior)
    // We test that bitscnt increases correctly even if buffer is small
    {
        u8 buf[1] = {0xFF};
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        
        // Read 8 bits (exact buffer)
        for (int i = 0; i < 8; ++i) {
            TEST_ASSERT_EQ(r.GBit(), 1u, "read within buffer");
        }
        TEST_ASSERT_EQ(r.bitscnt(), 8u, "bitscnt after reading buffer");
        
        // Reading more would be UB, but bitscnt should still increment
        // Note: This is UB, we just verify the counter logic
        // r.GBit(); // Don't actually do this
        TEST_PASS("Read within buffer bounds");
    }
    
    // Test 7: Default constructor and set
    {
        VHBitPtr p;  // Default: nullptr, 0, false
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "default constructor bitscnt");
        TEST_ASSERT_EQ(p.bytescnt(), 0u, "default constructor bytescnt");
        
        u8 buf[1] = {0xAA};
        p.set(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.GByte(), 0xAAu, "set then read");
        TEST_PASS("Default constructor and set");
    }
    
    // Test 8: setr() toggling
    // setr() only changes direction, doesn't move bit position.
    {
        u8 buf[2] = {0x00, 0x00};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        p.PBit1();  // Forward at bit 0: sets bit 7 of buf[0] (0x80)
        TEST_ASSERT_EQ(buf[0], 0x80u, "forward PBit1 at bit 0");
        TEST_ASSERT_EQ(p.bitscnt(), 1u, "bcnt=1");
        
        p.setr(true);  // Switch to reverse at bit 1
        p.PBit1();  // Reverse at bit 1: bcnt-- -> 0, writes to bit 7 of buf[0] (already set)
        TEST_ASSERT_EQ(buf[0], 0x80u, "buf[0] unchanged (bit 7 already set)");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bcnt=0 after reverse PBit1");
        
        p.setr(false);  // Back to forward at bit 0
        p.PBit1();  // Forward at bit 0: bit 7 already set, no change
        TEST_ASSERT_EQ(buf[0], 0x80u, "buf[0] unchanged");
        TEST_PASS("setr() toggling (stays in same byte)");
    }
    
    // Test 9: Buffer with pre-existing data
    {
        u8 buf[2] = {0xFF, 0x00};
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        
        // Read first byte
        TEST_ASSERT_EQ(r.GByte(), 0xFFu, "read pre-filled byte");
        // Read second byte
        TEST_ASSERT_EQ(r.GByte(), 0x00u, "read pre-filled zero byte");
        TEST_PASS("Pre-filled buffer read");
    }
    
    // Test 10: Large PWord sequence
    {
        u8 buf[20] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        
        for (int i = 0; i < 10; ++i) {
            w.PWord(static_cast<u16>(0x1000 + i));
        }
        TEST_ASSERT_EQ(w.bitscnt(), 160u, "10 PWord = 160 bits");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        for (int i = 0; i < 10; ++i) {
            TEST_ASSERT_EQ_U16(r.GWord(), static_cast<u16>(0x1000 + i), "PWord sequence");
        }
        TEST_PASS("Large PWord sequence");
    }
    
    fprintf(stderr, "\n=== All edge case tests passed ===\n");
    return 0;
}
