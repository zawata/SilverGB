#include "gba_core/cpu.hpp"

#include <bit>
#include <cassert>
#include <format>
#include <variant>

#include "gba_core/arm_instruction.hh"
#include "gba_core/io.hpp"

#include "util/bit.hpp"
#include "util/flags.hpp"
#include "util/log.hpp"

using namespace Silver::GBA;

// TODO: make not global
Registers regs;

#define make_reg_funcs(name, bit) \
    [[maybe_unused]] __force_inline bool get_##name() { return Bit::test(regs.cpsr, bit); } \
    [[maybe_unused]] __force_inline void set_##name() { Bit::set(&regs.cpsr, bit); } \
    [[maybe_unused]] __force_inline void change_##name(bool state) { Bit::set_or_reset(&regs.cpsr, bit, state); } \
    [[maybe_unused]] __force_inline void reset_##name() { Bit::reset(&regs.cpsr, bit); } \
    [[maybe_unused]] __force_inline void flip_##name() { Bit::toggle(&regs.cpsr, bit); };

make_reg_funcs(cpsr_N, 31);
make_reg_funcs(cpsr_Z, 30);
make_reg_funcs(cpsr_C, 29);
make_reg_funcs(cpsr_V, 28);

make_reg_funcs(irq_disable, 7);
make_reg_funcs(fiq_disable, 6);
make_reg_funcs(thumb_mode, 5);

__force_inline bool check_carry_16(u16 x, u16 y, u32 r) { return (x ^ y ^ r) & 0x10000; }
__force_inline bool check_carry_16(u16 x, u16 y, u16 z, u32 r) { return (x ^ y ^ z ^ r) & 0x10000; }
__force_inline bool check_overflow_16(s16 x, s16 y, s32 r) { return (x ^ y ^ r) & 0x8000; }
__force_inline bool check_overflow_16(s16 x, s16 y, s16 z, s32 r) { return (x ^ y ^ z ^ r) & 0x8000; }
__force_inline bool check_carry_32(u32 x, u32 y, u64 r) { return (x ^ y ^ r) & 0x100000000; }
__force_inline bool check_carry_32(u32 x, u32 y, u32 z, u64 r) { return (x ^ y ^ z ^ r) & 0x100000000; }
__force_inline bool check_overflow_32(s32 x, s32 y, s64 r) { return (x ^ y ^ r) & 0x80000000; }
__force_inline bool check_overflow_32(s32 x, s32 y, s32 z, s64 r) { return (x ^ y ^ z ^ r) & 0x80000000; }

enum Size : u8 {
    Byte     = 1,
    Halfword = 2,
    Word     = 4,
};

__force_inline u32           getWordSize() { return get_thumb_mode() ? Size::Halfword : Size::Word; }
__force_inline OperatingMode getCurrentMode() { return static_cast<OperatingMode>(regs.cpsr & 0x1F); }
__force_inline void          setCurrentMode(OperatingMode mode) {
    regs.cpsr = (regs.cpsr & ~0x1F) | (static_cast<u32>(mode) & 0x1F);
}

u8 getSPLRIndexForCurrentMode() {
    switch(getCurrentMode()) {
    case OperatingMode::USR:
    case OperatingMode::SYS: return 0;
    case OperatingMode::FIQ: return 1;
    case OperatingMode::IRQ: return 2;
    case OperatingMode::SVC: return 3;
    case OperatingMode::ABT: return 4;
    case OperatingMode::UND: return 5;
    default:                 assert(false);
    }
}

u8 getSPSRIndexForCurrentMode() {
    DebugCheck(getCurrentMode() != OperatingMode::SYS && getCurrentMode() != OperatingMode::USR)
            << "SPSR not available in SYS/USR mode";
    switch(getCurrentMode()) {
    case OperatingMode::FIQ: return 0;
    case OperatingMode::IRQ: return 1;
    case OperatingMode::SVC: return 2;
    case OperatingMode::ABT: return 3;
    case OperatingMode::UND: return 4;
    default:                 assert(false);
    }
}

u32 *getReg(u8 reg) {
    if(reg < 8) {
        return &regs.low_regs[reg];
    } else if(reg < 13) {
        if(getCurrentMode() == OperatingMode::FIQ) {
            return &regs.fiq_hi_regs[reg - 8];
        } else {
            return &regs.hi_regs[reg - 8];
        }
    } else if(reg == 13) {
        return &regs.sp[getSPLRIndexForCurrentMode()];
    } else if(reg == 14) {
        return &regs.lr[getSPLRIndexForCurrentMode()];
    } else if(reg == 15) {
        return &regs.pc;
    }

    assert(false);
}

u32 *getSP() { return getReg(13); }
u32 *getLR() { return getReg(14); }
u32 *getPC() { return getReg(15); }
u32 *getSPSR() { return &regs.spsr[getSPSRIndexForCurrentMode()]; }

u32  readCPSR() { return regs.cpsr; }
void writeCPSR(u32 value) {
    if(getCurrentMode() == OperatingMode::USR && (value & 0x1F)) {
        LogWarn("CPU") << "Attempt to change mode from USR ignored.";
        // In User mode, only bits 31-8 can be changed
        value = (regs.cpsr & 0x1F) | (value & 0xFFFFFF00);
    }
    regs.cpsr = value;
}

CPU::CPU(IO_Bus *io, bool bootrom_enabled) :
    io(io) {

    // start in system mode
    setCurrentMode(OperatingMode::SYS);

    // fill the instruction pipeline
    prefetch();
    prefetch();
}

