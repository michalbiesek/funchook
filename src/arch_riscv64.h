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
#ifndef FUNCHOOK_RISCV64_H
#define FUNCHOOK_RISCV64_H 1

#define FUNCHOOK_RISCV64_REG_T0  (1u<<0)
#define FUNCHOOK_RISCV64_REG_T1  (1u<<1)
#define FUNCHOOK_RISCV64_REG_T2  (1u<<2)
#define FUNCHOOK_RISCV64_REG_T3  (1u<<3)
#define FUNCHOOK_RISCV64_REG_T4  (1u<<4)
#define FUNCHOOK_RISCV64_REG_T5  (1u<<5)
#define FUNCHOOK_RISCV64_REG_T6  (1u<<6)
#define FUNCHOOK_RISCV64_REG_A0  (1u<<7)
#define FUNCHOOK_RISCV64_REG_A1  (1u<<8)
#define FUNCHOOK_RISCV64_REG_A2  (1u<<9)
#define FUNCHOOK_RISCV64_REG_A3  (1u<<10)
#define FUNCHOOK_RISCV64_REG_A4  (1u<<11)
#define FUNCHOOK_RISCV64_REG_A5  (1u<<12)
#define FUNCHOOK_RISCV64_REG_A6  (1u<<13)
#define FUNCHOOK_RISCV64_REG_A7  (1u<<14)
#define FUNCHOOK_RISCV64_CORRUPTIBLE_REGS (FUNCHOOK_RISCV64_REG_T0 \
  | FUNCHOOK_RISCV64_REG_T1 | FUNCHOOK_RISCV64_REG_T2 \
  | FUNCHOOK_RISCV64_REG_T3 | FUNCHOOK_RISCV64_REG_T4 \
  | FUNCHOOK_RISCV64_REG_T5 | FUNCHOOK_RISCV64_REG_T6)

typedef enum {
    FUNCHOOK_RISCV64_INSN_OTHER = 0,
    FUNCHOOK_RISCV64_INSN_AUIPC,
    FUNCHOOK_RISCV64_INSN_JAL,
    FUNCHOOK_RISCV64_INSN_JALR,
    FUNCHOOK_RISCV64_INSN_BRANCH,
    FUNCHOOK_RISCV64_INSN_LOAD,
    FUNCHOOK_RISCV64_INSN_STORE,
} funchook_riscv64_insn_id_t;

#define MAX_INSN_CHECK_SIZE 64
/* size of an instruction to jump in the range +/-2GB */
#define REL4G_JUMP_SIZE 2
#define LITERAL_POOL_OFFSET (3 * REL4G_JUMP_SIZE + 2)
#define LITERAL_POOL_NUM (REL4G_JUMP_SIZE + 1)
#define TRAMPOLINE_SIZE (LITERAL_POOL_OFFSET + 2 * LITERAL_POOL_NUM)
#define MAX_PATCH_CODE_SIZE (REL4G_JUMP_SIZE + 4)

typedef uint32_t insn_t;

typedef struct {
    int dummy;
} ip_displacement_t;

typedef struct {
    funchook_riscv64_insn_id_t insn_id;
    uint32_t regs;
} funchook_insn_info_t;

#endif
