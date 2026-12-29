/* -*- indent-tabs-mode: nil -*-
 *
 * This file is part of Funchook.
 * https://github.com/kubo/funchook
 *
 * Funchook is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * As a special exception, the copyright holders of this library give
 * you permission to link this library with independent modules to
 * produce an executable, regardless of the license terms of these
 * independent modules, and to copy and distribute the resulting
 * executable under terms of your choice, provided that you also meet,
 * for each linked independent module, the terms and conditions of the
 * license of that module. An independent module is a module which is
 * not derived from or based on this library. If you modify this
 * library, you may extend this exception to your version of the
 * library, but you are not obliged to do so. If you do not wish to do
 * so, delete this exception statement from your version.
 *
 * Funchook is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Funchook. If not, see <http://www.gnu.org/licenses/>.
 */
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include "funchook_internal.h"
#include "disasm.h"

#undef PAGE_SIZE
#define PAGE_SIZE 4096

typedef struct {
    funchook_t *funchook;
    ip_displacement_t *rip_disp;
    const insn_t *src;
    const insn_t *dst_base;
    insn_t *dst;
} make_trampoline_context_t;

static int to_regno(funchook_t *funchook, uint32_t avail_regs, uint32_t *regno)
{
    if (avail_regs & FUNCHOOK_RISCV64_REG_T0) {
        *regno = 5;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T1) {
        *regno = 6;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T2) {
        *regno = 7;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T3) {
        *regno = 28;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T4) {
        *regno = 29;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T5) {
        *regno = 30;
    } else if (avail_regs & FUNCHOOK_RISCV64_REG_T6) {
        *regno = 31;
    } else {
        funchook_set_error_message(funchook, "All caller-saved registers are used.");
        return FUNCHOOK_ERROR_NO_AVAILABLE_REGISTERS;
    }
    return 0;
}

static int funchook_write_relative_4g_jump(funchook_t *funchook, const insn_t *src, const insn_t *dst, insn_t *out)
{
    intptr_t imm = (intptr_t)dst - ((intptr_t)src + 4);
    uint32_t imm20 = (uint32_t)(imm >> 12) & 0xFFFFFul;

    /* auipc t0, imm20  -> t0 = PC + (imm20 << 12) */
    out[0] = 0x00000017 | (5 << 7) | (imm20 << 20);
    /* jalr x0, 0(t0)   -> jump to t0 */
    out[1] = 0x00000067 | (6 << 15);
    funchook_log(funchook, "  Write relative +/-2G jump 0x"ADDR_FMT" -> 0x"ADDR_FMT"\n",
                 (size_t)src, (size_t)dst);
    return 0;
}

static int funchook_write_absolute_jump(funchook_t *funchook, insn_t *src, const insn_t *dst, uint32_t avail_regs)
{
    uint32_t regno;
    int rv = to_regno(funchook, avail_regs, &regno);
    if (rv != 0) {
        return rv;
    }
    /* auipc tN, 0       -> tN = PC + 4 (address of next insn) */
    src[0] = 0x00000017 | (regno << 7);
    /* addi tN, tN, 4    -> tN = address of ld insn */
    src[1] = 0x00000013 | (regno << 7) | (regno << 15) | (4 << 20);
    /* ld tN, 0(tN)      -> tN = *tN (target address from literal pool) */
    src[2] = 0x00003003 | (regno << 7) | (regno << 15) | (3 << 12);
    /* jalr x0, 0(tN)    -> jump to target */
    src[3] = 0x00000067 | (regno << 15);
    *(const void**)(src + 4) = dst;
    funchook_log(funchook, "  Write absolute jump 0x"ADDR_FMT" -> 0x"ADDR_FMT"\n",
                 (size_t)src, (size_t)dst);
    return 0;
}

static int funchook_write_jump_with_prehook(funchook_t *funchook, funchook_entry_t *entry, const uint8_t *dst)
{
    static const insn_t template[TRANSIT_CODE_SIZE] = TRANSIT_CODE_TEMPLATE;
    memcpy(entry->transit, template, sizeof(template));
    extern void funchook_hook_caller_asm(void);
    *(void**)(entry->transit + TRANSIT_HOOK_CALLER_ADDR) = (void*)funchook_hook_caller_asm;
    funchook_log(funchook, "  Write jump 0x"ADDR_FMT" -> 0x"ADDR_FMT" with hook caller 0x"ADDR_FMT"\n",
                 (size_t)entry->transit, (size_t)dst, (size_t)funchook_hook_caller);
    return 0;
}