CPU::~CPU() { }

void                      CPU::tick() { execute(); }

Silver::DisassemblyResult CPU::disassemble(u32 addr) {
    // TODO: allow specifying mode
    if(get_thumb_mode()) {
        u16              thumb_word = io->read(addr);
        Arm::Instruction instr      = Arm::DecodeThumb(thumb_word & 0xFFFF_u16);
        return Silver::DisassemblyResult {.text = Arm::DisassembleThumb(instr), .size = 2};
    } else {
        Arm::Instruction instr = Arm::DecodeArm(io->read(addr));
        return Silver::DisassemblyResult {.text = Arm::DisassembleArm(instr), .size = 4};
    }
}

Registers &CPU::getRegisters(std::vector<u32> &regs, u32 &cpsr, u32 &spsr) {
    regs.clear();
    for(int i = 0; i < 16; i++) {
        regs.push_back(*getReg(i));
    }
    cpsr = readCPSR();
    return ::regs;
}

bool cond_equal() { return get_cpsr_Z(); }
bool cond_not_equal() { return !cond_equal(); }
bool cond_carry_set() { return get_cpsr_C(); }
bool cond_carry_clear() { return !cond_carry_set(); }
bool cond_minus() { return get_cpsr_N(); }
bool cond_plus() { return !cond_minus(); }
bool cond_overflow() { return get_cpsr_V(); }
bool cond_no_overflow() { return !cond_overflow(); }
bool cond_unsigned_higher() { return cond_carry_set() && cond_not_equal(); }
bool cond_unsigned_lower_or_same() { return !cond_unsigned_higher(); }
bool cond_signed_greater_than_or_equal() { return get_cpsr_N() == get_cpsr_V(); }
bool cond_signed_less_than() { return !cond_signed_greater_than_or_equal(); }
bool cond_signed_greater_than() { return cond_not_equal() && cond_signed_greater_than_or_equal(); }
bool cond_signed_less_than_or_equal() { return !cond_signed_greater_than(); }
bool cond_always() { return true; }
bool cond_never() { return false; }

bool CPU::EvaluateCondition(Arm::Condition condition) {
    static bool (*conditions[])(void) = {
        cond_equal,
        cond_not_equal,
        cond_carry_set,
        cond_carry_clear,
        cond_minus,
        cond_plus,
        cond_overflow,
        cond_no_overflow,
        cond_unsigned_higher,
        cond_unsigned_lower_or_same,
        cond_signed_greater_than_or_equal,
        cond_signed_less_than,
        cond_signed_greater_than,
        cond_signed_less_than_or_equal,
        cond_always,
        cond_never // unpredictable in ARMv4, but whatever
    };

    return conditions[(u8)condition]();
}

void CPU::prefetch() {
    op2 = op1;
    op1 = io->read(*getPC());
    *getPC() += getWordSize();
}

void CPU::prefetch(u32 dest) {
    op2 = op1;
    op1 = io->read(dest);
}

// helper type for the visitor
template<class... Ts>
struct overloads: Ts... {
    using Ts::operator()...;
};

void CPU::execute() {
    // we prefetch 2 instructions ahead
    const u32        word  = op2;

    Arm::Instruction instr = Arm::DecodeArm(word);

    for(int i = 0; i < 4; i++) {
        auto log = LogDebug("GBA/CPU");
        for(int j = 0; j < 4; j++) {
            log << "R" << (i << 2) + j << "=" << std::format("{:0>8X}", *getReg((i << 2) + j)) << " ";
        }
    }

    LogDebug("GBA/CPU") << "CPSR: " << std::format("{:0>8X}", readCPSR()) << " " << (get_cpsr_N() ? "N" : "-")
                        << (get_cpsr_Z() ? "Z" : "-") << (get_cpsr_C() ? "C" : "-") << (get_cpsr_V() ? "V" : "-")
                        << (get_irq_disable() ? "I" : "-") << (get_fiq_disable() ? "F" : "-")
                        << (get_thumb_mode() ? "T" : "-") << " Mode:" << as_hex(static_cast<int>(getCurrentMode()));

    LogDebug("GBA/CPU") << std::format("{:0>8X}", regs.pc - 8) << "[" << std::format("{:0>8X}", word)
                        << "]: " << Arm::DisassembleArm(instr);

    const auto instructionVisitor = overloads {
        [this](Arm::Branch const &b) { branch(b); },
        [this](Arm::BranchAndExchange const &bex) { branch_and_exchange(bex); },
        [this](Arm::DataProcessing const &dp) {
            if(dp.is_imm) {
                data_proc_immediate(dp);
            } else {
                if(dp.ShiftedRegisterOperand.is_reg) {
                    data_proc_shifted_reg(dp);
                } else {
                    data_proc_reg(dp);
                }
            }
        },
        [this](Arm::PSRTransfer const &psr) { psr_transfer(psr); },
        [this](Arm::Multiply const &m) { multiply(m); },
        [this](Arm::MultiplyLong const &ml) { multiply_long(ml); },
        [this](Arm::SingleDataTransfer const &sdt) {
            if(sdt.is_imm) {
                single_data_transfer_immediate(sdt);
            } else {
                single_data_transfer_shifted_reg(sdt);
            }
        },
        [this](Arm::HalfwordDataTransfer const &hdt) {
            if(hdt.is_imm) {
                halfword_data_transfer_immediate(hdt);
            } else {
                halfword_data_transfer_shifted_reg(hdt);
            }
        },
        [this](Arm::BlockDataTransfer const &bdt) { block_data_transfer(bdt); },
        [this](Arm::Swap const &s) { swap(s); },
        [this](Arm::SoftwareInterrupt const &swi) { software_interrupt(swi); },
        [this](Arm::Undefined const &undef) { undefined_instruction(undef); },
        [this](Arm::CoprocessorDataOperation const &cdo) { std::cout << "Coprocessor Instructions Not Implemented"; },
        [this](Arm::CoprocessorDataTransfer const &cdt) { std::cout << "Coprocessor Instructions Not Implemented"; },
        [this](Arm::CoprocessorRegisterTransfer const &crt) {
            std::cout << "Coprocessor Instructions Not Implemented";
        }};

    std::visit<void>(instructionVisitor, instr);
}

