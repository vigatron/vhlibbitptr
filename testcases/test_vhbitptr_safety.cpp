// ---------------------------------------------------------------------------------------- //
//   test_vhbitptr_safety.cpp                                                               //
// ---------------------------------------------------------------------------------------- //
//   Safety checks and callback tests for VHBitPtr                                          //
// ---------------------------------------------------------------------------------------- //

#include "common/test_common.hpp"

struct CallbackState {
    int count = 0;
    SafetyError last = SafetyError::None;
    const VHBitPtr* self = nullptr;
    void* user = nullptr;
};

static void safetyCallback(void* user, SafetyError code, const VHBitPtr* self) noexcept {
    CallbackState* st = static_cast<CallbackState*>(user);
    st->count++;
    st->last = code;
    st->self = self;
    st->user = user;
}

int main() {
    // Test 1: null pointer
    {
        VHBitPtr p;
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.GBit(), 0u, "GBit on null returns 0");
        TEST_ASSERT_EQ(st.count, 1, "null callback count");
        TEST_ASSERT(st.last == SafetyError::NullPointer, "null error code");
        TEST_ASSERT(st.self == &p, "callback self pointer");
        TEST_ASSERT(st.user == &st, "callback user context");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "null GBit does not change bcnt");

        p.PBit1();
        TEST_ASSERT_EQ(st.count, 2, "null PBit1 callback count");
        TEST_ASSERT(st.last == SafetyError::NullPointer, "null PBit1 error code");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "null PBit1 does not change bcnt");

        p.set(nullptr, 0, false, 8);
        p.PByte(0xFF);
        TEST_ASSERT_EQ(st.count, 3, "set(nullptr) PByte callback count");
        TEST_ASSERT(st.last == SafetyError::NullPointer, "set(nullptr) error code");
        TEST_PASS("null pointer safety");
    }

    // Test 2: forward capacity bounds
    {
        u8 buf[1] = {0x00};
        VHBitPtr p(buf, 0, false, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        p.PByte(0xAA);
        TEST_ASSERT_EQ(st.count, 0, "valid PByte no callback");
        TEST_ASSERT_EQ(buf[0], 0xAAu, "valid PByte writes data");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "valid PByte advances bcnt");

        p.PBit1();
        TEST_ASSERT_EQ(st.count, 1, "write past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "write past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "write past capacity keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0xAAu, "write past capacity keeps buffer");

        TEST_ASSERT_EQ(p.GBit(), 0u, "read past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 2, "read past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "read past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "read past capacity keeps bcnt");

        p.set(buf, 4, false, 8);
        p.PByte(0xFF);
        TEST_ASSERT_EQ(st.count, 3, "partial range write callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "partial range write error");
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "partial range write keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0xAAu, "partial range write keeps buffer");

        p.set(buf, 0, false, 8);
        TEST_ASSERT_EQ_U16(p.GWord(), 0u, "GWord past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 4, "GWord past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "GWord past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "GWord past capacity keeps bcnt");
        TEST_PASS("forward capacity bounds");
    }

    // Test 3: arithmetic overflow with maximum capacity
    {
        u8 buf[1] = {0x00};
        VHBitPtr p(buf, 0xFFFFFFFFu, false, 0xFFFFFFFFu);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.GBit(), 0u, "overflow GBit returns 0");
        TEST_ASSERT_EQ(st.count, 1, "overflow GBit callback");
        TEST_ASSERT(st.last == SafetyError::BitOverflow, "overflow GBit error");
        TEST_ASSERT_EQ(p.bitscnt(), 0xFFFFFFFFu, "overflow GBit keeps bcnt");

        p.PBit1();
        TEST_ASSERT_EQ(st.count, 2, "overflow PBit1 callback");
        TEST_ASSERT(st.last == SafetyError::BitOverflow, "overflow PBit1 error");
        TEST_ASSERT_EQ(p.bitscnt(), 0xFFFFFFFFu, "overflow PBit1 keeps bcnt");

        p.set(buf, 0xFFFFFFF9u, false, 0xFFFFFFFFu);
        p.align();
        TEST_ASSERT_EQ(st.count, 3, "align overflow callback");
        TEST_ASSERT(st.last == SafetyError::AlignOverflow, "align overflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 0xFFFFFFF9u, "align overflow keeps bcnt");
        TEST_PASS("arithmetic overflow safety");
    }

    // Test 4: reverse underflow
    {
        u8 buf[1] = {0x00};
        VHBitPtr p(buf, 0, true, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.GBit(), 0u, "reverse underflow GBit returns 0");
        TEST_ASSERT_EQ(st.count, 1, "reverse underflow callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse underflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "reverse underflow keeps bcnt");

        p.set(buf, 1, true, 8);
        TEST_ASSERT_EQ(p.GBit(), 0u, "reverse valid last bit");
        TEST_ASSERT_EQ(st.count, 1, "reverse valid bit no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "reverse valid bit decrements bcnt");

        TEST_ASSERT_EQ(p.GBit(), 0u, "reverse second underflow returns 0");
        TEST_ASSERT_EQ(st.count, 2, "reverse second underflow callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse second underflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "reverse second underflow keeps bcnt");

        p.set(buf, 8, true, 8);
        p.PByte(0x01);
        TEST_ASSERT_EQ(st.count, 2, "reverse valid PByte no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "reverse PByte decrements bcnt");
        p.PBit1();
        TEST_ASSERT_EQ(st.count, 3, "reverse PBit after PByte underflow");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse PBit underflow error");
        TEST_PASS("reverse underflow safety");
    }

    // Test 5: reverse capacity bounds
    {
        u8 buf[1] = {0x00};
        VHBitPtr p(buf, 16, true, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.GBit(), 0u, "reverse OOB GBit returns 0");
        TEST_ASSERT_EQ(st.count, 1, "reverse OOB callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "reverse OOB error");
        TEST_ASSERT_EQ(p.bitscnt(), 16u, "reverse OOB keeps bcnt");
        TEST_PASS("reverse capacity bounds");
    }

    // Test 6: multi-bit preflight has no partial writes
    {
        u8 buf[2] = {0x00, 0x00};
        VHBitPtr p(buf, 4, false, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        p.PWord(0xFFFF);
        TEST_ASSERT_EQ(st.count, 1, "PWord preflight callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "PWord preflight error");
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "PWord preflight keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0x00u, "PWord preflight keeps buf[0]");
        TEST_ASSERT_EQ(buf[1], 0x00u, "PWord preflight keeps buf[1]");

        p.set(buf, 4, true, 8);
        p.PWord(0xFFFF);
        TEST_ASSERT_EQ(st.count, 2, "reverse PWord preflight callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse PWord preflight error");
        TEST_ASSERT_EQ(p.bitscnt(), 4u, "reverse PWord preflight keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0x00u, "reverse PWord preflight keeps buf[0]");
        TEST_ASSERT_EQ(buf[1], 0x00u, "reverse PWord preflight keeps buf[1]");

        p.set(buf, 0, false, 8);
        TEST_ASSERT_EQ_U16(p.GWord(), 0u, "GWord preflight returns 0");
        TEST_ASSERT_EQ(st.count, 3, "GWord preflight callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "GWord preflight error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "GWord preflight keeps bcnt");
        TEST_PASS("multi-bit preflight");
    }

    // Test 7: peek error handling
    {
        u8 buf[1] = {0xFF};
        VHBitPtr p(buf, 0, false, 4);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.TByte(), 0u, "TByte past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 1, "TByte past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "TByte past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "TByte past capacity keeps bcnt");

        p.set(buf, 0, false, 8);
        TEST_ASSERT_EQ(p.TByte(), 0xFFu, "TByte valid returns data");
        TEST_ASSERT_EQ(st.count, 1, "TByte valid no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "TByte valid keeps bcnt");

        p.set(buf, 0, true, 8);
        TEST_ASSERT_EQ(p.TBit(), 0u, "reverse TBit underflow returns 0");
        TEST_ASSERT_EQ(st.count, 2, "reverse TBit underflow callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse TBit underflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "reverse TBit underflow keeps bcnt");
        TEST_PASS("peek error handling");
    }

    // Test 8: align safety and reverse semantics
    {
        u8 buf[2] = {0x00, 0x00};
        VHBitPtr p(buf, 5, false, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        p.align();
        TEST_ASSERT_EQ(st.count, 0, "forward align valid no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "forward align rounds up");

        p.set(buf, 5, false, 4);
        p.align();
        TEST_ASSERT_EQ(st.count, 1, "forward align past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "forward align past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 5u, "forward align past capacity keeps bcnt");

        p.set(buf, 13, true, 16);
        p.align();
        TEST_ASSERT_EQ(st.count, 1, "reverse align valid no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "reverse align rounds down");

        p.set(buf, 13, true, 8);
        p.align();
        TEST_ASSERT_EQ(st.count, 2, "reverse align past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "reverse align past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 13u, "reverse align past capacity keeps bcnt");
        TEST_PASS("align safety");
    }

    // Test 9: null callback still aborts safely
    {
        u8 buf[1] = {0xAA};
        VHBitPtr p(buf, 8, false, 8);
        p.PBit1();
        TEST_ASSERT_EQ(p.bitscnt(), 8u, "null callback keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0xAAu, "null callback keeps buffer");
        TEST_PASS("null callback safe abort");
    }

    // Test 10: setr invalid argument
    {
        u8 buf[1] = {0x00};
        VHBitPtr p(buf, 0, false, 8);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        p.setr(true);
        TEST_ASSERT_EQ(st.count, 1, "setr invalid callback");
        TEST_ASSERT(st.last == SafetyError::InvalidArgument, "setr invalid error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "setr invalid keeps bcnt");

        p.PBit1();
        TEST_ASSERT_EQ(st.count, 1, "direction unchanged after invalid setr");
        TEST_ASSERT_EQ(buf[0], 0x80u, "still forward after invalid setr");
        TEST_PASS("setr invalid argument");
    }

    // Test 11: new read/peek widths safety
    {
        u8 buf[2] = {0xAA, 0x55};
        VHBitPtr p(buf, 0, false, 4);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.G5Bts(), 0u, "G5Bts past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 1, "G5Bts past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "G5Bts past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "G5Bts past capacity keeps bcnt");

        p.set(buf, 0, false, 6);
        TEST_ASSERT_EQ(p.T7Bts(), 0u, "T7Bts past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 2, "T7Bts past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "T7Bts past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "T7Bts past capacity keeps bcnt");

        p.set(buf, 0, false, 8);
        TEST_ASSERT_EQ_U16(p.TWord(), 0u, "TWord past capacity returns 0");
        TEST_ASSERT_EQ(st.count, 3, "TWord past capacity callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "TWord past capacity error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "TWord past capacity keeps bcnt");

        p.set(buf, 5, true, 8);
        TEST_ASSERT_EQ(p.G6Bts(), 0u, "reverse G6Bts underflow returns 0");
        TEST_ASSERT_EQ(st.count, 4, "reverse G6Bts underflow callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse G6Bts underflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 5u, "reverse G6Bts underflow keeps bcnt");

        p.set(buf, 2, true, 8);
        TEST_ASSERT_EQ(p.T3Bts(), 0u, "reverse T3Bts underflow returns 0");
        TEST_ASSERT_EQ(st.count, 5, "reverse T3Bts underflow callback");
        TEST_ASSERT(st.last == SafetyError::BitUnderflow, "reverse T3Bts underflow error");
        TEST_ASSERT_EQ(p.bitscnt(), 2u, "reverse T3Bts underflow keeps bcnt");
        TEST_PASS("new read/peek widths safety");
    }

    // Test 12: zero capacity means an empty buffer
    {
        u8 buf[1] = {0xAA};
        VHBitPtr p(buf, 0, false, 0);
        CallbackState st;
        p.setSafetyCallback(safetyCallback, &st);

        TEST_ASSERT_EQ(p.GBit(), 0u, "zero capacity GBit returns 0");
        TEST_ASSERT_EQ(st.count, 1, "zero capacity GBit callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "zero capacity GBit error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "zero capacity GBit keeps bcnt");

        p.PByte(0xFF);
        TEST_ASSERT_EQ(st.count, 2, "zero capacity PByte callback");
        TEST_ASSERT(st.last == SafetyError::OutOfBounds, "zero capacity PByte error");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "zero capacity PByte keeps bcnt");
        TEST_ASSERT_EQ(buf[0], 0xAAu, "zero capacity PByte keeps buffer");

        p.align();
        TEST_ASSERT_EQ(st.count, 2, "zero capacity align at 0 no callback");
        TEST_ASSERT_EQ(p.bitscnt(), 0u, "zero capacity align stays 0");
        TEST_PASS("zero capacity empty buffer");
    }

    fprintf(stderr, "\n=== All safety tests passed ===\n");
    return 0;
}
