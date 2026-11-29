#pragma once
#include "neogba/arm7tdmi/cpu.hpp"
#include "neogba/arm7tdmi/isa/constants.hpp"

namespace neogba {

namespace arm_multiply {

struct multiply_tflags {
  bool a : 1 {false};
  bool s : 1 {false};

  inline constexpr bool is_valid() const { return true; }
};

template <multiply_tflags flags> void multiply(arm7tdmi& cpu, u32 inst) {
  static_assert(flags.is_valid(), "Invalid Template Flags");

  auto rd{RD::get(inst)};
  auto rm{RM::get(inst)};
  auto rs{RS::get(inst)};

  cpu.increment_pc();

  auto rm_content{cpu.get_active_register(rm)};
  auto rs_content{cpu.get_active_register(rs)};

  auto rd_content{rm_content * rs_content};

  if constexpr (flags.a) {
    auto rn{RN::get(inst)};

    auto rn_content{cpu.get_active_register(rn)};

    rd_content += rn_content;
  }

  cpu.set_active_register(rd, rd_content);

  if constexpr (flags.s) {
    auto n{arm7tdmi::N::h(static_cast<bool>((rd_content >> 31) & 0x1u))};
    auto z{arm7tdmi::Z::h(rd_content == 0)};
    auto c{arm7tdmi::C::h((rd_content >> 30) == 2)};

    cpu.set_cpsr(arm7tdmi::N::mask | arm7tdmi::Z::mask | arm7tdmi::C::mask, n | z | c);
  }
}

} // namespace arm_multiply

namespace arm_multiplylong {

struct multiplylong_tflags {
  bool u : 1 {false};
  bool a : 1 {false};
  bool s : 1 {false};

  inline constexpr bool is_valid() const { return true; }
};

template <multiplylong_tflags flags> void multiplylong(arm7tdmi& cpu, u32 inst) {
  static_assert(flags.is_valid(), "Invalid Template Flags");

  auto rdhi{RDHI::get(inst)};
  auto rdlo{RDLO::get(inst)};
  auto rm{RM::get(inst)};
  auto rs{RS::get(inst)};

  cpu.increment_pc();

  auto rm_content{cpu.get_active_register(rm)};
  auto rs_content{cpu.get_active_register(rs)};

  u64 result;

  if constexpr (flags.s)
    result = static_cast<i64>(static_cast<i32>(rm_content)) *
             static_cast<i64>(static_cast<i32>(rs_content));
  else
    result = static_cast<u64>(rm_content) * static_cast<u64>(rs_content);

  if constexpr (flags.a) {
    auto rdhi_content{static_cast<u64>(cpu.get_active_register(rdhi))};
    auto rdlo_content{cpu.get_active_register(rdlo)};

    u64 composed{(rdhi_content << 32) | rdlo_content};

    if constexpr (flags.s)
      result = static_cast<i64>(result) + static_cast<i64>(composed);
    else
      result = result + composed;
  }

  auto res_hi{static_cast<u32>((result >> 32) & 0xffffffffu)};
  auto res_lo{static_cast<u32>(result & 0xffffffffu)};

  cpu.set_active_register(rdhi, res_hi);
  cpu.set_active_register(rdlo, res_lo);

  if constexpr (flags.s) {
    auto n{arm7tdmi::N::h(static_cast<bool>((result >> 63) & 0x1u))};
    auto z{arm7tdmi::Z::h(result == 0)};
    auto c{0};

    cpu.set_cpsr(arm7tdmi::N::mask | arm7tdmi::Z::mask | arm7tdmi::C::mask, n | z | c);
  }
}

} // namespace arm_multiplylong

} // namespace neogba
