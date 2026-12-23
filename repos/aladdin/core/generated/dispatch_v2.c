/* Auto-generated from the authoritative LLE/AOT manifest. */
#include "cpu_state.h"

RecompReturn I_RESET_M1X1(CpuState *cpu);
RecompReturn I_NMI_M0X0(CpuState *cpu);
RecompReturn I_NMI_M0X1(CpuState *cpu);
RecompReturn I_NMI_M1X0(CpuState *cpu);
RecompReturn I_NMI_M1X1(CpuState *cpu);
RecompReturn I_IRQ_M0X0(CpuState *cpu);
RecompReturn I_IRQ_M0X1(CpuState *cpu);
RecompReturn I_IRQ_M1X0(CpuState *cpu);
RecompReturn I_IRQ_M1X1(CpuState *cpu);
RecompReturn bank_80_8111_M0X0(CpuState *cpu);
RecompReturn bank_80_8111_M0X1(CpuState *cpu);
RecompReturn bank_80_8111_M1X0(CpuState *cpu);
RecompReturn bank_80_8111_M1X1(CpuState *cpu);
RecompReturn bank_80_8332_M0X0(CpuState *cpu);
RecompReturn bank_80_8332_M0X1(CpuState *cpu);
RecompReturn bank_80_8332_M1X0(CpuState *cpu);
RecompReturn bank_80_8332_M1X1(CpuState *cpu);
RecompReturn bank_80_8366_M1X1(CpuState *cpu);
RecompReturn bank_80_837B_M0X1(CpuState *cpu);
RecompReturn bank_80_841E_M1X1(CpuState *cpu);
RecompReturn bank_80_8469_M1X1(CpuState *cpu);
RecompReturn bank_80_849E_M1X1(CpuState *cpu);
RecompReturn bank_80_84AA_M1X1(CpuState *cpu);
RecompReturn bank_80_84E2_M1X1(CpuState *cpu);
RecompReturn bank_80_851B_M1X1(CpuState *cpu);
RecompReturn bank_80_8577_M1X1(CpuState *cpu);
RecompReturn bank_80_8588_M1X1(CpuState *cpu);
RecompReturn bank_80_858F_M1X1(CpuState *cpu);
RecompReturn bank_80_85E2_M1X1(CpuState *cpu);
RecompReturn bank_80_867A_M0X1(CpuState *cpu);
RecompReturn bank_80_869A_M1X1(CpuState *cpu);
RecompReturn bank_80_86D9_M1X1(CpuState *cpu);
RecompReturn bank_80_8721_M1X1(CpuState *cpu);
RecompReturn bank_80_874F_M1X1(CpuState *cpu);
RecompReturn bank_80_8793_M1X1(CpuState *cpu);
RecompReturn bank_80_87FE_M1X1(CpuState *cpu);
RecompReturn bank_80_884C_M1X1(CpuState *cpu);
RecompReturn bank_80_8883_M1X1(CpuState *cpu);
RecompReturn bank_80_8899_M1X1(CpuState *cpu);
RecompReturn bank_80_B463_M1X1(CpuState *cpu);
RecompReturn bank_81_969F_M1X1(CpuState *cpu);
RecompReturn bank_81_96A8_M1X1(CpuState *cpu);