OperatingMode getNewModeByException(ExceptionType type) { assert(false); }

void          CPU::raise_exception(ExceptionType exception) {
    u32 old_pc   = *getPC();
    u32 old_cpsr = readCPSR();

    switch(exception) {
    case ExceptionType::Reset:
    case ExceptionType::SoftwareInterrupt:
        // switch to supervisor mode
        setCurrentMode(OperatingMode::SVC);
        break;
    case ExceptionType::UndefinedInstruction:
        // switch to undefined mode
        setCurrentMode(OperatingMode::UND);
        break;
    case ExceptionType::PrefetchAbort:
    case ExceptionType::DataAbort:
        // switch to abort mode
        setCurrentMode(OperatingMode::ABT);
        break;
    case ExceptionType::FIQ:
        // switch to fast interrupt mode
        setCurrentMode(OperatingMode::FIQ);
        break;
    case ExceptionType::IRQ:
        // switch to interrupt mode
        setCurrentMode(OperatingMode::IRQ);
        break;
    }

    *getReg(14) = old_pc - getWordSize();
    *getSPSR()  = old_cpsr;
    *getPC()    = 4 * static_cast<u32>(exception);

    LogDebug("CPU") << "Raising exception: " << static_cast<int>(exception)
                    << ", switching to mode: " << static_cast<int>(getCurrentMode())
                    << ", PC set to: " << std::format("{:08X}", *getPC());

    reset_thumb_mode();
    set_irq_disable();

    if(exception == ExceptionType::FIQ && exception == ExceptionType::Reset) {
        set_fiq_disable();
    }

    // prefetch twice to re-fill the pipeline
    io->tick();
    prefetch();

    io->tick();
    prefetch();
}

// Instruction Timings:
//
// Cycle types:
// nMREQ  SEQ  Cycle Types:
// 0     0     Non-sequential (N-cycle)
//               -
// 0     1     Sequential (S-cycle)
//               -
// 1     0     Internal (I-cycle)
//               - no prefetch
// 1     1     Coprocessor register transfer (C-cycle)
//               - not used

void CPU::branch(Arm::Branch const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    //           1     pc+2L  i  0  pc+2L   N          0
    //           2     alu    i  0  alu     S          0
    //           3     alu+L  i  0  alu+L   S          0
    //                 alu+2L

    // cycle 1
    io->tick();
    prefetch();

    if(EvaluateCondition(i.condition)) {
        // offset is shifted by instruction parser
        u32 ret = *getPC();
        *getPC() += i.offset - 4; // TODO: why -4 ?

        // cycle 2
        io->tick();
        prefetch();
        if(i.link) {
            *getLR() = ret - 8;
        }

        // cycle 3
        io->tick();
        prefetch();
    }
}

// TODO: this function
void CPU::branch_and_exchange(Arm::BranchAndExchange const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    //           1     pc+2W  I  0  pc+2W   N          0
    //           2     alu    i  0  alu     S          0
    //           3     alu+w  i  0  alu+W   S          0
    //                 alu+2w

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        // offset is shifted by instruction parser
        *getPC() += *getReg(i.rN);
        LogDebug("GBA/CPU") << "switching to thumb mode" << std::endl;
        set_thumb_mode();

        // cycle 2
        io->tick();
        prefetch();

        // cycle 3
        io->tick();
        prefetch();
    }
}

void CPU::data_proc_reg(Arm::DataProcessing const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // normal    1     pc+2L  i  0  pc+2L   S          0
    //                 pc+3L
    // dest=pc   1     pc+2L  i  0  pc+2L   N          0
    //           2     alu    i  0  alu     S          0
    //           3     alu+L  i  0  alu+L   S          0
    //                 alu+2L

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        bool shift_carry_out;
        u32  shift_operand = calc_shift_operand(
                i.ShiftedRegisterOperand.shift_type,
                i.ShiftedRegisterOperand.shift_amount,
                i.ShiftedRegisterOperand.rM,
                &shift_carry_out);
        exec_dp_op(i, shift_operand, shift_carry_out);

        if(i.rD == Arm::Registers::PC) {
            // cycle 2
            io->tick();
            prefetch();

            // cycle 3
            io->tick();
            prefetch();
        }
    }
}