static size_t target_addr(size_t addr, uint32_t ins, uint8_t insn_id)
{
    switch (insn_id) {
    case FUNCHOOK_RISCV64_INSN_AUIPC: {
        int32_t imm20 = (int32_t)((ins >> 12) & 0xFFFFF);
        if (imm20 & 0x80000) imm20 |= ~0xFFFFF;
        return addr + 4 + ((size_t)imm20 << 12);
    }
    case FUNCHOOK_RISCV64_INSN_JAL: {
        int32_t imm20 = (int32_t)(ins >> 12);
        if (imm20 & 0x80000) imm20 |= ~0xFFFFF;
        return addr + 4 + ((size_t)imm20 << 1);
    }
    case FUNCHOOK_RISCV64_INSN_BRANCH:
    case FUNCHOOK_RISCV64_INSN_LOAD:
    case FUNCHOOK_RISCV64_INSN_STORE: {
        /* Capstone provides branch/displacement info; handle in caller */
        return 0;
    }
    default:
        return 0;
    }
}

static int adjust_pc_relative(funchook_t *funchook, insn_t *dst, uint32_t ins, uint8_t insn_id, size_t src_addr, size_t dst_addr)
{
    intptr_t delta = (intptr_t)dst_addr - (intptr_t)src_addr;

    switch (insn_id) {
    case FUNCHOOK_RISCV64_INSN_AUIPC: {
        int32_t imm20 = (int32_t)((ins >> 12) & 0xFFFFF);
        int32_t new_imm20 = imm20 + (int32_t)(delta >> 12);
        *dst = (ins & ~0xFFFFF000) | ((uint32_t)new_imm20 << 20);
        return 0;
    }
    case FUNCHOOK_RISCV64_INSN_JAL: {
        int32_t imm20 = (int32_t)(ins >> 12);
        int32_t new_imm20 = imm20 + (int32_t)(delta >> 1);
        *dst = (ins & 0x00000FFF) | ((uint32_t)new_imm20 << 12);
        return 0;
    }
    case FUNCHOOK_RISCV64_INSN_BRANCH: {
        int32_t imm13 = (int32_t)(
            ((ins >> 31) & 0x1) << 12 |
            ((ins >> 7) & 0x1) << 11 |
            ((ins >> 25) & 0x3F) << 5 |
            ((ins >> 8) & 0xF) << 1
        );
        if (imm13 & 0x1000) imm13 |= ~0x1FFF;
        int32_t new_imm13 = imm13 + (int32_t)(delta >> 1);
        uint32_t new_ins = ins;
        new_ins &= ~(0x1u << 31);
        new_ins &= ~(0x1u << 7);
        new_ins &= ~(0x3Fu << 25);
        new_ins &= ~(0xFu << 8);
        new_ins |= ((uint32_t)((new_imm13 >> 12) & 1) << 31);
        new_ins |= ((uint32_t)((new_imm13 >> 11) & 1) << 7);
        new_ins |= ((uint32_t)((new_imm13 >> 5) & 0x3F) << 25);
        new_ins |= ((uint32_t)((new_imm13 >> 1) & 0xF) << 8);
        *dst = new_ins;
        return 0;
    }
    default:
        *dst = ins;
        return 0;
    }
}

