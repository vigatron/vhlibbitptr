// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_reverse.cpp                                                              //
// ---------------------------------------------------------------------------------------- //
//   Reverse mode (LSB->MSB) tests for VHBitPtr                                             //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

int main() {
    // Test 1: Reverse PBit / GBit
    // In reverse mode, bcnt starts at the end and decrements.
    // For a 1-byte buffer (8 bits), start at bcnt=8 to write/read bits 7..0
    // Reverse writes LSB-first within each byte: mask1[7]=0x01, mask1[6]=0x02, mask1[5]=0x04...
    {
        u8 buf[1] = {};
        VHBitPtr w(buf, 8, true, sizeof(buf) * 8);  // reverse mode, start at bit 8 (end of byte)
        w.PBit1();  // bcnt:8->7, writes to mask1[7]=0x01 (LSB)
        w.PBit0();  // bcnt:7->6, clears mask1[6]=0x02
        w.PBit1();  // bcnt:6->5, writes to mask1[5]=0x04
        TEST_ASSERT_EQ(w.bitscnt(), 5u, "bitscnt after 3 PBit reverse (8->5)");
        
        // Buffer has bits 0 and 2 set: 0b00000101 = 0x05
        TEST_ASSERT_EQ(buf[0], 0x05u, "buffer content after reverse PBit");
        
        // Read back from the same position
        VHBitPtr r(buf, 8, true, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit reverse 1 (bit 0 of byte)");
        TEST_ASSERT_EQ(r.GBit(), 0u, "GBit reverse 0 (bit 1 of byte)");
        TEST_ASSERT_EQ(r.GBit(), 1u, "GBit reverse 1 (bit 2 of byte)");
        TEST_PASS("Reverse PBit/GBit");
    }
    
    // Test 2: Reverse PByte / GByte
    // PByte writes value bits MSB-first (0x80, 0x40, ..., 0x01)
    // In reverse, each PBit writes to buffer at current bcnt (decremented first)
    // Starting at bcnt=16: writes to buf[1] (bits 15..8), then buf[0] (bits 7..0)
    // Within each byte: reverse writes LSB-first (mask1[7]=0x01, mask1[6]=0x02, ...)
    {
        u8 buf[2] = {};
        VHBitPtr w(buf, 16, true, sizeof(buf) * 8);  // 2 bytes = 16 bits
        w.PByte(0x80);  // 10000000 -> value MSB=1
        w.PByte(0x01);  // 00000001 -> value LSB=1
        
        // First PByte(0x80) at bcnt=16->8: writes to buf[1]
        // Value bit 7=1 -> buffer bit 0 of buf[1] = 0x01
        // Value bits 6-0=0 -> buffer bits 1-7 of buf[1] = 0
        // Result: buf[1] = 0x01
        
        // Second PByte(0x01) at bcnt=8->0: writes to buf[0]
        // Value bit 0=1 -> buffer bit 7 of buf[0] = 0x80
        // Value bits 7-1=0 -> buffer bits 0-6 of buf[0] = 0
        // Result: buf[0] = 0x80
        TEST_ASSERT_EQ(buf[0], 0x80u, "reverse PByte 0x01 stored in byte 0");
        TEST_ASSERT_EQ(buf[1], 0x01u, "reverse PByte 0x80 stored in byte 1");
        
        VHBitPtr r(buf, 16, true, sizeof(buf) * 8);
        // GByte in reverse reads bits LSB-first within each byte
        // Since PByte writes value MSB->byte LSB, GByte reads byte LSB->value MSB
        // This effectively bit-reverses the byte
        // 0x80 (10000000) bit-reversed = 0x01 (00000001)
        // 0x01 (00000001) bit-reversed = 0x80 (10000000)
        u8 gb1 = r.GByte();
        TEST_ASSERT_EQ(gb1, 0x01u, "reverse GByte reads back bit-reversed 0x80 -> 0x01");
        u8 gb2 = r.GByte();
        TEST_ASSERT_EQ(gb2, 0x80u, "reverse GByte reads back bit-reversed 0x01 -> 0x80");
        TEST_PASS("Reverse PByte/GByte (bit-reversed)");
    }
    
    // Test 3: Reverse PHalf / GHalf
    // PHalf writes 4 bits MSB-first (0x8, 0x4, 0x2, 0x1)
    // In reverse starting at bcnt=8: writes to bits 7,6,5,4 of buf[0] (mask1 indices 7,6,5,4)
    // mask1[7]=0x01(bit0), mask1[6]=0x02(bit1), mask1[5]=0x04(bit2), mask1[4]=0x08(bit3)
    // GHalf reads 4 bits LSB-first within nibble
    {
        u8 buf[1] = {};
        VHBitPtr w(buf, 8, true, sizeof(buf) * 8);  // 1 byte = 8 bits
        w.PHalf(0x09);  // 1001 (bits 3,0 set)
        TEST_ASSERT_EQ(w.bitscnt(), 4u, "bitscnt after PHalf reverse (8->4)");
        
        // PHalf(0x09) at bcnt=8->4: writes to bits 7,6,5,4 via mask1[7]=0x01, mask1[6]=0x02, mask1[5]=0x04, mask1[4]=0x08
        // Value bit 3 (0x08)=1 -> buffer bit 0 (mask1[7]=0x01)
        // Value bit 2 (0x04)=0 -> buffer bit 1 (mask1[6]=0x02)
        // Value bit 1 (0x02)=0 -> buffer bit 2 (mask1[5]=0x04)
        // Value bit 0 (0x01)=1 -> buffer bit 3 (mask1[4]=0x08)
        // Result: buf[0] bits 0,3 set = 0x09
        TEST_ASSERT_EQ(buf[0], 0x09u, "reverse PHalf stored");
        
        VHBitPtr r(buf, 8, true, sizeof(buf) * 8);
        // GHalf reads 4 bits LSB-first: reads buf[0] bits 7,6,5,4 as value bits 0,1,2,3
        // But wait - GHalf in reverse calls G2Bts twice, which calls GBit 4 times
        // GBit reads mask1[bcnt&7] where bcnt goes 7,6,5,4
        // mask1[7]=0x01(bit0), mask1[6]=0x02(bit1), mask1[5]=0x04(bit2), mask1[4]=0x08(bit3)
        // buf[0]=0x09 = 00001001 -> bits 0,3=1
        // Read order: bit0=1, bit1=0, bit2=0, bit3=1 -> value = 1001 = 0x09
        u8 gh = r.GHalf();
        TEST_ASSERT_EQ(gh, 0x09u, "reverse GHalf reads back 0x09");
        TEST_PASS("Reverse PHalf/GHalf");
    }
    
    // Test 4: Reverse PWord / GWord
    // PWord writes high byte first (PByte(0xAB)), then low byte (PByte(0xCD)).
    // In reverse starting at bcnt=32:
    //   PByte(0xAB) at bcnt=32->24 writes to buf[3] -> bit-reversed = 0xD5
    //   PByte(0xCD) at bcnt=24->16 writes to buf[2] -> bit-reversed = 0xB3
    // GWord reads:
    //   First GByte reads buf[3] -> 0xD5 (bit-reversed read = raw byte)
    //   Second GByte reads buf[2] -> 0xB3
    //   Result = 0xD5 | (0xB3<<8) = 0xB3D5
    {
        u8 buf[4] = {};
        VHBitPtr w(buf, 32, true, sizeof(buf) * 8);  // 4 bytes = 32 bits
        w.PWord(0xABCD);
        TEST_ASSERT_EQ(w.bitscnt(), 16u, "bitscnt after PWord reverse (32->16)");
        
        VHBitPtr r(buf, 32, true, sizeof(buf) * 8);
        u16 result = r.GWord();
        // Result is bit-reversed bytes, with byte order swapped
        // 0xAB bit-reversed = 0xD5, 0xCD bit-reversed = 0xB3
        // Byte order swapped: 0xD5 | (0xB3<<8) = 0xB3D5
        TEST_ASSERT_EQ_U16(result, 0xB3D5u, "reverse GWord returns bit-reversed swapped bytes");
        TEST_PASS("Reverse PWord/GWord");
    }
    
    // Test 5: Reverse with initial offset (reading pre-filled buffer)
    // In reverse, GBit reads LSB-first within each byte.
    // Starting at bcnt=16: first reads buf[1] bit 0 (LSB), then bit 1, ..., bit 7 (MSB)
    {
        u8 buf[2] = {0xAA, 0x55};  // byte0=10101010 (0xAA), byte1=01010101 (0x55)
        // Read in reverse from bit 16 (end of buffer)
        VHBitPtr r(buf, 16, true, sizeof(buf) * 8);
        TEST_ASSERT_EQ(r.bitscnt(), 16u, "reverse constructor at end");
        
        // Reading reverse from bit 16: first reads buf[1] bit 0 (LSB of 0x55), then bit 1, etc.
        // byte1 = 0x55 = 01010101, LSB-first: 1,0,1,0,1,0,1,0
        u8 b0 = r.GBit();  // bit 0 of 0x55 = 1
        u8 b1 = r.GBit();  // bit 1 of 0x55 = 0
        u8 b2 = r.GBit();  // bit 2 of 0x55 = 1
        u8 b3 = r.GBit();  // bit 3 of 0x55 = 0
        u8 b4 = r.GBit();  // bit 4 of 0x55 = 1
        u8 b5 = r.GBit();  // bit 5 of 0x55 = 0
        u8 b6 = r.GBit();  // bit 6 of 0x55 = 1
        u8 b7 = r.GBit();  // bit 7 of 0x55 (MSB) = 0
        TEST_ASSERT_EQ(b0, 1u, "rev byte1 bit 0 (LSB)");
        TEST_ASSERT_EQ(b1, 0u, "rev byte1 bit 1");
        TEST_ASSERT_EQ(b2, 1u, "rev byte1 bit 2");
        TEST_ASSERT_EQ(b3, 0u, "rev byte1 bit 3");
        TEST_ASSERT_EQ(b4, 1u, "rev byte1 bit 4");
        TEST_ASSERT_EQ(b5, 0u, "rev byte1 bit 5");
        TEST_ASSERT_EQ(b6, 1u, "rev byte1 bit 6");
        TEST_ASSERT_EQ(b7, 0u, "rev byte1 bit 7 (MSB)");
        TEST_PASS("Reverse read pre-filled buffer");
    }
    
    // Test 6: Switching direction with setr()
    // setr() only changes direction, doesn't move the bit position.
    // Writing in the new direction continues from the current position.
    {
        u8 buf[2] = {};
        VHBitPtr p(buf, 8, false, sizeof(buf) * 8);  // Start forward at bit 8 (byte 1)
        p.PByte(0xFF);  // Write to byte 1 (forward)
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "forward bitscnt");
        TEST_ASSERT_EQ(buf[1], 0xFFu, "byte 1 after forward PByte");
        
        p.setr(true);  // Switch to reverse at bit 16
        p.PByte(0x00);  // Write in reverse from bit 16 (overwrites byte 1)
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "bitscnt after reverse write (16->8)");
        
        // Reverse PByte(0x00) overwrote byte 1 with zeros
        TEST_ASSERT_EQ(buf[1], 0x00u, "byte 1 after reverse PByte(0x00)");
        TEST_ASSERT_EQ(buf[0], 0x00u, "byte 0 unchanged");
        TEST_PASS("setr() direction switch");
    }
    
    fprintf(stderr, "\n=== All reverse mode tests passed ===\n");
    return 0;
}