void CPU::data_proc_shifted_reg(Arm::DataProcessing const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // shift(Rs) 1     pc+2L  i  0 pc+2L    I          0
    //           2     pc+3L  i  0 -        S          1
    //                 pc+3L
    // shift(Rs) 1     pc+8   2  0 pc+8     I          0
    // dest=pc   2     pc+12  2  0 -        N          1
    //           3     alu    2  0 alu      S          0
    //           4     alu+4  2  0 alu+4    S          0
    //                 alu+8

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        // cycle 2
        io->tick();
        // internal cycle, no prefetch

        bool shift_carry_out;
        u32  shift_operand = calc_shift_operand(
                i.ShiftedRegisterOperand.shift_type,
                *getReg(i.ShiftedRegisterOperand.rS),
                i.ShiftedRegisterOperand.rM,
                &shift_carry_out);
        exec_dp_op(i, shift_operand, shift_carry_out);

        if(i.rD == Arm::Registers::PC) {
            // cycle 3
            io->tick();
            prefetch();

            // cycle 4
            io->tick();
            prefetch();
        }
    }
}

void CPU::data_proc_immediate(Arm::DataProcessing const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // normal    1     pc+2L  i  0  pc+2L   S          0
    //                 pc+3L
    // dest=pc   1     pc+2L  i  0  pc+2L   N          0
    //           2     alu    i  0  alu     S          0
    //           3     alu+L  i  0  alu+L   S          0
    //                 alu+2L

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        bool shift_carry_out = false;
        u32  shift_operand   = Arm::compute_shifted_immediate(
                i.ImmediateOperand.rotate, i.ImmediateOperand.immediate, &shift_carry_out);
        exec_dp_op(i, shift_operand, shift_carry_out);

        if(i.rD == Arm::Registers::PC) {
            // cycle 2
            io->tick();
            prefetch();

            // cycle 3
            io->tick();
            prefetch();
        }
    }
}

void CPU::psr_transfer(Arm::PSRTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // normal    1     pc+2L  i  0  pc+2L   S          0
    //                 pc+3L
    // dest=pc   1     pc+2L  i  0  pc+2L   N          0
    //           2     alu    i  0  alu     S          0
    //           3     alu+L  i  0  alu+L   S          0
    //                 alu+2L

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        switch(i.type) {
        case Arm::PSRTransfer::Type::PSRToRegister:
            if(i.use_spsr) {
                *getReg(i.PSRToRegister.rD) = *getSPSR();
            } else {
                *getReg(i.PSRToRegister.rD) = readCPSR();
            }
            break;
        case Arm::PSRTransfer::Type::RegisterToPSR:
            if(i.use_spsr) {
                *getSPSR() = *getReg(i.RegisterToPSR.rM);
            } else {
                writeCPSR(*getReg(i.RegisterToPSR.rM));
            }
            break;
        case Arm::PSRTransfer::Type::RegisterToPSRF:
            u32 operand;
            if(i.RegisterToPSRF.is_imm) {
                bool shift_carry_out;
                operand = Arm::compute_shifted_immediate(
                        i.RegisterToPSRF.ImmediateOperand.rotation,
                        i.RegisterToPSRF.ImmediateOperand.value,
                        &shift_carry_out);
            } else {
                operand = *getReg(i.RegisterToPSRF.RegisterOperand.rM);
            }

            if(i.use_spsr) {
                *getSPSR() |= operand & (0xF << 28);
            } else {
                writeCPSR(readCPSR() | (operand & (0xF << 28)));
            }
            break;
        default: assert(false);
        }
    }
}

void CPU::multiply(Arm::Multiply const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // multiply
    //           1     pc+2L  i  0  pc+2L   I          0
    //           2     pc+3L  i  0  -       I          1
    //           *     pc+3L  i  0  -       I          1
    //           m     pc+3L  i  0  -       I          1
    //           m+1   pc+3L  i  0  -       S          1
    //                 pc+3L

    // multiply-accumulate
    //           1     pc+8   2  0  pc+8    I          0
    //           2     pc+8   2  0  -       I          1
    //           *     pc+12  2  0  -       I          1
    //           m     pc+12  2  0  -       I          1
    //           m+1   pc+12  2  0  -       I          1
    //           m+2   pc+12  2  0  -       S          1

    io->tick();
    // internal cycle, no prefetch
    if(EvaluateCondition(i.condition)) {
        // this will perform all the required cycles
        exec_mul_op(i);
    }
}

void CPU::multiply_long(Arm::MultiplyLong const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    // multiply long
    //           1     pc+8   i  0  pc+8    I          0
    //           2     pc+8   i  0  -       I          1
    //           *     pc+12  i  0  -       I          1
    //           m     pc+12  i  0  -       I          1
    //           m+1   pc+12  i  0  -       I          1
    //           m+2   pc+12  i  0  -       I          1
    //                 pc+12  i  0  -       S          1

    // multiply-accumulate long
    //           1     pc+8   2  0  pc+8    I          0
    //           2     pc+8   2  0  -       I          1
    //           *     pc+12  2  0  -       I          1
    //           m     pc+12  2  0  -       I          1
    //           m+1   pc+12  2  0  -       I          1
    //           m+2   pc+12  2  0  -       I          1
    //           m+3   pc+12  2  0  -       S          1

    io->tick();
    // internal cycle, no prefetch
    if(EvaluateCondition(i.condition)) {
        // this will perform all the required cycles
        exec_mull_op(i);
    }
}

