// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_peek.cpp                                                                 //
// ---------------------------------------------------------------------------------------- //
//   Peek (TBit/T2Bts/THalf/TByte) tests for VHBitPtr                                       //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

static u8 reverseBits(u8 v, int n) {
    u8 r = 0;
    for (int i = 0; i < n; ++i) {
        r = static_cast<u8>((r << 1) | ((v >> i) & 1));
    }
    return r;
}

int main() {
    // Test 1: TBit - peek single bit
    {
        u8 buf[1] = {0x80};  // 10000000
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        // Peek first bit (should be 1) without advancing
        TEST_ASSERT_EQ(p.TBit(), 1u, "TBit peek first bit");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt unchanged after TBit");
        
        // Actual read should give same result and advance
        TEST_ASSERT_EQ(p.GBit(), 1u, "GBit after TBit");
        TEST_ASSERT_EQ(p.bitscnt(), 1u, "bitscnt advanced after GBit");
        TEST_PASS("TBit peek");
    }
    
    // Test 2: T2Bts - peek 2 bits
    {
        u8 buf[1] = {0xC0};  // 11000000
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        TEST_ASSERT_EQ(p.T2Bts(), 3u, "T2Bts peek (11 = 3)");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt unchanged after T2Bts");
        
        TEST_ASSERT_EQ(p.G2Bts(), 3u, "G2Bts after T2Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 2u, "bitscnt advanced after G2Bts");
        TEST_PASS("T2Bts peek");
    }
    
    // Test 3: THalf - peek 4 bits (nibble)
    {
        u8 buf[1] = {0xF0};  // 11110000
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        TEST_ASSERT_EQ(p.THalf(), 0xFu, "THalf peek (1111 = 0xF)");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt unchanged after THalf");
        
        TEST_ASSERT_EQ(p.GHalf(), 0xFu, "GHalf after THalf");
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "bitscnt advanced after GHalf");
        TEST_PASS("THalf peek");
    }
    
    // Test 4: TByte - peek 8 bits
    {
        u8 buf[2] = {0xAB, 0xCD};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        TEST_ASSERT_EQ(p.TByte(), 0xABu, "TByte peek first byte");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt unchanged after TByte");
        
        TEST_ASSERT_EQ(p.GByte(), 0xABu, "GByte after TByte");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "bitscnt advanced after GByte");
        
        // Second byte
        TEST_ASSERT_EQ(p.TByte(), 0xCDu, "TByte peek second byte");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "bitscnt unchanged after second TByte");
        TEST_ASSERT_EQ(p.GByte(), 0xCDu, "GByte after second TByte");
        TEST_PASS("TByte peek");
    }
    
    // Test 5: Multiple peeks in sequence
    // TBit uses psh/pop, so each call reads the SAME bit (doesn't advance)
    {
        u8 buf[1] = {0x5A};  // 01011010
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        // All TBit calls read bit 0 (MSB) = 0
        TEST_ASSERT_EQ(p.TBit(), 0u, "TBit 1: bit 0 = 0");
        TEST_ASSERT_EQ(p.TBit(), 0u, "TBit 2: still bit 0 = 0");
        TEST_ASSERT_EQ(p.TBit(), 0u, "TBit 3: still bit 0 = 0");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt still 0 after 3 TBit");
        
        // Now actually read - GBit advances
        TEST_ASSERT_EQ(p.GBit(), 0u, "GBit 1: bit 0 = 0");
        TEST_ASSERT_EQ(p.GBit(), 1u, "GBit 2: bit 1 = 1");
        TEST_ASSERT_EQ(p.GBit(), 0u, "GBit 3: bit 2 = 0");
        TEST_ASSERT_EQ(p.bitscnt(), 3u, "bitscnt after 3 GBit");
        TEST_PASS("Multiple TBit peeks (all read same bit)");
    }
    
    // Test 6: Peek with reverse mode
    // In reverse, must start at bit 8 (end of byte) to read the byte
    {
        u8 buf[1] = {0x01};  // 00000001 (LSB = 1)
        VHBitPtr p(buf, 8, true, sizeof(buf) * 8);  // reverse: start at bit 8, reads LSB first
        
        TEST_ASSERT_EQ(p.TBit(), 1u, "reverse TBit peek LSB");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "bitscnt unchanged reverse TBit");
        
        TEST_ASSERT_EQ(p.GBit(), 1u, "reverse GBit after TBit");
        TEST_ASSERT_EQ(p.bitscnt(), 7u, "bitscnt advanced reverse GBit (8->7)");
        TEST_PASS("Reverse TBit peek");
    }
    
    // Test 7: Peek with non-zero initial offset
    {
        u8 buf[2] = {0xFF, 0x00};
        VHBitPtr p(buf, 4, false, sizeof(buf) * 8);  // Start at bit 4 (middle of first byte)
        
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "initial bitscnt");
        TEST_ASSERT_EQ(p.TBit(), 1u, "TBit at offset 4");
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "bitscnt unchanged after TBit at offset");
        
        TEST_ASSERT_EQ(p.GBit(), 1u, "GBit at offset 4");
        TEST_ASSERT_EQ(p.bitscnt(), 5u, "bitscnt advanced after GBit at offset");
        TEST_PASS("Peek with initial offset");
    }
    
    // Test 8: Peek doesn't affect subsequent writes
    {
        u8 buf[2] = {0x00, 0x00};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        p.PByte(0x55);  // 01010101
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "bitscnt after PByte");
        
        // Reset to start and test properly
        p.set(buf, 0, false, sizeof(buf) * 8);
        p.PByte(0x55);
        p.set(buf, 0, false, sizeof(buf) * 8);  // Back to start
        
        TEST_ASSERT_EQ(p.TByte(), 0x55u, "TByte reads written byte");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt unchanged");
        
        p.PByte(0xAA);  // Overwrite
        p.set(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.GByte(), 0xAAu, "GByte reads overwritten byte");
        TEST_PASS("Peek doesn't affect writes");
    }

    // Test 9: T3Bts/T5Bts/T6Bts/T7Bts forward
    {
        u8 buf[8] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.P3Bts(5);
        w.P5Bts(21);
        w.P6Bts(42);
        w.P7Bts(85);

        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.T3Bts(), 5u, "T3Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "T3Bts no advance");
        TEST_ASSERT_EQ(p.G3Bts(), 5u, "G3Bts");
        TEST_ASSERT_EQ(p.T5Bts(), 21u, "T5Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 3u, "T5Bts no advance");
        TEST_ASSERT_EQ(p.G5Bts(), 21u, "G5Bts");
        TEST_ASSERT_EQ(p.T6Bts(), 42u, "T6Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "T6Bts no advance");
        TEST_ASSERT_EQ(p.G6Bts(), 42u, "G6Bts");
        TEST_ASSERT_EQ(p.T7Bts(), 85u, "T7Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 14u, "T7Bts no advance");
        TEST_ASSERT_EQ(p.G7Bts(), 85u, "G7Bts");
        TEST_ASSERT_EQ(p.bitscnt(), 21u, "G7Bts advances");
        TEST_PASS("T3Bts/T5Bts/T6Bts/T7Bts forward");
    }

    // Test 10: TWord forward/reverse
    {
        u8 buf[2] = {0x12, 0x34};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ_U16(p.TWord(), 0x1234u, "TWord forward");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "TWord forward no advance");
        TEST_ASSERT_EQ_U16(p.GWord(), 0x1234u, "GWord forward after TWord");
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "GWord forward advances");
    }
    {
        u8 buf[2] = {};
        VHBitPtr w(buf, 16, true, sizeof(buf) * 8);
        w.PWord(0x1234);
        VHBitPtr p(buf, 16, true, sizeof(buf) * 8);
        TEST_ASSERT_EQ_U16(p.TWord(), 0x2C48u, "TWord reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "TWord reverse no advance");
        TEST_ASSERT_EQ_U16(p.GWord(), 0x2C48u, "GWord reverse after TWord");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "GWord reverse advances");
    }
    TEST_PASS("TWord forward/reverse");

    // Test 11: New widths in reverse mode
    {
        u8 buf[1] = {};
        VHBitPtr w(buf, 8, true, sizeof(buf) * 8);
        w.P3Bts(3);
        VHBitPtr p(buf, 8, true, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.T3Bts(), reverseBits(3, 3), "T3Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "T3Bts reverse no advance");
        TEST_ASSERT_EQ(p.G3Bts(), reverseBits(3, 3), "G3Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 5u, "G3Bts reverse advances");
    }
    {
        u8 buf[3] = {};
        VHBitPtr w(buf, 24, true, sizeof(buf) * 8);
        w.P5Bts(13);
        w.P6Bts(42);
        w.P7Bts(85);
        VHBitPtr p(buf, 24, true, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.T5Bts(), reverseBits(13, 5), "T5Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 24u, "T5Bts reverse no advance");
        TEST_ASSERT_EQ(p.G5Bts(), reverseBits(13, 5), "G5Bts reverse");
        TEST_ASSERT_EQ(p.T6Bts(), reverseBits(42, 6), "T6Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 19u, "T6Bts reverse no advance");
        TEST_ASSERT_EQ(p.G6Bts(), reverseBits(42, 6), "G6Bts reverse");
        TEST_ASSERT_EQ(p.T7Bts(), reverseBits(85, 7), "T7Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 13u, "T7Bts reverse no advance");
        TEST_ASSERT_EQ(p.G7Bts(), reverseBits(85, 7), "G7Bts reverse");
        TEST_ASSERT_EQ(p.bitscnt(), 6u, "G7Bts reverse advances");
    }
    TEST_PASS("New widths reverse");

    fprintf(stderr, "\n=== All peek tests passed ===\n");
    return 0;
}
