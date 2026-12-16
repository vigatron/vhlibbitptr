// ---------------------------------------------------------------------------------------- //
//   VHBitPtr.cpp                                                                           //
// ---------------------------------------------------------------------------------------- //
//   Implementation of VHBitPtr class                                                       //
// ---------------------------------------------------------------------------------------- //

#include "VHBitPtr.hpp"

namespace vhlib {

VHBitPtr::VHBitPtr()
    : mask0{ 0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE }
    , mask1{ 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 }
    , ptr(nullptr), bcnt(0), cap_bits(0), rv(false)
    , cb_(nullptr), cb_user_(nullptr)
{ }

VHBitPtr::VHBitPtr(u8 *pa, u32 bits, bool rev, u32 capacity_bits)
    : VHBitPtr()
{
    set(pa, bits, rev, capacity_bits);
}

void VHBitPtr::set(u8 *pa, u32 bits, bool rev, u32 capacity_bits) {
    ptr = pa;
    bcnt = bits;
    rv = rev;
    cap_bits = capacity_bits;
}

void VHBitPtr::setCapacity(u32 capacity_bits) noexcept {
    cap_bits = capacity_bits;
}

void VHBitPtr::setSafetyCallback(SafetyCallback cb, void* user) noexcept {
    cb_ = cb;
    cb_user_ = user;
}

SafetyCallback VHBitPtr::safetyCallback() const noexcept {
    return cb_;
}

void* VHBitPtr::safetyUser() const noexcept {
    return cb_user_;
}

void VHBitPtr::report(SafetyError code) noexcept {
    if (cb_ != nullptr) {
        cb_(cb_user_, code, this);
    }
}

bool VHBitPtr::checkAccess(u32 width) noexcept {
    if (ptr == nullptr) {
        report(SafetyError::NullPointer);
        return false;
    }
    if (rv) {
        if (bcnt < width) {
            report(SafetyError::BitUnderflow);
            return false;
        }
        if (bcnt > cap_bits) {
            report(SafetyError::OutOfBounds);
            return false;
        }
        return true;
    }
    if (width > UINT32_MAX - bcnt) {
        report(SafetyError::BitOverflow);
        return false;
    }
    if (bcnt > cap_bits || width > cap_bits - bcnt) {
        report(SafetyError::OutOfBounds);
        return false;
    }
    return true;
}

void VHBitPtr::writeBitRaw(u8 bit) {
    if (rv) bcnt--;
    if (bit) *addr() |= msk1();
    else     *addr() &= msk0();
    if (!rv) bcnt++;
}

void VHBitPtr::writeBitsRaw(u8 v, u8 mask) {
    while (mask) {
        writeBitRaw((v & mask) ? 1 : 0);
        mask >>= 1;
    }
}

void VHBitPtr::PBit0() {
    if (!checkAccess(1)) return;
    writeBitRaw(0);
}

void VHBitPtr::PBit1() {
    if (!checkAccess(1)) return;
    writeBitRaw(1);
}

void VHBitPtr::PBit(u8 b) {
    if (!checkAccess(1)) return;
    writeBitRaw(b ? 1 : 0);
}

void VHBitPtr::P2Bts(u8 v) {
    if (!checkAccess(2)) return;
    writeBitsRaw(v, 0x02);
}

void VHBitPtr::P3Bts(u8 v) {
    if (!checkAccess(3)) return;
    writeBitsRaw(v, 0x04);
}

void VHBitPtr::PHalf(u8 v) {
    if (!checkAccess(4)) return;
    writeBitsRaw(v, 0x08);
}

void VHBitPtr::P5Bts(u8 v) {
    if (!checkAccess(5)) return;
    writeBitsRaw(v, 0x10);
}

void VHBitPtr::P6Bts(u8 v) {
    if (!checkAccess(6)) return;
    writeBitsRaw(v, 0x20);
}

void VHBitPtr::P7Bts(u8 v) {
    if (!checkAccess(7)) return;
    writeBitsRaw(v, 0x40);
}

void VHBitPtr::PByte(u8 v) {
    if (!checkAccess(8)) return;
    writeBitsRaw(v, 0x80);
}

void VHBitPtr::PWord(u16 w) {
    if (!checkAccess(16)) return;
    writeBitsRaw(static_cast<u8>((w >> 8) & 0xFF), 0x80);
    writeBitsRaw(static_cast<u8>(w & 0xFF), 0x80);
}

u8 VHBitPtr::readBitRaw() {
    if (rv) bcnt--;
    u8 r = DBit();
    if (!rv) bcnt++;
    return r;
}

u8 VHBitPtr::readBitsRaw(u8 width) {
    u8 r = 0;
    if (!rv) {
        while (width--) {
            r <<= 1;
            r |= readBitRaw();
        }
    } else {
        u8 i = 0;
        while (width--) {
            r |= static_cast<u8>(readBitRaw() << i);
            i++;
        }
    }
    return r;
}

u16 VHBitPtr::readWordRaw() {
    u16 r = static_cast<u16>(readBitsRaw(8) << (rv ? 0 : 8));
    r |= static_cast<u16>(readBitsRaw(8) << (rv ? 8 : 0));
    return r;
}

u8 VHBitPtr::peekBits(u32 width) {
    if (!checkAccess(width)) return 0;
    u32 saved = bcnt;
    u8 r = readBitsRaw(static_cast<u8>(width));
    bcnt = saved;
    return r;
}

u16 VHBitPtr::peekWord() {
    if (!checkAccess(16)) return 0;
    u32 saved = bcnt;
    u16 r = readWordRaw();
    bcnt = saved;
    return r;
}

u8 VHBitPtr::GBit() {
    if (!checkAccess(1)) return 0;
    return readBitRaw();
}

u8 VHBitPtr::G2Bts() {
    if (!checkAccess(2)) return 0;
    return readBitsRaw(2);
}

u8 VHBitPtr::G3Bts() {
    if (!checkAccess(3)) return 0;
    return readBitsRaw(3);
}

u8 VHBitPtr::GHalf() {
    if (!checkAccess(4)) return 0;
    return readBitsRaw(4);
}

u8 VHBitPtr::G5Bts() {
    if (!checkAccess(5)) return 0;
    return readBitsRaw(5);
}

u8 VHBitPtr::G6Bts() {
    if (!checkAccess(6)) return 0;
    return readBitsRaw(6);
}

u8 VHBitPtr::G7Bts() {
    if (!checkAccess(7)) return 0;
    return readBitsRaw(7);
}

u8 VHBitPtr::GByte() {
    if (!checkAccess(8)) return 0;
    return readBitsRaw(8);
}

u16 VHBitPtr::GWord() {
    if (!checkAccess(16)) return 0;
    return readWordRaw();
}

u8 VHBitPtr::TBit() {
    return peekBits(1);
}

u8 VHBitPtr::T2Bts() {
    return peekBits(2);
}

u8 VHBitPtr::T3Bts() {
    return peekBits(3);
}

u8 VHBitPtr::THalf() {
    return peekBits(4);
}

u8 VHBitPtr::T5Bts() {
    return peekBits(5);
}

u8 VHBitPtr::T6Bts() {
    return peekBits(6);
}

u8 VHBitPtr::T7Bts() {
    return peekBits(7);
}

u8 VHBitPtr::TByte() {
    return peekBits(8);
}

u16 VHBitPtr::TWord() {
    return peekWord();
}

u32 VHBitPtr::bitscnt() {
    return bcnt;
}

u32 VHBitPtr::bytescnt() {
    return (bcnt >> 3) + lastbyte();
}

u8 VHBitPtr::lastbyte() {
    return static_cast<u8>((bcnt & 7) ? 1 : 0);
}

void VHBitPtr::setr(bool r) {
    if (r && bcnt == 0) {
        report(SafetyError::InvalidArgument);
        return;
    }
    rv = r;
}

void VHBitPtr::align() {
    if (bcnt > cap_bits) {
        report(SafetyError::OutOfBounds);
        return;
    }
    if (rv) {
        bcnt &= ~7u;
        return;
    }
    if ((bcnt & 7u) == 0) {
        return;
    }
    if (bcnt > UINT32_MAX - 7u) {
        report(SafetyError::AlignOverflow);
        return;
    }
    u32 next = (bcnt + 7u) & ~7u;
    if (next > cap_bits) {
        report(SafetyError::OutOfBounds);
        return;
    }
    bcnt = next;
}

u8 *VHBitPtr::addr() {
    return ptr + (bcnt >> 3);
}

u8 VHBitPtr::msk0() {
    return mask0[bcnt & 0x7];
}

u8 VHBitPtr::msk1() {
    return mask1[bcnt & 0x7];
}

u8 VHBitPtr::DBit() {
    return (*addr() & msk1()) ? 1 : 0;
}

} // namespace vhlib