void CPU::single_data_transfer_shifted_reg(Arm::SingleDataTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer
    // store
    //           1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  1  Rd      N          1      d
    //                 pc+3L

    // load
    // normal    1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  0  alu     I          1      d
    //           3     pc+3L  i  0  -       S          1      c
    //                 pc+3L
    // dest=pc   1     pc+8   2  0  pc+8    N          0      c
    //           2     alu       0  pc’     I          1      d
    //           3     pc+12  2  0  -       N          1      c
    //           4     pc’    2  0  pc’     S          0      c
    //           5     pc’+4  2  0  pc’+4   S          0      c
    //                 pc’+8

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        u32 shift_operand = calc_shift_operand(
                i.ShiftedRegisterOperand.shift_type,
                i.ShiftedRegisterOperand.shift_amount,
                i.ShiftedRegisterOperand.rM,
                nullptr);

        if(i.load) {
            // cycle 2
            io->tick();
            // internal cycle, no prefetch

            // this will perform cycle 3
            exec_sdt_load_op(i, shift_operand);

            if(i.rD == Arm::Registers::PC) {
                // cycle 4
                io->tick();
                prefetch();

                // cycle 5
                io->tick();
                prefetch();
            }
        } else {
            // this will perform cycle 2
            exec_sdt_store_op(i, shift_operand);
        }
    }
}

void CPU::single_data_transfer_immediate(Arm::SingleDataTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer
    // store
    //           1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  1  Rd      N          1      d
    //                 pc+3L

    // load
    // normal    1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  0  alu     I          1      d
    //           3     pc+3L  i  0  -       S          1      c
    //                 pc+3L
    // dest=pc   1     pc+8   2  0  pc+8    N          0      c
    //           2     alu       0  pc’     I          1      d
    //           3     pc+12  2  0  -       N          1      c
    //           4     pc’    2  0  pc’     S          0      c
    //           5     pc’+4  2  0  pc’+4   S          0      c
    //                 pc’+8

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        if(i.load) {
            // cycle 2
            io->tick();
            // internal cycle, no prefetch

            // this will perform cycle 3
            exec_sdt_load_op(i, i.ImmediateOperand.offset);

            if(i.rD == Arm::Registers::PC) {
                // cycle 4
                io->tick();
                prefetch();

                // cycle 5
                io->tick();
                prefetch();
            }
        } else {
            // this will perform cycle 2
            exec_sdt_store_op(i, i.ImmediateOperand.offset);
        }
    }
}

void CPU::halfword_data_transfer_shifted_reg(Arm::HalfwordDataTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer
    // store
    //           1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  1  Rd      N          1      d
    //                 pc+3L

    // load
    // normal    1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  0  alu     I          1      d
    //           3     pc+3L  i  0  -       S          1      c
    //                 pc+3L
    // dest=pc   1     pc+8   2  0  pc+8    N          0      c
    //           2     alu       0  pc’     I          1      d
    //           3     pc+12  2  0  -       N          1      c
    //           4     pc’    2  0  pc’     S          0      c
    //           5     pc’+4  2  0  pc’+4   S          0      c
    //                 pc’+8

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        if(i.load) {
            // cycle 2
            io->tick();
            // internal cycle, no prefetch

            // this will perform cycle 3
            exec_hwsd_load_op(i, *getReg(i.RegisterOperand.rM));

            if(i.rD == Arm::Registers::PC) {
                // cycle 4
                io->tick();
                prefetch();

                // cycle 5
                io->tick();
                prefetch();
            }
        } else {
            // cycle 2
            io->tick();
            prefetch();
            exec_hwsd_store_op(i, *getReg(i.RegisterOperand.rM));
        }
    }
}

void CPU::halfword_data_transfer_immediate(Arm::HalfwordDataTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer
    // store
    //           1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  1  Rd      N          1      d
    //                 pc+3L

    // load
    // normal    1     pc+2L  i  0  pc+2L   N          0      c
    //           2     alu    s  0  alu     I          1      d
    //           3     pc+3L  i  0  -       S          1      c
    //                 pc+3L
    // dest=pc   1     pc+8   2  0  pc+8    N          0      c
    //           2     alu       0  pc’     I          1      d
    //           3     pc+12  2  0  -       N          1      c
    //           4     pc’    2  0  pc’     S          0      c
    //           5     pc’+4  2  0  pc’+4   S          0      c
    //                 pc’+8

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        if(i.load) {
            // cycle 2
            io->tick();
            // internal cycle, no prefetch

            // this will perform cycle 3
            exec_hwsd_load_op(i, i.ImmediateOperand.offset);

            if(i.rD == Arm::Registers::PC) {
                // cycle 4
                io->tick();
                prefetch();

                // cycle 5
                io->tick();
                prefetch();
            }
        } else {
            // cycle 2
            io->tick();
            prefetch();
            exec_hwsd_store_op(i, i.ImmediateOperand.offset);
        }
    }
}

void CPU::block_data_transfer(Arm::BlockDataTransfer const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        if(i.load) {
            // cycle 2
            io->tick();
            // internal cycle, no prefetch

            bool shift_carry_out;
            // cycle 3-N
            exec_bdt_load_op(i);

            if(Bit::test(i.registers, Arm::Registers::PC)) {
                // cycle N + 1
                io->tick();
                prefetch();

                // cycle N + 2
                io->tick();
                prefetch();
            }
        } else {
            // cycle 2 - N
            io->tick();
            exec_bdt_store_op(i);
        }
    }
}

void CPU::swap(Arm::Swap const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode|transfer
    // normal    1     pc+8   i  0  pc+2L   N          0      c
    //           2     Rn     s  0  alu     I          1      d
    //           3     Rn     i  0  -       S          1      c
    //           4     pc+12
    //                 pc+12

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        // cycle 2
        io->tick();
        // internal cycle, no prefetch

        if(i.rD == Arm::Registers::PC) {
            // cycle 4
            io->tick();
            prefetch();

            // cycle 5
            io->tick();
            prefetch();
        }
    }
}

