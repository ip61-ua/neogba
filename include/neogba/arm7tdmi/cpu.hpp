#pragma once
#include "neogba/memory/bus.hpp"
#include "neogba/structs/fields.hpp"
#include <array>
#include <utility>

namespace neogba {

enum arm7tdmi_register : u8 {
  // clang-format off
    r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, pc, cpsr, //
    r8_fiq, r9_fiq, r10_fiq, r11_fiq, r12_fiq, r13_fiq, r14_fiq, spsr_fiq,//
    r13_svc, r14_svc, spsr_svc, //
    r13_abt, r14_abt, spsr_abt, //
    r13_irq, r14_irq, spsr_irq, //
    r13_und, r14_und, spsr_und  //
  // clang-format on
};

struct arm7tdmi {
  /** @brief Negative (N) */
  using N = field_bin<31>;

  /** @brief Zero (Z) */
  using Z = field_bin<30>;

  /** @brief Carry (C) */
  using C = field_bin<29>;

  /** @brief Overflow (V) */
  using V = field_bin<28>;

  /** @brief IRQ Disable (I) */
  using I = field_bin<7>;

  /** @brief FIQ Disable (F) */
  using F = field_bin<6>;

  /** @brief Thumb State (T) */
  using T = field_bin<5>;

  /** @brief Mode Bits (M) */
  using M = field<u32, u8, 0, 0x1fu>;

  enum class exceptions : u32 {
    reset = /*     */ 0x0000'0000u,
    undefins = /*  */ 0x0000'0004u,
    swint = /*     */ 0x0000'0008u,
    prefetabt = /* */ 0x0000'000cu,
    dataabt = /*   */ 0x0000'0010u,
    reserved = /*  */ 0x0000'0014u,
    irq = /*       */ 0x0000'0018u,
    fiq = /*       */ 0x0000'001cu
  };

  constexpr auto operator+(exceptions e) noexcept { return std::to_underlying(e); }

  enum struct modes : u8 {
    usr = 0b1'0000u,
    fiq = 0b1'0001u,
    irq = 0b1'0010u,
    svc = 0b1'0011u,
    abt = 0b1'0111u,
    und = 0b1'1011u,
    sys = 0b1'1111u
  };

  constexpr auto operator+(modes m) noexcept { return std::to_underlying(m); }

  static constexpr u8 N_ACTIVE_REGISTERS{18}, N_REGISTERS{37};

  struct register_presets {
    static constexpr u8 usr{0};
    static constexpr u8 fiq{1};
    static constexpr u8 irq{2};
    static constexpr u8 svc{3};
    static constexpr u8 abt{4};
    static constexpr u8 und{5};
    static constexpr u8 sys{0};

    static constexpr std::array<std::array<u8, N_ACTIVE_REGISTERS>, 6> all
        // clang-format off
      {{{ {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, pc, cpsr} }, //
	{ {r0, r1, r2, r3, r4, r5, r6, r7, r8_fiq, r9_fiq, r10_fiq, r11_fiq, r12_fiq, r13_fiq, r14_fiq, pc, cpsr, spsr_fiq} }, //
	{ {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13_irq, r14_irq, pc, cpsr, spsr_irq} }, //
	{ {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13_svc, r14_svc, pc, cpsr, spsr_svc} }, //
	{ {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13_abt, r14_abt, pc, cpsr, spsr_abt} }, //
	{ {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13_und, r14_und, pc, cpsr, spsr_und} }}};
    // clang-format on

  private:
    register_presets(const register_presets&) = delete;
    register_presets(register_presets&&) = delete;
    register_presets& operator=(const register_presets&) = delete;
    register_presets& operator=(register_presets&&) = delete;
  };

  static constexpr u8 spsr{17};

  std::array<u32, N_REGISTERS> registers;
  std::array<u8, N_ACTIVE_REGISTERS> active_registers;

  u32 instruction_size{32}, pc_increment{4};
  u32 current_instruction{};
  void (*execute)(arm7tdmi& cpu, u32 inst){nullptr};

  memory_bus* bus{nullptr};

  inline void set_bus(memory_bus* busptr) { bus = busptr; }

  [[nodiscard]] inline u32 get_raw_register(u8 reg) const { return registers[reg]; }
  inline void set_raw_register(u8 reg, u32 value) { registers[reg] = value; }

  [[nodiscard]] inline u32 get_pc() const { return registers[pc]; }
  inline void increment_pc(u32 inc = 4) { registers[pc] += inc; }
  void set_pc(u32 new_pc);
  inline void set_pc(exceptions new_pc) { set_pc(std::to_underlying(new_pc)); }

  [[nodiscard]] u32 get_relative_register(u8 reg, u8 bank_preset) const;
  void set_relative_register(u8 reg, u32 value, u8 bank_preset);

  [[nodiscard]] u32 get_active_register(u8 reg) const;
  void set_active_register(u8 reg, u32 value);

  [[nodiscard]] inline u32 get_cpsr() const { return registers[cpsr]; }
  [[nodiscard]] bool is_cpsr(u32 mask, u32 bits) const;
  inline void clear_cpsr(u32 mask) { registers[cpsr] &= ~mask; }
  inline void set_cpsr(u32 new_cpsr) { registers[cpsr] = new_cpsr; }
  inline void set_cpsr(u32 mask, u32 bits) { registers[cpsr] = (registers[cpsr] & ~mask) | bits; }

  [[nodiscard]] inline u32 get_spsr() const { return get_active_register(spsr); }
  inline void set_spsr(u32 new_spsr) { set_active_register(spsr, new_spsr); }

  [[nodiscard]] inline bool is_mode(u8 mode) const { return M::h(registers[cpsr]) == mode; }
  [[nodiscard]] inline bool is_mode(modes m) const { return is_mode(std::to_underlying(m)); }
  void set_mode(u8 mode, bool update_cpsr = true);
  void set_mode(modes mode, bool update_cpsr = true);

  [[nodiscard]] static u8 get_idx_registers_preset_by_mode(u8 mode);
  [[nodiscard]] static u8 get_idx_registers_preset_by_mode(modes m);

  [[nodiscard]] bool ckeck_arm_condition(u32 instruction) const;

  void empty_registers();

  void reset();

  void set_arm_mode();
  void set_thumb_mode();
  void step();
}; // namespace neogba

} // namespace neogba
