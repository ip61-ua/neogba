#include "neogba/arm7tdmi/cpu.hpp"
#include "neogba/arm7tdmi/isa/constants.hpp"
#include "neogba/arm7tdmi/isa/include.hpp"
#include <functional>
#include <utility>

using namespace neogba;

void arm7tdmi::set_pc(u32 new_pc) {
  registers[pc] = (new_pc & ~(pc_increment - 1)) + 2 * pc_increment;
}

u32 arm7tdmi::get_relative_register(u8 reg, u8 bank_preset) const {
  return registers[register_presets::all[bank_preset][reg]];
}

void arm7tdmi::set_relative_register(u8 reg, u32 value, u8 bank_preset) {
  if (reg == pc)
    set_pc(value);
  else
    registers[register_presets::all[bank_preset][reg]] = value;
}

u32 arm7tdmi::get_active_register(u8 reg) const { return registers[active_registers[reg]]; }

void arm7tdmi::set_active_register(u8 reg, u32 value) {
  if (reg == pc)
    set_pc(value);
  else
    registers[active_registers[reg]] = value;
}

bool arm7tdmi::is_cpsr(u32 mask, u32 bits) const { return (get_cpsr() & mask) == bits; }

void arm7tdmi::set_mode(u8 mode, bool update_cpsr) {
  u8 idx_lut = get_idx_registers_preset_by_mode(mode);

  active_registers = register_presets::all[idx_lut];

  if (update_cpsr) {
    clear_cpsr(M::mask);
    set_cpsr(M::mask, mode, false);
  }
}

void arm7tdmi::clear_cpsr(u32 mask, bool change_mode) {
  registers[cpsr] &= ~mask;

  if (change_mode and ((M::mask & mask) != 0))
    set_mode(registers[cpsr]);
}

void arm7tdmi::set_cpsr(u32 new_cpsr, bool change_mode) {
  set_cpsr(0xffff'ffffu, new_cpsr, change_mode);
}

void arm7tdmi::set_cpsr(u32 mask, u32 bits, bool change_mode) {
  registers[cpsr] = (registers[cpsr] & ~mask) | bits;

  if (change_mode and ((M::mask & mask) != 0) and not is_mode(bits))
    set_mode(bits);
}

void arm7tdmi::set_mode(modes mode, bool update_cpsr) {
  set_mode(std::to_underlying(mode), update_cpsr);
}

u8 arm7tdmi::get_idx_registers_preset_by_mode(u8 mode) {
  return ((mode & 0b11) + ((mode & 0b1100) >> 2)) % 6;
}

u8 arm7tdmi::get_idx_registers_preset_by_mode(modes mode) {
  return get_idx_registers_preset_by_mode(std::to_underlying(mode));
}

bool arm7tdmi::ckeck_arm_condition(u32 instruction) const {
  using namespace arm_cond;
  auto cond = static_cast<cond_enum>(COND::get(instruction));

  switch (cond) {
  case cond_enum::EQ:
    return is_cpsr(Z::mask, Z::H);
  case cond_enum::NE:
    return is_cpsr(Z::mask, 0);
  case cond_enum::HSCS:
    return is_cpsr(C::mask, C::H);
  case cond_enum::LOCC:
    return is_cpsr(C::mask, 0);
  case cond_enum::MI:
    return is_cpsr(N::mask, N::H);
  case cond_enum::PL:
    return is_cpsr(N::mask, 0);
  case cond_enum::VS:
    return is_cpsr(V::mask, V::H);
  case cond_enum::VC:
    return is_cpsr(V::mask, 0);
  case cond_enum::HI:
    return is_cpsr(C::mask | Z::mask, C::H);
  case cond_enum::LS:
    return is_cpsr(C::mask, 0) || is_cpsr(Z::mask, Z::H);
  case cond_enum::GE:
    return is_cpsr(N::mask, N::H) == is_cpsr(V::mask, V::H);
  case cond_enum::LT:
    return is_cpsr(N::mask, N::H) != is_cpsr(V::mask, V::H);
  case cond_enum::GT:
    return is_cpsr(Z::mask, 0) && (is_cpsr(N::mask, N::H) == is_cpsr(V::mask, V::H));
  case cond_enum::LE:
    return is_cpsr(Z::mask, Z::H) || (is_cpsr(N::mask, N::H) != is_cpsr(V::mask, V::H));
  case cond_enum::AL:
    return true;
  case cond_enum::NV:
  default:
    return false;
  };
};

void arm7tdmi::empty_registers() { registers.fill(0); }

void arm7tdmi::reset() {
  empty_registers();
  set_cpsr(I::H | F::H);
  set_mode(modes::svc);
  set_arm_mode();
  set_pc(exceptions::reset);
}

void arm7tdmi::set_arm_mode() {
  instruction_size = 32;
  pc_increment = 4;
  execute = execute_arm;
  clear_cpsr(T::H);
}

void arm7tdmi::set_thumb_mode() {
  instruction_size = 16;
  pc_increment = 2;
  execute = execute_thumb;
  set_cpsr(T::mask, T::H);
}

void arm7tdmi::step() {
  auto current_pc{get_pc()};

  current_instruction = bus->read(instruction_size, current_pc - 2 * pc_increment);

  std::invoke(execute, *this, current_instruction);
}
