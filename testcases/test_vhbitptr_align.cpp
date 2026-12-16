// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_align.cpp                                                                //
// ---------------------------------------------------------------------------------------- //
//   Alignment tests for VHBitPtr                                                           //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

int main() {
    // Test 1: align() from various positions
    {
        u8 buf[4] = {};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        // Already aligned
        p.align();
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "align at 0");
        TEST_ASSERT_EQ(p.bytescnt(), 0u, "bytescnt at 0");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte at 0");
        
        p.PBit1();  // 1 bit
        p.align();  // Should go to 8 bits
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "align from 1 to 8");
        TEST_ASSERT_EQ(p.bytescnt(), 1u, "bytescnt after align from 1");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte after align");
        
        p.PBit1();  // 9 bits
        p.PBit1();  // 10 bits
        p.PBit1();  // 11 bits
        p.align();  // Should go to 16 bits
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "align from 11 to 16");
        TEST_ASSERT_EQ(p.bytescnt(), 2u, "bytescnt after align from 11");
        TEST_PASS("align() from various positions");
    }
    
    // Test 2: align() in reverse mode
    // In reverse mode align() rounds DOWN to the previous byte boundary
    {
        u8 buf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        VHBitPtr p(buf, 16, true, sizeof(buf) * 8);  // Start at byte boundary in reverse
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "reverse start at 16");
        
        p.align();  // Already aligned
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "reverse align at boundary");
        
        // Go back a few bits
        p.GBit();  // 15
        p.GBit();  // 14
        p.GBit();  // 13
        p.align();  // reverse align rounds DOWN: 13 -> 8
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "reverse align from 13 rounds down to 8");
        TEST_PASS("align() in reverse mode (rounds down)");
    }
    
    // Test 3: bytescnt() calculation
    {
        u8 buf[4] = {};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        TEST_ASSERT_EQ(p.bytescnt(), 0u, "bytescnt at 0 bits");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte at 0 bits");
        
        p.PBit1();  // 1 bit
        TEST_ASSERT_EQ(p.bytescnt(), 1u, "bytescnt at 1 bit (partial)");
        TEST_ASSERT_EQ(p.lastbyte(), 1u, "lastbyte at 1 bit");
        
        p.PBit1(); p.PBit1(); p.PBit1(); p.PBit1();  // 5 bits
        p.PBit1(); p.PBit1(); p.PBit1();  // 8 bits
        TEST_ASSERT_EQ(p.bytescnt(), 1u, "bytescnt at 8 bits");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte at 8 bits");
        
        p.PBit1();  // 9 bits
        TEST_ASSERT_EQ(p.bytescnt(), 2u, "bytescnt at 9 bits");
        TEST_ASSERT_EQ(p.lastbyte(), 1u, "lastbyte at 9 bits");
        
        // 16 bits
        for (int i = 0; i < 7; ++i) p.PBit1();
        TEST_ASSERT_EQ(p.bytescnt(), 2u, "bytescnt at 16 bits");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte at 16 bits");
        
        TEST_PASS("bytescnt/lastbyte calculation");
    }
    
    // Test 4: align() then write byte-aligned data
    {
        u8 buf[8] = {};
        VHBitPtr w(buf, 0, false, sizeof(buf) * 8);
        
        w.P3Bts(7);  // 3 bits: 111
        w.align();   // Align to byte (5 padding bits)
        TEST_ASSERT_EQ(w.bitscnt(), 8u, "bitscnt after align");
        
        // Now write byte-aligned
        w.PByte(0xAA);
        w.PByte(0x55);
        TEST_ASSERT_EQ(w.bitscnt(), 24u, "bitscnt after 2 PByte post-align");
        
        // Read back
        VHBitPtr r(buf, 0, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.GBit(), 1u, "bit 0");
        TEST_ASSERT_EQ(r.GBit(), 1u, "bit 1");
        TEST_ASSERT_EQ(r.GBit(), 1u, "bit 2");
        r.align();  // Skip padding
        TEST_ASSERT_EQ(r.GByte(), 0xAAu, "Read byte 0xAA");
        TEST_ASSERT_EQ(r.GByte(), 0x55u, "Read byte 0x55");
        TEST_PASS("align then byte-aligned writes");
    }
    
    // Test 5: align() with constructor offset
    {
        u8 buf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        
        // Start at bit 3
        VHBitPtr p(buf, 3, false, sizeof(buf) * 8);
        TEST_ASSERT_EQ(p.bitscnt(), 3u, "constructor at bit 3");
        
        p.align();
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "align from bit 3 to 8");
        
        // Read aligned byte
        u8 val = p.GByte();
        TEST_ASSERT_EQ(val, 0xFFu, "Read byte after align");
        TEST_PASS("align with constructor offset");
    }
    
    // Test 6: Multiple aligns in sequence
    {
        u8 buf[8] = {};
        VHBitPtr p(buf, 0, false, sizeof(buf) * 8);
        
        p.PBit1();  // 1
        p.align();  // 8
        p.align();  // Still 8 (idempotent)
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "double align");
        
        p.PBit1();  // 9
        p.PBit1();  // 10
        p.align();  // 16
        p.align();  // Still 16
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "double align after more bits");
        TEST_PASS("Multiple aligns idempotent");
    }
    
    // Test 7: bytescnt with reverse mode
    {
        u8 buf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        VHBitPtr p(buf, 16, true, sizeof(buf) * 8);  // 16 bits in reverse
        
        TEST_ASSERT_EQ(p.bytescnt(), 2u, "reverse bytescnt at 16");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "reverse lastbyte at 16");
        
        p.GBit();  // 15
        TEST_ASSERT_EQ(p.bytescnt(), 2u, "reverse bytescnt at 15");
        TEST_ASSERT_EQ(p.lastbyte(), 1u, "reverse lastbyte at 15");
        
        // align() in reverse rounds DOWN: 15 -> 8
        p.align();
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "reverse align rounds down 15->8");
        TEST_ASSERT_EQ(p.bytescnt(), 1u, "reverse bytescnt at 8 after align");
        TEST_PASS("bytescnt/lastbyte in reverse (align rounds down)");
    }
    
    fprintf(stderr, "\n=== All alignment tests passed ===\n");
    return 0;
}
