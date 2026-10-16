// ---------------------------------------------------------------------------------------- //
//   VHBptr : Bit Pointer class                                                             //
// ---------------------------------------------------------------------------------------- //
//   Класс для работы с битовым потоком ( bitstream )                                       //
//   Реализованы методы записи и чтения одиночных битов, двойных, полубайтов, байтов,       //
//   и двойных байтов (word) по заданному адресу памяти. Работает в прямом и обратном       //
//   порядке на чтение и на запись.                                                         //
// ---------------------------------------------------------------------------------------- //
//  pack81bitptr.cpp                                            (C) 2002 - 2025 V01G04A81   //
// ---------------------------------------------------------------------------------------- //

#pragma once

#include <cstdint>

class VHBitPtr {

    public:

        using u8 = uint8_t;
        using u16 = uint16_t;

        VHBitPtr() : ptr(nullptr), bcnt(0), rv(false) { }
        VHBitPtr(u8 *pa, u16 bits=0, bool rev=false)  { set(pa, bits, rev); }

        void set(u8 *pa, u16 bits=0, bool rev=false) { ptr=pa; bcnt=bits; rv=rev; }

        void PBit0()        { if(rv) bcnt--; *addr() &= msk0(); if(!rv) bcnt++; }
        void PBit1()        { if(rv) bcnt--; *addr() |= msk1(); if(!rv) bcnt++; }

        void PBit (u8 b)    { if(b ) PBit1(); else PBit0(); }
        void P2Bts(u8 v)    { wrt(v, 0x02); }
        void P3Bts(u8 v)	{ wrt(v, 0x04); }
        void PHalf(u8 v)    { wrt(v, 0x08); }
        void P5Bts(u8 v)	{ wrt(v, 0x10); }
        void P6Bts(u8 v)	{ wrt(v, 0x20); }
        void P7Bts(u8 v)	{ wrt(v, 0x40); }
        void PByte(u8 v)    { wrt(v, 0x80); }
        void PWord(u16 w)   { PByte((w>>8) & 0xFF); PByte( w & 0xFF); }

        u8   GBit ()        { if(rv) bcnt--; u8 r = DBit(); if(!rv) bcnt++; return r; }
        u8   G2bts()        { return rv ? (GBit()  | (GBit ()<<1) ) : rdy(2); }
        u8   GHalf()        { return rv ? (G2bts() | (G2bts()<<2) ) : rdy(4); }
        u8   GByte()        { return rv ? (GHalf() | (GHalf()<<4) ) : rdy(8); }
        u16  GWord()        { u16 r = GByte()<<(rv?0:8); r |= GByte()<<(rv?8:0); return r; }

        u8   TBit ()        { psh(); u8 r=GBit (); pop(); return r; }
        u8   T2bts()        { psh(); u8 r=G2bts(); pop(); return r; }
        u8   THalf()        { psh(); u8 r=GHalf(); pop(); return r; }
        u8   TByte()        { psh(); u8 r=GByte(); pop(); return r; }

        u16  bitscnt()      { return   bcnt; }
        u16  bytescnt()     { return  (bcnt>>3)+lastbyte(); }
        u8   lastbyte()     { return ((bcnt&7)?1:0); }

        void setr( bool r)  { rv = r; }
        void align()        { if(bcnt % 8 ) { bcnt &= ~(8-1); bcnt += 8; } }

    private:

        const u8 mask0[8] = { 0x7F, 0xBF, 0xDF, 0xEF,  0xF7, 0xFB, 0xFD, 0xFE };
        const u8 mask1[8] = { 0x80, 0x40, 0x20, 0x10,  0x08, 0x04, 0x02, 0x01 };

        u8 *ptr; u16 bcnt; bool rv; u16 tmp;

        u8 * addr()         { return ptr+(bcnt>>3); }
        u8   msk0()         { return mask0[bcnt&0x7]; }
        u8   msk1()         { return mask1[bcnt&0x7]; }
        void wrt(u8 v,u8 m) { while(m) { PBit(v&m); m>>=1; }}
        u8   rdy(u8 c)      { u8 r=0; while(c--) { r<<=1; r|=GBit(); } return r; }
        u8   DBit()         { return *addr() & msk1() ? 1:0; }
        void psh()          { tmp=bcnt; }
        void pop()          { bcnt=tmp; }
};