void CPU::software_interrupt(Arm::SoftwareInterrupt const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    //           1     pc+2L  i  0  pc+2L   N          0
    //           2     svc    i  0  svc     S          0
    //           3     svc+L  i  0  svc+L   S          0
    //                 svc+2L

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        raise_exception(ExceptionType::SoftwareInterrupt);
    }
}

void CPU::undefined_instruction(Arm::Undefined const &i) {
    //           cycle|addr  |sz|rw|data   |cycle type|opcode
    //           1     pc+2L  i  0  pc+2L   N          0
    //           2     svc    i  0  svc     S          0
    //           3     svc+L  i  0  svc+L   S          0
    //                 svc+2L

    // cycle 1
    io->tick();
    prefetch();
    if(EvaluateCondition(i.condition)) {
        raise_exception(ExceptionType::UndefinedInstruction);
    }
}

inline u32 CPU::calc_shift_operand(Arm::ShiftType shift_type, u8 amount, u8 reg_M, bool *carry_out) {
    switch(shift_type) {
    case Arm::ShiftType::LogicalLeft:
        return Bit::ShiftWithCarry::logical_left<u32>(*getReg(reg_M), amount, get_cpsr_C(), carry_out);
    case Arm::ShiftType::LogicalRight:
        return Bit::ShiftWithCarry::logical_right<u32>(*getReg(reg_M), amount, carry_out);
    case Arm::ShiftType::ArithmeticRight:
        return Bit::ShiftWithCarry::arithmetic_right<u32>(*getReg(reg_M), amount, carry_out);
    case Arm::ShiftType::RotateRight: //
        return Bit::ShiftWithCarry::rotate_right<u32>(*getReg(reg_M), amount, carry_out);
    default: assert(false);
    }
}

inline void CPU::exec_dp_op(Arm::DataProcessing const &i, u32 shift_operand, bool shift_carry_out) {
    using OpCode = Arm::DataProcessing::OperationCode;

    switch(i.operation_code) {
    case OpCode::AND: {
        *getReg(i.rD) = *getReg(i.rN) & shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    case OpCode::EOR: {
        *getReg(i.rD) = *getReg(i.rN) ^ shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    case OpCode::SUB: {
        *getReg(i.rD) = *getReg(i.rN) - shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(!check_carry_32(*getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand));
            change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand));
        }
        break;
    }
    case OpCode::RSB: {
        *getReg(i.rD) = shift_operand - *getReg(i.rN);

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(!check_carry_32(*getReg(i.rN), shift_operand, shift_operand - *getReg(i.rN)));
            change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, shift_operand - *getReg(i.rN)));
        }
        break;
    }
    case OpCode::ADD: {
        *getReg(i.rD) = *getReg(i.rN) + shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(check_carry_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
            change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
        }
        break;
    }
    case OpCode::ADC: {
        *getReg(i.rD) = *getReg(i.rN) + shift_operand + (get_cpsr_C() ? 1 : 0);

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(check_carry_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
            change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
        }
        break;
    }
    case OpCode::SBC: {
        *getReg(i.rD) = *getReg(i.rN) - shift_operand - (!get_cpsr_C() ? 1 : 0);

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(!check_carry_32(
                    *getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand - (!get_cpsr_C() ? 1 : 0)));
            change_cpsr_V(check_overflow_32(
                    *getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand - (!get_cpsr_C() ? 1 : 0)));
        }
        break;
    }
    case OpCode::RSC: {
        *getReg(i.rD) = shift_operand - *getReg(i.rN) - (!get_cpsr_C() ? 1 : 0);

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(!check_carry_32(
                    *getReg(i.rN), shift_operand, shift_operand - *getReg(i.rN) - (!get_cpsr_C() ? 1 : 0)));
            change_cpsr_V(check_overflow_32(
                    *getReg(i.rN), shift_operand, shift_operand - *getReg(i.rN) - (!get_cpsr_C() ? 1 : 0)));
        }
        break;
    }
    case OpCode::TST: {
        u32 alu_out = *getReg(i.rN) - shift_operand;

        change_cpsr_N(Bit::test(alu_out, 31));
        change_cpsr_Z(alu_out == 0);
        change_cpsr_C(shift_carry_out);
        // V unaffected
        break;
    }
    case OpCode::TEQ: {
        u32 alu_out = *getReg(i.rN) - shift_operand;

        change_cpsr_N(Bit::test(alu_out, 31));
        change_cpsr_Z(alu_out == 0);
        change_cpsr_C(shift_carry_out);
        // V unaffected
        break;
    }
    case OpCode::CMP: {
        u32 alu_out = *getReg(i.rN) - shift_operand;

        change_cpsr_N(Bit::test(alu_out, 31));
        change_cpsr_Z(alu_out == 0);
        change_cpsr_C(!check_carry_32(*getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand));
        change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, *getReg(i.rN) - shift_operand));
        break;
    }
    case OpCode::CMN: {
        u32 alu_out = *getReg(i.rN) + shift_operand;

        change_cpsr_N(Bit::test(alu_out, 31));
        change_cpsr_Z(alu_out == 0);
        change_cpsr_C(!check_carry_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
        change_cpsr_V(check_overflow_32(*getReg(i.rN), shift_operand, *getReg(i.rN) + shift_operand));
        break;
    }
    case OpCode::ORR: {
        *getReg(i.rD) = *getReg(i.rN) | shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    case OpCode::MOV: {
        *getReg(i.rD) = shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    case OpCode::BIC: {
        *getReg(i.rD) = *getReg(i.rN) & ~shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rD), 31));
            change_cpsr_Z(*getReg(i.rD) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    case OpCode::MVN: {
        *getReg(i.rN) = ~shift_operand;

        if(i.set_flags) {
            change_cpsr_N(Bit::test(*getReg(i.rN), 31));
            change_cpsr_Z(*getReg(i.rN) == 0);
            change_cpsr_C(shift_carry_out);
            // V unaffected
        }
        break;
    }
    }
}

