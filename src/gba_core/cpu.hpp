#pragma once

#include "gba_core/io.hpp"

#include "arm_instruction.hh"
#include "common/core.hpp"

namespace Silver::GBA {
    enum class ExceptionType {
        Reset,
        UndefinedInstruction,
        SoftwareInterrupt,
        PrefetchAbort,
        DataAbort,
        FIQ,
        IRQ,
    };

    enum struct OperatingMode { USR = 0x10, FIQ = 0x11, IRQ = 0x12, SVC = 0x13, ABT = 0x17, UND = 0x1B, SYS = 0x1F };

    struct Registers {
        u32 low_regs[8];
        u32 hi_regs[5];
        u32 fiq_hi_regs[5];
        u32 lr[6];
        u32 sp[6];
        u32 pc;
        u32 cpsr;
        u32 spsr[5];
    };

    class CPU {
    public:
        CPU(IO_Bus *io, bool bootrom_enabled = false);
        ~CPU();

        void                      tick();

        Silver::DisassemblyResult disassemble(u32 addr);
        Registers                &getRegisters(std::vector<u32> &regs, u32 &cpsr, u32 &spsr);

    private:
        IO_Bus *io;

        u32     op1;
        u32     op2;
        void    prefetch();
        void    prefetch(u32 dest);
        void    compute_flags(bool set_flags, u32 value);
        void    execute();

        void    raise_exception(ExceptionType exception);

        u32     calc_shift_operand(Arm::ShiftType shift_type, u8 shift_amount, u8 reg_M, bool *carry_out = nullptr);

        bool    EvaluateCondition(Arm::Condition condition);

        // arm op interpreters
        void    branch(Arm::Branch const &i);
        void    branch_and_exchange(Arm::BranchAndExchange const &i);
        void    data_proc_reg(Arm::DataProcessing const &i);
        void    psr_transfer(Arm::PSRTransfer const &i);
        void    data_proc_shifted_reg(Arm::DataProcessing const &i);
        void    data_proc_immediate(Arm::DataProcessing const &i);
        void    multiply(Arm::Multiply const &i);
        void    multiply_long(Arm::MultiplyLong const &i);
        void    single_data_transfer_shifted_reg(Arm::SingleDataTransfer const &i);
        void    single_data_transfer_immediate(Arm::SingleDataTransfer const &i);
        void    halfword_data_transfer_shifted_reg(Arm::HalfwordDataTransfer const &i);
        void    halfword_data_transfer_immediate(Arm::HalfwordDataTransfer const &i);
        void    block_data_transfer(Arm::BlockDataTransfer const &i);
        void    swap(Arm::Swap const &i);
        void    software_interrupt(Arm::SoftwareInterrupt const &i);
        void    undefined_instruction(Arm::Undefined const &i);

        void    exec_dp_op(Arm::DataProcessing const &i, u32 shift_operand, bool shift_carry_out);
        void    exec_mul_op(Arm::Multiply const &i);
        void    exec_mull_op(Arm::MultiplyLong const &i);
        void    exec_sdt_load_op(Arm::SingleDataTransfer const &i, u32 offset);
        void    exec_sdt_store_op(Arm::SingleDataTransfer const &i, u32 offset);
        void    exec_hwsd_load_op(Arm::HalfwordDataTransfer const &i, u32 offset);
        void    exec_hwsd_store_op(Arm::HalfwordDataTransfer const &i, u32 offset);
        void    exec_bdt_load_op(Arm::BlockDataTransfer const &i);
        void    exec_bdt_store_op(Arm::BlockDataTransfer const &i);
    };
};