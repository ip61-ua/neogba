#pragma once
#include "neogba/structs/fields.hpp"

namespace neogba {

/// ARM
namespace arm_cond {
enum class cond_enum : u8 {
  EQ = 0b0000,
  NE = 0b0001,
  HSCS = 0b0010,
  LOCC = 0b0011,
  MI = 0b0100,
  PL = 0b0101,
  VS = 0b0110,
  VC = 0b0111,
  HI = 0b1000,
  LS = 0b1001,
  GE = 0b1010,
  LT = 0b1011,
  GT = 0b1100,
  LE = 0b1101,
  AL = 0b1110,
  NV = 0b1111,
};
using COND = field_delayed<u32, u8, 28, 0xfu, cond_enum>;
} // namespace arm_cond

/// Data processing and FSR transfer
namespace arm_fsr {
enum class opcode_enum : u8 {
  AND = 0b0000,
  EOR = 0b0001,
  SUB = 0b0010,
  RSB = 0b0011,
  ADD = 0b0100,
  ADC = 0b0101,
  SBC = 0b0110,
  RSC = 0b0111,
  TST = 0b1000,
  TEQ = 0b1001,
  CMP = 0b1010,
  CMN = 0b1011,
  ORR = 0b1100,
  MOV = 0b1101,
  BIC = 0b1110,
  MVN = 0b1111,
};
using I = /*         */ field_bool<u32, 25>;
using OPCODE = /*    */ field_delayed<u32, u8, 21, 0xfu, opcode_enum>;
using S = /*         */ field_bool<u32, 20>;
using RN = /*        */ field_delayed<u32, u8, 16>;
using RD = /*        */ field_delayed<u32, u8, 12>;
using OPERAND2 = /*  */ field<u32, u16, 0, ((1u << 12) - 1)>;
constexpr u32 TEMPLATE{0x00000000u}, FIXED{0x0c000000u};
constexpr u32 IGNORED{arm_cond::COND::H | I::H | RN::H | RD::H | OPERAND2::H};
} // namespace arm_fsr

namespace arm_operand2 {
enum class shift_enum : u8 {
  LSL = 0b00,
  LSR = 0b01,
  ASR = 0b10,
  ROR = 0b11,
};
using SHIFT = /*     */ field_delayed<u32, u16, 4, 0xffu>;
using B4 = /*        */ field_bool<u32, 4>;
using SHIFT_TYPE = /**/ field_delayed<u32, u8, 5, 0x3u, shift_enum>;
using SHIFT_AMOU = /**/ field_delayed<u32, u8, 7, 0x1fu>;
using RS = /*        */ field_delayed<u32, u8, 8>;
using RM = /*        */ field<u32, u8, 0>;
using ROTATE = /*    */ RS;
using IMM = /*       */ field<u32, u8, 0, 0xffu>;
} // namespace arm_operand2

/// Multiply
namespace arm_multiply {
using A = /*         */ field_bool<u32, 21>;
using S = /*         */ arm_fsr::S;
using RD = /*        */ arm_fsr::RN;
using RN = /*        */ arm_fsr::RD;
using RS = /*        */ field_delayed<u32, u8, 8>;
using RM = /*        */ arm_operand2::RM;
constexpr u32 TEMPLATE{0x00000090u}, FIXED{0x0fc000f0u};
constexpr u32 IGNORED{arm_cond::COND::H | RD::H | RN::H | RS::H | RM::H};
} // namespace arm_multiply

/// Multiply long
namespace arm_multiplylong {
using U = /*         */ field_bool<u32, 22>;
using A = /*         */ arm_multiply::A;
using S = /*         */ arm_multiply::S;
using RDHI = /*      */ arm_multiply::RD;
using RDLO = /*      */ arm_multiply::RN;
using RS = /*        */ arm_multiply::RS;
using RM = /*        */ arm_multiply::RM;
constexpr u32 TEMPLATE{0x00800090u}, FIXED{0x0f8000f0u};
constexpr u32 IGNORED{arm_cond::COND::H | RDHI::H | RDLO::H | RS::H | RM::H};
} // namespace arm_multiplylong

/// Single data swap
namespace arm_singleswap {
using B = /*         */ arm_multiplylong::U;
using RN = /*        */ arm_fsr::RN;
using RD = /*        */ arm_fsr::RD;
using RM = /*        */ arm_multiply::RM;
constexpr u32 TEMPLATE{0x01000090u}, FIXED{0x0fb00ff0u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | RD::H | RM::H};
} // namespace arm_singleswap

/// Branch and Exchange
namespace arm_branchexchange {
using RN = /*        */ arm_multiply::RM;
constexpr u32 TEMPLATE{0x012fff10u}, FIXED{0x0ffffff0u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H};
} // namespace arm_branchexchange

/// Halfword data transfer, register offset
namespace arm_halfreg {
using P = /*         */ field_bool<u32, 24>;
using U = /*         */ field_bool<u32, 23>;
using W = /*         */ arm_multiply::A;
using L = /*         */ arm_fsr::S;
using RN = /*        */ arm_fsr::RN;
using RD = /*        */ arm_fsr::RD;
using S = /*         */ field_bool<u32, 6>;
using H = /*         */ field_bool<u32, 5>;
using RM = /*        */ arm_multiply::RM;
constexpr u32 TEMPLATE{0x00000090u}, FIXED{0x0e400f90u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | RD::H | RM::H};
} // namespace arm_halfreg

/// Halfword data transfer, immediate offset
namespace arm_halfimm {
using I = /*         */ arm_fsr::I;
using P = /*         */ arm_halfreg::P;
using U = /*         */ arm_halfreg::U;
using W = /*         */ arm_multiply::A;
using L = /*         */ arm_fsr::S;
using RN = /*        */ arm_fsr::RN;
using RD = /*        */ arm_fsr::RD;
using S = /*         */ arm_halfreg::S;
using H = /*         */ arm_halfreg::H;
using OFFSET =
    field_split<u32, u8, arm_multiply::RS::shift, arm_multiply::RS::mask, arm_multiply::RM::mask>;
constexpr u32 TEMPLATE{0x00400090u}, FIXED{0x0e400090u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | RD::H | OFFSET::H};
} // namespace arm_halfimm

/// Single data transfer
namespace arm_singletrans {
using I = /*         */ arm_halfimm::I;
using P = /*         */ arm_halfimm::P;
using U = /*         */ arm_halfimm::U;
using B = /*         */ arm_singleswap::B;
using W = /*         */ arm_halfimm::W;
using L = /*         */ arm_halfimm::L;
using RN = /*        */ arm_halfimm::RN;
using RD = /*        */ arm_halfimm::RD;
using OFFSET = /*    */ arm_fsr::OPERAND2;
constexpr u32 TEMPLATE{0x04000000u}, FIXED{0x0c000000u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | RD::H | OFFSET::H};
} // namespace arm_singletrans

/// Undefined
namespace arm_undefined {
constexpr u32 TEMPLATE{0x06000010u}, FIXED{0x0e000010u};
constexpr u32 IGNORED{arm_cond::COND::H | 0x01ffffef};
} // namespace arm_undefined

/// Block data transfer
namespace arm_blocktrans {
using P = /*              */ arm_halfimm::P;
using U = /*              */ arm_halfimm::U;
using S = /*              */ arm_singleswap::B;
using W = /*              */ arm_halfimm::W;
using L = /*              */ arm_halfimm::L;
using RN = /*             */ arm_halfimm::RN;
using REGLIST = /*        */ field<u32, u16, 0, 0xffffu>;
using REGLIST_15_8 = /*   */ field_delayed<u32, u8, 8, 0xffu>;
using REGLIST_7_4 = /*    */ field_delayed<u32, u8, 7, 0xfu>;
using REGLIST_3_0 = /*    */ field<u32, u8, 0, 0xfu>;
constexpr u32 TEMPLATE{0x08000000u}, FIXED{0x0e000000u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | REGLIST_15_8::H | REGLIST_3_0::H};
} // namespace arm_blocktrans

/// Branch
namespace arm_branch {
using L = /*         */ arm_halfimm::P;
using OFFSET = /*    */ field<u32, u32, 0, 0xffffffu>;
constexpr u32 TEMPLATE{0x0a000000u}, FIXED{0x0e000000u};
constexpr u32 IGNORED{arm_cond::COND::H | OFFSET::H};
} // namespace arm_branch

/// Coprocessor data transfer
namespace arm_coproctrans {
using P = /*         */ arm_halfimm::P;
using U = /*         */ arm_halfimm::U;
using N = /*         */ arm_singleswap::B;
using W = /*         */ arm_halfimm::W;
using L = /*         */ arm_halfimm::L;
using RN = /*        */ arm_halfimm::RN;
using CRD = /*       */ arm_fsr::RD;
using CPSHARP = /*   */ arm_multiply::RS;
using OFFSET = /*    */ field<u32, u8, 0, 0xffu>;
constexpr u32 TEMPLATE{0x0c000000u}, FIXED{0x0e000000u};
constexpr u32 IGNORED{arm_cond::COND::H | RN::H | CRD::H | CPSHARP::H | OFFSET::H //
                      | P::H | U::H | N::H | W::H | L::H};
} // namespace arm_coproctrans

/// Coprocessor data operation
namespace arm_coprocop {
using CPOPC = /*     */ field_delayed<u32, u8, 21>;
using CRN = /*       */ arm_halfimm::RN;
using CRD = /*       */ arm_fsr::RD;
using CPSHARP = /*   */ arm_multiply::RS;
using CP = /*        */ field_delayed<u32, u8, 5, 0x7u>;
using CRM = /*       */ arm_multiply::RM;
constexpr u32 TEMPLATE{0x0e000000u}, FIXED{0x0f000010u};
constexpr u32 IGNORED{arm_cond::COND::H | CRN::H | CRD::H | CPSHARP::H | CP::H | CRM::H //
                      | CPOPC::H};
} // namespace arm_coprocop

/// Coprocessor register transfer
namespace arm_coprocregtrans {
using CPOPC = /*     */ field_delayed<u32, u8, 21, 0x7u>;
using L = /*         */ arm_singletrans::L;
using CRN = /*       */ arm_coprocop::CRN;
using RD = /*        */ arm_coprocop::CRD;
using CPSHARP = /*   */ arm_coprocop::CPSHARP;
using CP = /*        */ arm_coprocop::CP;
using CRM = /*       */ arm_coprocop::CRM;
constexpr u32 TEMPLATE{0x0e000010u}, FIXED{arm_coproctrans::FIXED};
constexpr u32 IGNORED{arm_cond::COND::H | CRN::H | RD::H | CPSHARP::H | CP::H | CRM::H //
                      | CPOPC::H | L::H};
} // namespace arm_coprocregtrans

/// Software interrupt
namespace arm_swint {
using SWI = /*       */ field<u32, u32, 0, 0xffffffu>;
constexpr u32 TEMPLATE{0x0f000000u}, FIXED{0x0f000000u};
constexpr u32 IGNORED{arm_cond::COND::H | SWI::H};
} // namespace arm_swint

/// Format 01 - Move shifted register
namespace thumb01 {
constexpr u16 TEMPLATE{0x0000u};
using OP = /*        */ field_delayed<u16, u8, 11, 0x3u>;
using OFFSET5 = /*   */ field_delayed<u16, u8, 6, 0x1fu>;
using RS = /*        */ field_delayed<u16, u8, 3, 0x7u>;
using RD = /*        */ field<u16, u8, 0, 0x7u>;
} // namespace thumb01

/// Format 02 - Add and substract
namespace thumb02 {
constexpr u16 TEMPLATE{0x1c00u};
using OP = /*        */ field_bool<u16, 9>;
using RNOFFSET3 = /* */ field_delayed<u16, u8, 6, 0x7u>;
using RS = /*        */ thumb01::RS;
using RD = /*        */ thumb01::RD;
} // namespace thumb02

/// Format 03 - Move, compare, add, and subtract immediate
namespace thumb03 {
constexpr u16 TEMPLATE{0x2000u};
using OP = /*        */ thumb01::OP;
using RD = /*        */ field_delayed<u16, u8, 8, 0x7u>;
using OFFSET8 = /*   */ field<u16, u8, 0, 0xffu>;
} // namespace thumb03

/// Format 04 - ALU operation
namespace thumb04 {
constexpr u16 TEMPLATE{0x4000u};
using OP = /*        */ field_delayed<u16, u8, 6, 0xfu>;
using RS = /*        */ thumb01::RS;
using RD = /*        */ thumb01::RD;
} // namespace thumb04

/// Format 05 - High register operations and branch exchange
namespace thumb05 {
constexpr u16 TEMPLATE{0x4400u};
using OP = /*        */ field_delayed<u16, u8, 8, 0x7u>;
using H1 = /*        */ field_bool<u16, 7>;
using H2 = /*        */ field_bool<u16, 6>;
using RSHS = /*      */ thumb01::RS;
using RDHD = /*      */ thumb01::RD;
} // namespace thumb05

/// Format 06 - PC-relative load
namespace thumb06 {
constexpr u16 TEMPLATE{0x4800u};
using RD = /*        */ thumb03::RD;
using WORD8 = /*     */ field<u16, u8, 0, 0xffu>;
} // namespace thumb06

/// Format 07 - Load and store with relative offset
namespace thumb07 {
constexpr u16 TEMPLATE{0x5000u};
using L = /*         */ field_bool<u16, 11>;
using B = /*         */ field_bool<u16, 10>;
using RO = /*        */ thumb02::RNOFFSET3;
using RB = /*        */ thumb01::RS;
using RD = /*        */ thumb01::RD;
} // namespace thumb07

/// Format 08 - Load and store sign-extended byte and halfword
namespace thumb08 {
constexpr u16 TEMPLATE{0x5200u};
using H = /*         */ thumb07::L;
using S = /*         */ thumb07::B;
using RO = /*        */ thumb07::RO;
using RB = /*        */ thumb07::RB;
using RD = /*        */ thumb07::RD;
} // namespace thumb08

/// Format 09 - Load and store with immediate offset
namespace thumb09 {
constexpr u16 TEMPLATE{0x6000u};
using B = /*         */ field_bool<u16, 12>;
using L = /*         */ thumb07::L;
using OFFSET5 = /*   */ thumb01::OFFSET5;
using RB = /*        */ thumb01::RS;
using RD = /*        */ thumb01::RD;
} // namespace thumb09

/// Format 10 - Load and store halfword
namespace thumb10 {
constexpr u16 TEMPLATE{0x8000u};
using L = /*         */ thumb09::L;
using OFFSET5 = /*   */ thumb01::OFFSET5;
using RB = /*        */ thumb01::RS;
using RD = /*        */ thumb01::RD;
} // namespace thumb10

/// Format 11 - SP-relative load and store
namespace thumb11 {
constexpr u16 TEMPLATE{0x9000u};
using L = /*         */ thumb10::L;
using RD = /*        */ thumb06::RD;
using WORD8 = /*     */ thumb06::WORD8;
} // namespace thumb11

/// Format 12 - Load address
namespace thumb12 {
constexpr u16 TEMPLATE{0xa000u};
using SP = /*        */ thumb11::L;
using RD = /*        */ thumb11::RD;
using WORD8 = /*     */ thumb11::WORD8;
} // namespace thumb12

/// Format 13 - Add offset to stack pointer
namespace thumb13 {
constexpr u16 TEMPLATE{0xb000u};
using S = /*         */ field_bool<u16, 7>;
using SWORD7 = /*    */ field<u16, u8, 0, 0x7fu>;
} // namespace thumb13

/// Format 14 - Push and pop registers
namespace thumb14 {
constexpr u16 TEMPLATE{0xb400u};
using L = /*         */ thumb11::L;
using R = /*         */ field_bool<u16, 8>;
using RLIST = /*     */ thumb11::WORD8;
} // namespace thumb14

/// Format 15 - Multiple load and store
namespace thumb15 {
constexpr u16 TEMPLATE{0xc000u};
using L = /*         */ thumb12::SP;
using RB = /*        */ thumb12::RD;
using RLIST = /*     */ thumb12::WORD8;
} // namespace thumb15

/// Format 16 - Conditional branch
namespace thumb16 {
constexpr u16 TEMPLATE{0xd000u};
using COND = /*      */ field_delayed<u16, u8, 8>;
using SOFTSET8 = /*  */ thumb12::WORD8;
} // namespace thumb16

/// Format 17 - Software interrupt
namespace thumb17 {
constexpr u16 TEMPLATE{0xdf00u};
using VALUE8 = /*    */ field<u16, u8, 0, 0xffu>;
} // namespace thumb17

/// Format 18 - Unconditional branch
namespace thumb18 {
constexpr u16 TEMPLATE{0xe000u};
using OFFSET11 = /*  */ field<u16, u16, 0, 0x7ffu>;
} // namespace thumb18

/// Format 19 - Long branch with link
namespace thumb19 {
constexpr u16 TEMPLATE = {0xf000u};
using H = /*         */ thumb15::L;
using OFFSET = /*    */ thumb18::OFFSET11;
} // namespace thumb19

} // namespace neogba