const DispatchEntry g_dispatch_table[] = {
    { 0x008000u, { NULL, NULL, NULL, I_RESET_M1X1 }, 0 },  /* I_RESET */
    { 0x00FFA4u, { I_NMI_M0X0, I_NMI_M0X1, I_NMI_M1X0, I_NMI_M1X1 }, 0 },  /* I_NMI */
    { 0x00FFA8u, { I_IRQ_M0X0, I_IRQ_M0X1, I_IRQ_M1X0, I_IRQ_M1X1 }, 0 },  /* I_IRQ */
    { 0x808007u, { NULL, NULL, NULL, NULL }, 0 },  /* bank_80_8007 */
    { 0x808111u, { bank_80_8111_M0X0, bank_80_8111_M0X1, bank_80_8111_M1X0, bank_80_8111_M1X1 }, 0 },  /* bank_80_8111 */
    { 0x808332u, { bank_80_8332_M0X0, bank_80_8332_M0X1, bank_80_8332_M1X0, bank_80_8332_M1X1 }, 0 },  /* bank_80_8332 */
    { 0x808366u, { NULL, NULL, NULL, bank_80_8366_M1X1 }, 0 },  /* bank_80_8366 */
    { 0x80837Bu, { NULL, bank_80_837B_M0X1, NULL, NULL }, 0 },  /* bank_80_837B */
    { 0x80841Eu, { NULL, NULL, NULL, bank_80_841E_M1X1 }, 0 },  /* bank_80_841E */
    { 0x808469u, { NULL, NULL, NULL, bank_80_8469_M1X1 }, 0 },  /* bank_80_8469 */
    { 0x80849Eu, { NULL, NULL, NULL, bank_80_849E_M1X1 }, 0 },  /* bank_80_849E */
    { 0x8084AAu, { NULL, NULL, NULL, bank_80_84AA_M1X1 }, 0 },  /* bank_80_84AA */
    { 0x8084E2u, { NULL, NULL, NULL, bank_80_84E2_M1X1 }, 0 },  /* bank_80_84E2 */
    { 0x80851Bu, { NULL, NULL, NULL, bank_80_851B_M1X1 }, 0 },  /* bank_80_851B */
    { 0x808577u, { NULL, NULL, NULL, bank_80_8577_M1X1 }, 0 },  /* bank_80_8577 */
    { 0x808588u, { NULL, NULL, NULL, bank_80_8588_M1X1 }, 0 },  /* bank_80_8588 */
    { 0x80858Fu, { NULL, NULL, NULL, bank_80_858F_M1X1 }, 0 },  /* bank_80_858F */
    { 0x8085E2u, { NULL, NULL, NULL, bank_80_85E2_M1X1 }, 0 },  /* bank_80_85E2 */
    { 0x80867Au, { NULL, bank_80_867A_M0X1, NULL, NULL }, 0 },  /* bank_80_867A */
    { 0x80869Au, { NULL, NULL, NULL, bank_80_869A_M1X1 }, 0 },  /* bank_80_869A */
    { 0x8086D9u, { NULL, NULL, NULL, bank_80_86D9_M1X1 }, 0 },  /* bank_80_86D9 */
    { 0x808721u, { NULL, NULL, NULL, bank_80_8721_M1X1 }, 0 },  /* bank_80_8721 */
    { 0x80874Fu, { NULL, NULL, NULL, bank_80_874F_M1X1 }, 0 },  /* bank_80_874F */
    { 0x808793u, { NULL, NULL, NULL, bank_80_8793_M1X1 }, 0 },  /* bank_80_8793 */
    { 0x8087FEu, { NULL, NULL, NULL, bank_80_87FE_M1X1 }, 0 },  /* bank_80_87FE */
    { 0x80884Cu, { NULL, NULL, NULL, bank_80_884C_M1X1 }, 0 },  /* bank_80_884C */
    { 0x808883u, { NULL, NULL, NULL, bank_80_8883_M1X1 }, 0 },  /* bank_80_8883 */
    { 0x808899u, { NULL, NULL, NULL, bank_80_8899_M1X1 }, 0 },  /* bank_80_8899 */
    { 0x80B463u, { NULL, NULL, NULL, bank_80_B463_M1X1 }, 0 },  /* bank_80_B463 */
    { 0x81969Fu, { NULL, NULL, NULL, bank_81_969F_M1X1 }, 0 },  /* bank_81_969F */
    { 0x8196A8u, { NULL, NULL, NULL, bank_81_96A8_M1X1 }, 0 },  /* bank_81_96A8 */
};

const unsigned g_dispatch_table_count =
    (unsigned)(sizeof(g_dispatch_table) / sizeof(g_dispatch_table[0]));

const RamRoutineGuard g_ram_routine_guards[] = {
    { 0xFFFFFFFFu, 0u, 0u },
};

const unsigned g_ram_routine_guard_count =
    (unsigned)(sizeof(g_ram_routine_guards) / sizeof(g_ram_routine_guards[0]));

/* Compiled resume entries (SNESRECOMP_AOT_RESUME). */
const AotResumeEntry g_aot_resume_table[] = {
    { 0xFFFFFFFFu, 0, NULL },
};
const unsigned g_aot_resume_count = 0u;
