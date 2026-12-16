// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_basic.cpp                                                                //
// ---------------------------------------------------------------------------------------- //
//   Basic Put/Get tests for VHBitPtr                                                       //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

int main() {
    // Test 1: PByte / GByte
    {
        u8 buf[16] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.PByte(0xAA);
        w.PByte(0x55);
        TEST_ASSERT_EQ(w.bitscnt(), 16u, "bitscnt after 2 PByte");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.GByte(), 0xAAu, "GByte 1");
        TEST_ASSERT_EQ(r.GByte(), 0x55u, "GByte 2");
        TEST_ASSERT_EQ(r.bitscnt(), 16u, "bitscnt after 2 GByte");
        TEST_PASS("PByte/GByte");
    }
    
    // Test 2: PWord / GWord
    {
        u8 buf[4] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.PWord(0xABCD);
        TEST_ASSERT_EQ(w.bitscnt(), 16u, "bitscnt after PWord");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ_U16(r.GWord(), 0xABCD, "GWord");
        TEST_ASSERT_EQ(r.bitscnt(), 16u, "bitscnt after GWord");
        TEST_PASS("PWord/GWord");
    }
    
    // Test 3: PHalf / GHalf
    {
        u8 buf[2] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.PHalf(0x0C);  // 1100
        w.PHalf(0x03);  // 0011
        TEST_ASSERT_EQ(w.bitscnt(), 8u, "bitscnt after 2 PHalf");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.GHalf(), 0x0Cu, "GHalf 1");
        TEST_ASSERT_EQ(r.GHalf(), 0x03u, "GHalf 2");
        TEST_PASS("PHalf/GHalf");
    }
    
    // Test 4: PBit / GBit
    {
        u8 buf[1] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.PBit1();  // 1
        w.PBit0();  // 0
        w.PBit1();  // 1
        TEST_ASSERT_EQ(w.bitscnt(), 3u, "bitscnt after 3 PBit");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit 1");
        TEST_ASSERT_EQ(r.GBit(), 0u, "GBit 0");
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit 1");
        TEST_PASS("PBit/GBit");
    }
    
    // Test 5: Mixed writes/reads
    {
        u8 buf[8] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        w.P3Bts(5);       // 101
        w.PHalf(0xC);     // 1100
        w.PByte(0xAB);    // 10101011
        w.P2Bts(2);       // 10
        TEST_ASSERT_EQ(w.bitscnt(), 17u, "bitscnt after mixed writes");
        
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.G2Bts(), 2u, "G2Bts (10)");
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit (1) - completes 101");
        TEST_ASSERT_EQ(r.GHalf(), 0xCu, "GHalf (1100)");
        TEST_ASSERT_EQ(r.GByte(), 0xABu, "GByte (10101011)");
        TEST_PASS("Mixed writes/reads");
    }
    
    // Test 6: Constructor with initial bit offset
    {
        u8 buf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        VHBitPtr r(buf, 4, false, sizeof(buf) * 8);  // Start at bit 4 (middle of first byte)
        TEST_ASSERT_EQ(r.bitscnt(), 4u, "constructor with bit offset");
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit at offset 4");
        TEST_ASSERT_EQ(r.bitscnt(), 5u, "bitscnt after read");
        TEST_PASS("Constructor with bit offset");
    }
    
    // Test 7: set() method
    {
        u8 buf1[4] = {0xAA, 0x55, 0, 0};
        u8 buf2[4] = {0x00, 0x00, 0xFF, 0xFF};
        VHBitPtr p(buf1, 0, false, sizeof(buf1) * 8);
        TEST_ASSERT_EQ(p.GByte(), 0xAAu, "First buffer");
        
        p.set(buf2, 0, false, sizeof(buf2) * 8);
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "bitscnt after set");
        TEST_ASSERT_EQ(p.GByte(), 0x00u, "Second buffer after set");
        TEST_PASS("set() method");
    }
    
    fprintf(stderr, "\n=== All basic tests passed ===\n");
    return 0;
}