inline void CPU::exec_mul_op(Arm::Multiply const &i) {
    u32 a = *getReg(i.rM), b = *getReg(i.rS);
    u32 result = a * b;

    for(int i = 0; i < 3; i++) {
#define get_byte(v) (Bit::mask<u32>(0xFF << (i * 8), v) >> (i * 8))

        u8 a_low = get_byte(a);
        u8 b_low = get_byte(b);

        if(!(a_low == b_low && (a_low == 0 || a_low == 0xFF))) {
            io->tick();
            // internal cycle, no prefetch
        }
#undef get_byte
    }

    if(i.accumulate) {
        result += *getReg(i.rN);

        io->tick();
        // internal cycle, no prefetch
    }

    *getReg(i.rD) = result;

    if(i.set_flags) {
        change_cpsr_N(Bit::test(result, 31));
        change_cpsr_Z(result == 0);
        // C and V unaffected
    }

    io->tick();
    // internal cycle, no prefetch
}

inline void CPU::exec_mull_op(Arm::MultiplyLong const &i) {
    u64 a = *getReg(i.rM), b = *getReg(i.rS);
    u64 result = static_cast<u64>(a) * static_cast<u64>(b);

    io->tick();
    // internal cycle, no prefetch

    for(int i = 0; i < 3; i++) {
#define get_byte(v) (Bit::mask<u32>(0xFF << (i * 8), v) >> (i * 8))

        u8 a_low = get_byte(a);
        u8 b_low = get_byte(b);

        if(!(a_low == b_low && (a_low == 0 || a_low == 0xFF))) {
            io->tick();
            // internal cycle, no prefetch
        }
#undef get_byte
    }

    if(i.accumulate) {
        u64 acc = (static_cast<u64>(*getReg(i.rDHi)) << 32) | static_cast<u64>(*getReg(i.rDLo));
        result += acc;

        io->tick();
        // internal cycle, no prefetch
    }

    *getReg(i.rDLo) = static_cast<u32>(result & 0xFFFFFFFF);

    io->tick();
    // internal cycle, no prefetch

    *getReg(i.rDHi) = static_cast<u32>((result >> 32) & 0xFFFFFFFF);

    io->tick();
    // internal cycle, no prefetch

    if(i.set_flags) {
        change_cpsr_N(Bit::test(result, 63));
        change_cpsr_Z(result == 0);
        // C and V unaffected
    }
}

inline void CPU::exec_sdt_load_op(Arm::SingleDataTransfer const &i, u32 offset) {
#define calc_sub_idx(reg, offset)          (*getReg(i.rN) - offset)
#define calc_add_idx(reg, offset)          (*getReg(i.rN) + offset)
#define calc_auto_idx(reg, offset, is_add) (is_add ? calc_add_idx(reg, offset) : calc_sub_idx(reg, offset))

    u32 index;
    if(i.is_pre_idx) {
        index = calc_auto_idx(i.rN, offset, i.is_inc);
        if(!i.is_byte && (index % getWordSize()) != 0) {
            raise_exception(ExceptionType::DataAbort);
        }
        if(i.write_back) {
            *getReg(i.rN) = index;
        }
    } else {
        index = *getReg(i.rN);
    }

    // cycle 3
    io->tick();
    // no prefetch because io
    *getReg(i.rD) = io->read(index) & (!i.is_byte ? 0xFFFFFFFF : 0xFF);

    if(!i.is_pre_idx) {
        index         = calc_auto_idx(i.rN, offset, i.is_inc);

        // base reg is always written on a post-idx
        *getReg(i.rN) = index;
    }

#undef calc_auto_idx
#undef calc_add_idx
#undef calc_sub_idx
}

inline void CPU::exec_sdt_store_op(Arm::SingleDataTransfer const &i, u32 offset) {
#define calc_sub_idx(reg, offset)          (*getReg(reg) - (offset))
#define calc_add_idx(reg, offset)          (*getReg(reg) + (offset))
#define calc_auto_idx(reg, offset, is_add) ((is_add) ? calc_add_idx(reg, offset) : calc_sub_idx(reg, offset))

    u32 index;
    if(i.is_pre_idx) {
        index = calc_auto_idx(i.rN, offset, i.is_inc);
        if(!i.is_byte && (index % getWordSize()) != 0) {
            raise_exception(ExceptionType::DataAbort);
        }
        if(i.write_back) {
            *getReg(i.rN) = index;
        }
    } else {
        index = *getReg(i.rN);
    }

    io->tick();
    // no prefetch because io
    io->write(index, *getReg(i.rD));

    if(!i.is_pre_idx) {
        index         = calc_auto_idx(i.rN, offset, i.is_inc);

        // base reg is always written on a post-idx
        *getReg(i.rN) = index;
    }

#undef calc_auto_idx
#undef calc_add_idx
#undef calc_sub_idx
}