int funchook_make_trampoline(funchook_t *funchook, ip_displacement_t *disp, const insn_t *func, insn_t *trampoline, size_t *trampoline_size)
{
    make_trampoline_context_t ctx;
    funchook_disasm_t disasm;
    int rv;
    const funchook_insn_t *insn;
    uint32_t avail_regs = FUNCHOOK_RISCV64_CORRUPTIBLE_REGS;
    size_t *literal_pool = (size_t*)(trampoline + LITERAL_POOL_OFFSET);

#define LDR_ADDR(regno, addr) do { \
    int imm12__ = (int)((size_t)literal_pool - (size_t)ctx.dst) * 4; \
    *(literal_pool++) = (addr); \
    *(ctx.dst++) = 0x00000017 | ((regno) << 7); \
    *(ctx.dst++) = 0x00000013 | ((regno) << 7) | ((regno) << 15) | ((imm12__) << 20); \
    *(ctx.dst++) = 0x00003003 | ((regno) << 7) | ((regno) << 15) | (3 << 12); \
} while (0)
#define BR_BY_REG(regno) do { \
    *(ctx.dst++) = 0x00000067 | ((regno) << 15); \
} while (0)

    memset(disp, 0, sizeof(*disp));
    memset(trampoline, 0, TRAMPOLINE_BYTE_SIZE);
    *trampoline_size = 0;
    ctx.funchook = funchook;
    ctx.src = func;
    ctx.dst_base = ctx.dst = trampoline;

    rv = funchook_disasm_init(&disasm, funchook, func, MAX_INSN_CHECK_SIZE, (size_t)func);
    if (rv != 0) {
        return rv;
    }

    funchook_log(funchook, "  Original Instructions:\n");
    while ((rv = funchook_disasm_next(&disasm, &insn)) == 0) {
        funchook_insn_info_t info = funchook_disasm_riscv64_insn_info(&disasm, insn);
        uint32_t ins = *ctx.src;
        size_t addr;

        funchook_disasm_log_instruction(&disasm, insn);
        avail_regs &= ~info.regs;

        switch (info.insn_id) {
        default:
            *(ctx.dst++) = ins;
            break;
        case FUNCHOOK_RISCV64_INSN_AUIPC:
        case FUNCHOOK_RISCV64_INSN_JAL:
        case FUNCHOOK_RISCV64_INSN_BRANCH:
        case FUNCHOOK_RISCV64_INSN_LOAD:
        case FUNCHOOK_RISCV64_INSN_STORE:
            addr = (size_t)ctx.src;
            {
                size_t tgt = target_addr(addr, ins, info.insn_id);
                if (tgt != 0) {
                    rv = adjust_pc_relative(funchook, ctx.dst, ins, info.insn_id, addr, (size_t)ctx.dst);
                    if (rv != 0) {
                        goto cleanup;
                    }
                } else {
                    *(ctx.dst++) = ins;
                }
            }
            break;
        }
        ctx.src++;

        if (ctx.src - func >= REL4G_JUMP_SIZE) {
            uint32_t regno;
            rv = to_regno(funchook, avail_regs, &regno);
            if (rv != 0) {
                goto cleanup;
            }
            LDR_ADDR(regno, (size_t)ctx.src);
            BR_BY_REG(regno);

            *trampoline_size = ctx.dst - ctx.dst_base;
            while ((rv = funchook_disasm_next(&disasm, &insn)) == 0) {
                funchook_insn_info_t info2 = funchook_disasm_riscv64_insn_info(&disasm, insn);
                funchook_disasm_log_instruction(&disasm, insn);
                size_t tgt = target_addr((size_t)ctx.src, *ctx.src, info2.insn_id);
                if (func < (const insn_t*)tgt && (const insn_t*)tgt < func + REL4G_JUMP_SIZE) {
                    funchook_set_error_message(funchook, "instruction jumping back to the hot-patched region was found");
                    rv = FUNCHOOK_ERROR_FOUND_BACK_JUMP;
                    goto cleanup;
                }
            }
            break;
        }
    }
    if (rv != FUNCHOOK_ERROR_END_OF_INSTRUCTION) {
        goto cleanup;
    }
    rv = 0;
    if (ctx.src - func < REL4G_JUMP_SIZE) {
        funchook_set_error_message(funchook, "Too short instructions");
        rv = FUNCHOOK_ERROR_TOO_SHORT_INSTRUCTIONS;
        goto cleanup;
    }
cleanup:
    funchook_disasm_cleanup(&disasm);
    return rv;
}

int funchook_fix_code(funchook_t *funchook, funchook_entry_t *entry, const ip_displacement_t *disp)
{
    void *hook_func = entry->hook_func ? entry->hook_func : entry->trampoline;

    /* func -> transit */
    funchook_write_relative_4g_jump(funchook, entry->target_func, entry->transit, entry->new_code);
    /* transit -> hook_func */
    if (entry->prehook) {
        funchook_write_jump_with_prehook(funchook, entry, hook_func);
    } else {
        funchook_write_absolute_jump(funchook, entry->transit, hook_func, FUNCHOOK_RISCV64_REG_T0);
    }
    return 0;
}

void *funchook_arg_get_int_reg_addr(const funchook_arg_handle_t *arg_handle, int pos)
{
    static const int arg_regs[] = {10, 11, 12, 13, 14, 15, 16, 17};
    if (pos < 0 || pos >= 8) {
        return NULL;
    }
    return (void*)(arg_handle->base_pointer + arg_regs[pos]);
}

void *funchook_arg_get_flt_reg_addr(const funchook_arg_handle_t *arg_handle, int pos)
{
    static const int flt_regs[] = {0, 1, 2, 3, 4, 5, 6, 7};
    if (pos < 0 || pos >= 8) {
        return NULL;
    }
    return (void*)(arg_handle->base_pointer + (8 + 16) + flt_regs[pos]);
}

void *funchook_arg_get_stack_addr(const funchook_arg_handle_t *arg_handle, int pos)
{
    return (void*)(arg_handle->base_pointer + (8 + 16 + 8 * 8) + pos);
}
