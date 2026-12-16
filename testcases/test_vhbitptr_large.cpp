// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_large.cpp                                                                //
// ---------------------------------------------------------------------------------------- //
//   Large bitstream tests (>64K bits) for VHBitPtr u32 bcnt                                //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

int main() {
    // Test 1: 100,000 bits (exceeds u16 max of 65535)
    {
        const u32 BIG_BITS = 100000;
        const u32 BIG_BYTES = (BIG_BITS + 7) / 8;
        u8* buf = new u8[BIG_BYTES];
        clear_buffer(buf, BIG_BYTES);
        
        VHBitPtr w(buf, 0, false, BIG_BITS);
        for (u32 i = 0; i < BIG_BITS; ++i) {
            w.PBit1();
        }
        TEST_ASSERT_EQ(w.bitscnt(), BIG_BITS, "bitscnt after 100k PBit1");
        TEST_ASSERT_EQ(w.bytescnt(), BIG_BYTES, "bytescnt after 100k bits");
        
        // Verify all bits are 1
        VHBitPtr r(buf, 0, false, BIG_BITS);
        u32 count = 0;
        while (r.bitscnt() < BIG_BITS) {
            TEST_ASSERT_EQ(r.GBit(), 1u, "All bits should be 1");
            count++;
        }
        TEST_ASSERT_EQ(count, BIG_BITS, "Read back all 100k bits");
        
        delete[] buf;
        TEST_PASS("100,000 bits write/read");
    }
    
    // Test 2: 200,000 bits with mixed operations
    {
        const u32 BIG_BITS = 200000;
        const u32 BIG_BYTES = (BIG_BITS + 7) / 8;
        u8* buf = new u8[BIG_BYTES];
        clear_buffer(buf, BIG_BYTES);
        
        VHBitPtr w(buf, 0, false, BIG_BITS);
        // Write pattern: 0xAA, 0x55 repeating
        for (u32 i = 0; i < BIG_BITS / 16; ++i) {
            w.PByte(0xAA);
            w.PByte(0x55);
        }
        TEST_ASSERT_EQ(w.bitscnt(), (BIG_BITS / 16) * 16, "bitscnt after pattern write");
        
        VHBitPtr r(buf, 0, false, BIG_BITS);
        for (u32 i = 0; i < BIG_BITS / 16; ++i) {
            TEST_ASSERT_EQ(r.GByte(), 0xAAu, "Pattern 0xAA");
            TEST_ASSERT_EQ(r.GByte(), 0x55u, "Pattern 0x55");
        }
        TEST_ASSERT_EQ(r.bitscnt(), (BIG_BITS / 16) * 16, "bitscnt after pattern read");
        
        delete[] buf;
        TEST_PASS("200,000 bits pattern write/read");
    }
    
    // Test 3: Constructor with large bit offset
    {
        const u32 OFFSET = 70000;
        const u32 BUF_BYTES = (OFFSET + 7) / 8;
        u8* buf = new u8[BUF_BYTES];
        clear_buffer(buf, BUF_BYTES);
        VHBitPtr p(buf, OFFSET, false, BUF_BYTES * 8);
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "constructor with 70000 bit offset");
        delete[] buf;
        TEST_PASS("Constructor with large offset");
    }
    
    // Test 4: set() with large bit offset
    {
        const u32 OFFSET = 80000;
        const u32 BUF_BYTES = (OFFSET + 7) / 8;
        u8* buf = new u8[BUF_BYTES];
        clear_buffer(buf, BUF_BYTES);
        VHBitPtr p;
        p.set(buf, OFFSET, false, BUF_BYTES * 8);
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "set() with 80000 bit offset");
        delete[] buf;
        TEST_PASS("set() with large offset");
    }
    
    // Test 5: Peek (TByte uses psh/pop internally) with large bcnt
    // Need buffer large enough for the bit offset
    {
        const u32 OFFSET = 50000;
        const u32 BUF_BYTES = (OFFSET + 8 + 7) / 8;  // offset + 1 byte for peek
        u8* buf = new u8[BUF_BYTES];
        clear_buffer(buf, BUF_BYTES);
        
        VHBitPtr p(buf, OFFSET, false, BUF_BYTES * 8);
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "initial large bcnt");
        
        // TByte uses psh/pop internally
        u8 peeked = p.TByte();
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "bcnt unchanged after TByte peek");
        TEST_ASSERT_EQ(peeked, 0u, "peeked value is 0");
        
        // Actually write
        p.PByte(0xFF);
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET + 8, "bcnt after PByte");
        
        delete[] buf;
        TEST_PASS("Peek with large bcnt");
    }
    
    // Test 6: Reverse mode with large bcnt
    {
        const u32 BIG_BITS = 100000;
        const u32 BIG_BYTES = (BIG_BITS + 7) / 8;
        u8* buf = new u8[BIG_BYTES];
        clear_buffer(buf, BIG_BYTES);
        
        // Pre-fill with pattern
        for (u32 i = 0; i < BIG_BYTES; ++i) {
            buf[i] = (i % 2) ? 0x55 : 0xAA;
        }
        
        VHBitPtr r(buf, 90000, true, BIG_BITS);  // Start at bit 90000 in reverse
        TEST_ASSERT_EQ(r.bitscnt(), 90000u, "reverse constructor large offset");
        
        // Read a few bits in reverse
        u8 b1 = r.GBit();
        u8 b2 = r.GBit();
        TEST_ASSERT_EQ(r.bitscnt(), 89998u, "bcnt decremented in reverse");
        
        delete[] buf;
        TEST_PASS("Reverse mode with large bcnt");
    }
    
    // Test 7: align() with large bcnt
    {
        const u32 OFFSET = 100010;
        const u32 BUF_BYTES = (OFFSET + 7) / 8;
        u8* buf = new u8[BUF_BYTES];
        clear_buffer(buf, BUF_BYTES);
        VHBitPtr p(buf, OFFSET, false, BUF_BYTES * 8);  // Not byte aligned
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "unaligned large bcnt");
        
        p.align();
        TEST_ASSERT_EQ(p.bitscnt(), 100016u, "aligned to next byte boundary");
        TEST_ASSERT_EQ(p.bitscnt() % 8, 0u, "bcnt is multiple of 8");
        delete[] buf;
        TEST_PASS("align() with large bcnt");
    }
    
    // Test 8: bytescnt() and lastbyte() with large bcnt
    {
        const u32 OFFSET = 100000;
        const u32 BUF_BYTES = (OFFSET + 8 + 7) / 8;
        u8* buf = new u8[BUF_BYTES];
        clear_buffer(buf, BUF_BYTES);
        
        VHBitPtr p(buf, OFFSET, false, BUF_BYTES * 8);
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET, "bitscnt");
        TEST_ASSERT_EQ(p.bytescnt(), 12500u, "bytescnt = 100000/8 = 12500");
        TEST_ASSERT_EQ(p.lastbyte(), 0u, "lastbyte = 0 (100000 % 8 = 0)");
        
        p.PBit1();  // Now 100001 bits
        TEST_ASSERT_EQ(p.bitscnt(), OFFSET + 1, "bitscnt +1");
        TEST_ASSERT_EQ(p.bytescnt(), 12501u, "bytescnt = 12500 + 1 partial");
        TEST_ASSERT_EQ(p.lastbyte(), 1u, "lastbyte = 1 (partial byte)");
        
        delete[] buf;
        TEST_PASS("bytescnt/lastbyte with large bcnt");
    }
    
    fprintf(stderr, "\n=== All large bitstream tests passed ===\n");
    return 0;
}
