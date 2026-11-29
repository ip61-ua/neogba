#pragma once
#include "neogba/arm7tdmi/cpu.hpp"
#include "neogba/arm7tdmi/isa/constants.hpp"

namespace neogba {

namespace arm_branch {

struct branch_tflags {
  bool l : 1 {false};

  inline constexpr auto is_valid() const { return true; }
};

template <branch_tflags flags> auto branch(arm7tdmi& cpu, u32 inst) -> void {
  static_assert(flags.is_valid(), "Invalid Template Flags");

  auto offset{OFFSET::get(inst)};

  if ((offset & 0x800000u) != 0)
    offset = offset | 0xff000000u;

  auto current_pc{cpu.get_pc()};

  if constexpr (flags.l)
    cpu.set_active_register(r14, current_pc - 4);

  cpu.set_pc(current_pc + (offset << 2));
}

} // namespace arm_branch

namespace arm_branchexchange {

inline constexpr auto branchexchange(arm7tdmi& cpu, u32 inst) -> void {
  auto rn{RN::get(inst)};
  auto rn_content{cpu.get_active_register(rn)};
  auto bit0{(rn_content & 0x1u) != 0};

  if (bit0)
    cpu.set_thumb_mode();

  cpu.set_pc(rn_content);
}

} // namespace arm_branchexchange

} // namespace neogba