inline u32 compute_hwsd_result(u32 data, bool halfwords, bool signed_data) {
    if(!halfwords) {
        bool sign     = Bit::test(data, 7);
        u32  signMask = sign && signed_data ? 0xFFFFFF00 : 0;
        return signMask | (data & 0xFF);
    } else {
        bool sign     = Bit::test(data, 15);
        u32  signMask = sign ? 0xFFFF0000 : 0;
        return signMask | (data & 0xFFFF);
    }
}

inline void CPU::exec_hwsd_load_op(Arm::HalfwordDataTransfer const &i, u32 offset) {
#define calc_sub_idx(reg, offset)          (*getReg(reg) - (offset))
#define calc_add_idx(reg, offset)          (*getReg(reg) + (offset))
#define calc_auto_idx(reg, offset, is_add) ((is_add) ? calc_add_idx(reg, offset) : calc_sub_idx(reg, offset))

    u32 index;
    if(i.is_pre_idx) {
        index = calc_auto_idx(i.rN, offset, i.is_inc);
        if(!i.halfwords && (index % 2) != 0) {
            raise_exception(ExceptionType::DataAbort); // TODO: unpredictable behavior
        }
        if(i.write_back) {
            *getReg(i.rN) = index;
        }
    } else {
        index = *getReg(i.rN);
    }

    // cycle 3
    io->tick();
    prefetch();

    *getReg(i.rD) = compute_hwsd_result(io->read(index), i.halfwords, i.signed_data);

    if(!i.is_pre_idx) {
        index         = calc_auto_idx(i.rN, offset, i.is_inc);

        // base reg is always written on a post-idx?
        *getReg(i.rN) = index;
    }

#undef calc_auto_idx
#undef calc_add_idx
#undef calc_sub_idx
}

inline void CPU::exec_hwsd_store_op(Arm::HalfwordDataTransfer const &i, u32 offset) {
#define calc_sub_idx(reg, offset)          (*getReg(reg) - (offset))
#define calc_add_idx(reg, offset)          (*getReg(reg) + (offset))
#define calc_auto_idx(reg, offset, is_add) ((is_add) ? calc_add_idx(reg, offset) : calc_sub_idx(reg, offset))

    u32 index;
    if(i.is_pre_idx) {
        index = calc_auto_idx(i.rN, offset, i.is_inc);
        if(!i.halfwords && (index % 2) != 0) {
            raise_exception(ExceptionType::DataAbort); // TODO: unpredictable behavior
        }
        if(i.write_back) {
            *getReg(i.rN) = index;
        }
    } else {
        index = *getReg(i.rN);
    }

    // cycle 3
    io->tick();
    prefetch();

    io->write(index, compute_hwsd_result(*getReg(i.rD), i.halfwords, i.signed_data));

    if(!i.is_pre_idx) {
        index         = calc_auto_idx(i.rN, offset, i.is_inc);

        // base reg is always written on a post-idx?
        *getReg(i.rN) = index;
    }

#undef calc_auto_idx
#undef calc_add_idx
#undef calc_sub_idx
}

inline void CPU::exec_bdt_store_op(Arm::BlockDataTransfer const &i) {
    u8  reg_count = std::popcount(i.registers);

    u32 start_index;
    u32 index;

    if(i.is_inc) {
        index       = *getReg(i.rN) + (reg_count << 2);
        start_index = *getReg(i.rN);
        if(i.is_pre_idx) {
            start_index += getWordSize();
        }
    } else {
        index       = *getReg(i.rN) - (reg_count << 2);
        start_index = index;
        if(!i.is_pre_idx) {
            start_index += getWordSize();
        }
    }

    if((start_index % getWordSize()) != 0) {
        raise_exception(ExceptionType::DataAbort);
    }

    if(i.write_back) {
        *getReg(i.rN) = index;
    }

    u16 registers = i.registers;
    for(u8 j = 0; j < 16; j++) {
        if(!Bit::test(registers, j)) {
            continue;
        }

        if(j == 15 && i.load_psr) {
            writeCPSR(*getSPSR());
        }

        io->tick();
        prefetch();

        io->write(start_index + (j << 2), *getReg(j));
    }
}

inline void CPU::exec_bdt_load_op(Arm::BlockDataTransfer const &i) {
    u8  reg_count = std::popcount(i.registers);

    u32 start_index;
    u32 index;

    if(i.is_inc) {
        index       = *getReg(i.rN) + (reg_count << 2);
        start_index = *getReg(i.rN);
        if(i.is_pre_idx) {
            start_index += getWordSize();
        }
    } else {
        index       = *getReg(i.rN) - (reg_count << 2);
        start_index = index;
        if(!i.is_pre_idx) {
            start_index += getWordSize();
        }
    }

    if((start_index % getWordSize()) != 0) {
        raise_exception(ExceptionType::DataAbort);
    }

    if(i.write_back) {
        *getReg(i.rN) = index;
    }

    u16 registers = i.registers;
    for(u8 j = 0; j < 16; j++) {
        if(!Bit::test(registers, j)) {
            continue;
        }

        if(j == 15 && i.load_psr) {
            writeCPSR(*getSPSR());
        }

        io->tick();
        prefetch();

        *getReg(j) = io->read(start_index + (j << 2));
    }
}
