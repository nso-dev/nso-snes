/* snescore_rtl.c - NSO SNES framework (snescore): minimal pure-C RTL glue
 * between NSO modules (snescore_cyc.h) and the vendored SNES hardware/recomp
 * core (systems/snes/runtime/snescore_hw). */
#include "snescore_rtl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "common_cpu_infra.h"
#include "common_rtl.h"
#include "cpu_state.h"
#include "generic_frame_driver.h"
#include "program_module.h"
#include "program_sources.h"
#include "recomp_hw.h"
#include "snes/apu.h"
#include "snes/cart.h"
#include "snes/cx4.h"
#include "snes/dma.h"
#include "snes/dsp.h"
#include "snes/interp_bridge.h"
#include "snes/joypad.h"
#include "snes/msu1.h"
#include "snes/ppu.h"
#include "snes/sa1.h"
#include "snes/saveload.h"
#include "snes/snes.h"
#include "audio_trace.h"
#include "ppu_dma_trace.h"
#include "diagnostics/replay_session.h"

/* ---- Globals expected by snescore_hw ---------------------------------- */
uint8  g_ram[0x20000];
const uint8 *g_rom;
uint8 *g_sram;
int    g_sram_size;
Ppu   *g_ppu;
Dma   *g_dma;
uint8  g_snesrecomp_last_hdmaen;
uint8  g_memsel;
uint64_t g_apu_last_sync_master;
uint64_t g_apu_pace_cycles_estimate;
uint64_t g_main_cpu_cycles_estimate;
bool   g_interp_apu_driving;

/* ---- Fatal error handler ---------------------------------------------- */
void Die(const char *error)
{
    fprintf(stderr, "snescore fatal: %s\n", error ? error : "(null)");
    abort();
}

/* ---- No-op trace / diagnostics / replay / program-source hooks -------- */
void RtlApuLock(void) {}
void RtlApuUnlock(void) {}
double RtlAudioOutputRate(void) { return (double)SNESCORE_DSP_RATE; }
bool RtlGuestScopeActive(void) { return false; }
void RtlGuestScopeCheckpoint(void) {}
void RtlSetStateExtraBound(RtlStateExtraBoundCallback *cb) { (void)cb; }
void SnesReplaySessionRomLoaded(const uint8_t *rom, size_t len) { (void)rom; (void)len; }

void audio_trace_on_consume(uint64_t r, uint32_t c, uint32_t a) { (void)r; (void)c; (void)a; }
void audio_trace_on_cpu_port_apply(uint8_t port, uint8_t val) { (void)port; (void)val; }
void audio_trace_on_cpu_port_read(uint8_t port, uint8_t val) { (void)port; (void)val; }
void audio_trace_on_reg_write(uint8_t reg, uint8_t val) { (void)reg; (void)val; }
void audio_trace_on_sample(int16_t l, int16_t r, int d, uint32_t f) { (void)l; (void)r; (void)d; (void)f; }
void audio_trace_on_spc_port_read(uint8_t port, uint8_t val) { (void)port; (void)val; }
void audio_trace_on_spc_port_write(uint8_t port, uint8_t val) { (void)port; (void)val; }
void audio_trace_set_beam_probe(AudioTraceBeamProbe fn) { (void)fn; }
void audio_trace_set_producer(int producer) { (void)producer; }

void ppudma_note_interrupt(int kind) { (void)kind; }
void ppudma_record_dma(int ch, int fb, uint8_t ab, uint16_t aa, uint8_t ba, uint16_t sz)
{
    (void)ch; (void)fb; (void)ab; (void)aa; (void)ba; (void)sz;
}

bool rtl_apu_extended_frame_timing(void) { return false; }
bool rtl_apu_frame_timeline_active(void) { return false; }
bool rtl_apu_master_clock(void) { return false; }
uint8 rtl_apu_port_observers_read(uint16 reg, uint8 value) { (void)reg; return value; }
uint64_t rtl_cpu_master_now(void) { return g_cpu.master_cycles; }
uint8_t rtl_cpu_open_bus(void) { return g_cpu.open_bus; }
void rtl_port_log_cpu(uint16_t adr, char rw, uint8_t v) { (void)adr; (void)rw; (void)v; }
void rtl_reset_host_pacing(void)
{
    g_apu_last_sync_master = 0;
    g_apu_pace_cycles_estimate = 0;
    g_main_cpu_cycles_estimate = 0;
}

int snes_program_sources_register(const SnesProgramSources *sources) { (void)sources; return 0; }
void snes_program_sources_begin(void) {}
int snes_program_sources_apply(const SnesProgramModule *p, uint8_t *r, size_t l, const char *n) { (void)p; (void)r; (void)l; (void)n; return 0; }
void snes_program_sources_report(FILE *out) { (void)out; }
int snes_program_sources_require_interpreter(uint32_t off, const char *e) { (void)off; (void)e; return 0; }
void snes_program_sources_interpreter_only(const char *reason) { (void)reason; }

/* ---- APU synchronization on CPU $2140-$2143 touches ------------------- */
void rtl_sync_apu_to_cpu_locked(void)
{
    if (!g_snes || !g_snes->apu) return;
    g_snes->apuCatchupCycles += 32;
    snes_catchupApu(g_snes);
}

void rtl_sync_apu_for_access_locked(uint16_t adr)
{
    (void)adr;
    rtl_sync_apu_to_cpu_locked();
}

void RtlApuWrite(uint16 adr, uint8 val)
{
    if (!g_snes || !g_snes->apu) return;
    rtl_sync_apu_to_cpu_locked();
    apu_writePortNow(g_snes->apu, (uint8_t)(adr & 3u), val);
}

/* ---- ROM pointer & hardware register dispatch ------------------------- */
uint8 *RomPtr(uint32_t addr)
{
    uint8_t bank = (uint8_t)(addr >> 16);
    uint16_t lo = (uint16_t)addr;
    if (g_snes && cart_is_cx4_window(g_snes->cart, bank, lo)) {
        uint8_t *cx4p = cx4_ram_ptr(g_snes->cart->cx4, lo);
        if (cx4p) return cx4p;
    }
    uint8_t *mapped = (g_snes && g_snes->cart) ? cart_getRomPtr(g_snes->cart, bank, lo) : NULL;
    return mapped ? mapped : (uint8 *)(uintptr_t)g_rom;
}

void WriteReg(uint16 reg, uint8 value)
{
    if (g_snes) {
        snes_sync_master_clock(g_snes, g_cpu.master_cycles);
    }
    if (g_snes && cart_has_sa1(g_snes->cart) &&
        ((reg >= 0x2200u && reg < 0x2400u) || (reg >= 0x3000u && reg < 0x3800u))) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        cart_write(g_snes->cart, 0, reg, value);
        return;
    }
    if (reg >= 0x3000u && reg < 0x3300u && g_snes && g_snes->cart && g_snes->cart->type == CART_SUPERFX) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        cart_write(g_snes->cart, 0, reg, value);
    } else if (reg >= 0x2100u && reg < 0x2140u) {
        ppu_write(g_ppu, (uint8_t)(reg & 0xffu), value);
    } else if (reg >= 0x2140u && reg < 0x2180u) {
        RtlApuWrite(reg, value);
    } else if (reg >= 0x2180u && reg < 0x2184u) {
        snes_writeBBus(g_snes, (uint8_t)(reg & 0xffu), value);
    } else if (reg >= 0x4200u && reg < 0x4220u) {
        if (reg == 0x420Cu) g_snesrecomp_last_hdmaen = value;
        if (reg == 0x420Du) g_memsel = (uint8_t)(value & 1u);
        recomp_write_internal_reg(reg, value);
    } else if (reg >= 0x4300u && reg < 0x4380u) {
        dma_write(g_dma, reg, value);
    } else if (reg >= 0x4800u && reg < 0x4808u && g_snes && g_snes->cart && g_snes->cart->type == CART_SDD1) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        cart_write(g_snes->cart, 0, reg, value);
    }
}

uint8 ReadRegOpenBus(uint16 reg, uint8 open_bus)
{
    if (g_snes && cart_has_sa1(g_snes->cart) &&
        ((reg >= 0x2200u && reg < 0x2400u) || (reg >= 0x3000u && reg < 0x3800u))) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        return sa1_cpu_read(g_snes->cart->sa1, 0, reg, open_bus);
    }
    if (g_snes && ((reg >= 0x2100u && reg < 0x2140u) || reg == 0x4016u || reg == 0x4017u ||
                   (reg >= 0x4200u && reg < 0x4220u))) {
        snes_sync_master_clock(g_snes, g_cpu.master_cycles);
    }
    if (reg >= 0x3000u && reg < 0x3300u && g_snes && g_snes->cart && g_snes->cart->type == CART_SUPERFX) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        return cart_read(g_snes->cart, 0, reg);
    }
    if (reg >= 0x2100u && reg < 0x2140u) {
        uint8 v = ppu_read(g_ppu, (uint8_t)(reg & 0xffu));
        if (!ppu_reg_drives_bus((uint8_t)reg)) v = open_bus;
        return v;
    } else if (reg >= 0x2140u && reg < 0x2180u) {
        return snes_read(g_snes, reg);
    } else if (reg == 0x2180u) {
        return snes_readBBus(g_snes, (uint8_t)(reg & 0xffu));
    } else if (reg == 0x4016u || reg == 0x4017u) {
        return snes_readRegOpenBus(g_snes, reg, open_bus);
    } else if (reg >= 0x4200u && reg < 0x4220u) {
        return recomp_read_internal_reg(reg);
    } else if (reg >= 0x4300u && reg < 0x4380u) {
        return dma_read(g_dma, reg);
    } else if (reg >= 0x4800u && reg < 0x4808u && g_snes && g_snes->cart && g_snes->cart->type == CART_SDD1) {
        cart_sync_coprocessors(g_snes->cart, g_cpu.master_cycles);
        return cart_read(g_snes->cart, 0, reg);
    }
    return open_bus;
}

uint16 ReadRegWord(uint16 reg)
{
    if (reg >= 0x2140u && reg <= 0x217Fu) {
        rtl_sync_apu_for_access_locked(reg);
        uint8_t lo = g_snes->apu->outPorts[reg & 3u];
        uint8_t hi = g_snes->apu->outPorts[(reg + 1u) & 3u];
        g_cpu.open_bus = hi;
        return (uint16_t)lo | ((uint16_t)hi << 8);
    }
    uint8_t lo = ReadRegOpenBus(reg, g_cpu.open_bus);
    g_cpu.open_bus = lo;
    uint8_t hi = ReadRegOpenBus((uint16)(reg + 1u), g_cpu.open_bus);
    g_cpu.open_bus = hi;
    return (uint16_t)lo | ((uint16_t)hi << 8);
}

void WriteRegWord(uint16 reg, uint16 value)
{
    if (reg == 0x2118u) {
        WriteReg(0x2118u, (uint8)value);
        WriteReg(0x2119u, (uint8)(value >> 8));
        return;
    }
    if (reg >= 0x2140u && reg <= 0x217Fu) {
        WriteReg((uint16)(reg + 1u), (uint8)(value >> 8));
        WriteReg(reg, (uint8)value);
        return;
    }
    WriteReg(reg, (uint8)value);
    WriteReg((uint16)(reg + 1u), (uint8)(value >> 8));
}

/* ---- SimpleHdma for generic_frame_driver_draw_ppu_frame --------------- */
static const uint8 *simple_hdma_get_ptr(uint32_t addr)
{
    uint8_t bank = (uint8_t)(addr >> 16);
    uint16_t lo = (uint16_t)addr;
    if (bank == 0x7eu || bank == 0x7fu) {
        return &g_ram[((uint32_t)(bank & 1u) << 16) | lo];
    }
    if ((bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)) && lo < 0x2000u) {
        return &g_ram[lo];
    }
    return RomPtr(addr);
}

static bool simple_hdma_ptr_valid(const uint8 *p, size_t length)
{
    uintptr_t addr = (uintptr_t)p;
    uintptr_t ram_base = (uintptr_t)g_ram;
    if (addr >= ram_base) {
        size_t off = (size_t)(addr - ram_base);
        if (off <= sizeof(g_ram) && length <= sizeof(g_ram) - off) return true;
    }
    uint32_t rom_size = (g_snes && g_snes->cart) ? (uint32_t)g_snes->cart->romSize : 0u;
    uintptr_t rom_base = (uintptr_t)g_rom;
    if (g_rom && rom_size != 0u && addr >= rom_base) {
        size_t off = (size_t)(addr - rom_base);
        if (off <= rom_size && length <= (size_t)rom_size - off) return true;
    }
    return false;
}

void SimpleHdma_Init(SimpleHdma *c, DmaChannel *dc)
{
    if (g_snes) snes_set_hdma_beam_enabled(g_snes, false);
    if (!dc->hdmaActive) {
        c->table = NULL;
        return;
    }
    c->table = simple_hdma_get_ptr((uint32_t)dc->aAdr | ((uint32_t)dc->aBank << 16));
    c->rep_count = 0;
    c->mode = (uint8_t)(dc->mode | (dc->indirect << 6));
    c->ppu_addr = dc->bAdr;
    c->indir_bank = dc->indBank;
}

void SimpleHdma_DoLine(SimpleHdma *c)
{
    static const uint8 bAdrOffsets[8][4] = {
        {0, 0, 0, 0}, {0, 1, 0, 1}, {0, 0, 0, 0}, {0, 0, 1, 1},
        {0, 1, 2, 3}, {0, 1, 0, 1}, {0, 0, 0, 0}, {0, 0, 1, 1}
    };
    static const uint8 transferLength[8] = { 1, 2, 2, 4, 4, 4, 2, 4 };

    if (!c->table) return;
    bool do_transfer = false;
    if ((c->rep_count & 0x7fu) == 0u) {
        if (!simple_hdma_ptr_valid(c->table, 1)) { c->table = NULL; return; }
        c->rep_count = *c->table++;
        if (c->rep_count == 0u) { c->table = NULL; return; }
        if (c->mode & 0x40u) {
            if (!simple_hdma_ptr_valid(c->table, 2)) { c->table = NULL; return; }
            uint32_t addr = ((uint32_t)c->indir_bank << 16) | c->table[0] | ((uint32_t)c->table[1] << 8);
            c->indir_ptr = simple_hdma_get_ptr(addr);
            c->table += 2;
        }
        do_transfer = true;
    }
    if (do_transfer || (c->rep_count & 0x80u)) {
        for (int j = 0, n = transferLength[c->mode & 7u]; j < n; ++j) {
            const uint8 *src = (c->mode & 0x40u) ? c->indir_ptr : c->table;
            if (!simple_hdma_ptr_valid(src, 1)) { c->table = NULL; break; }
            uint8 v = *src;
            if (c->mode & 0x40u) c->indir_ptr++; else c->table++;
            uint8 reg = (uint8)(c->ppu_addr + bAdrOffsets[c->mode & 7u][j]);
            ppu_write(g_ppu, reg, v);
        }
    }
    c->rep_count--;
}

/* ---- Save / load linear memory stream --------------------------------- */
typedef struct {
    SaveLoadInfo base;
    uint8_t *buf;
    size_t   cap;
    size_t   pos;
    bool     saving;
    bool     error;
} MemSli;

static void mem_sli_func(SaveLoadInfo *info, void *data, size_t size)
{
    MemSli *m = (MemSli *)info;
    if (m->error) return;
    if (m->pos > m->cap || size > m->cap - m->pos) {
        m->error = true;
        return;
    }
    if (m->saving) {
        memcpy(m->buf + m->pos, data, size);
    } else {
        memcpy(data, m->buf + m->pos, size);
    }
    m->pos += size;
}

static bool mem_sli_peek(SaveLoadInfo *info, size_t offset, void *data, size_t size)
{
    MemSli *m = (MemSli *)info;
    if (m->saving || m->error) return false;
    if (offset > m->cap - m->pos || size > (m->cap - m->pos) - offset) return false;
    memcpy(data, m->buf + m->pos + offset, size);
    return true;
}

/* ---- Public snescore_hw lifecycle API --------------------------------- */
static uint64_t s_apu_frame_target;

bool snescore_hw_init(const char *game_name, const uint8_t *rom, size_t rom_len)
{
    if (!rom || rom_len < 32768u) return false;
    if (g_snes) {
        snescore_hw_shutdown();
    }
    RtlRegisterGame(snes_generic_frame_driver_game_info(game_name));
    const SnesProgramModule *mod = snes_program_module_find("main");
    if (mod) {
        snes_program_module_select(mod);
    }
    snes_generic_frame_driver_reset();
    g_snesrecomp_last_hdmaen = 0;
    g_memsel = 0;
    if (!SnesInit(rom, (int)rom_len)) {
        return false;
    }
    joypad_set_connected(0, 1);
    joypad_set_connected(1, 1);
    s_apu_frame_target = g_snes->apu ? g_snes->apu->portClock : 0u;
    return true;
}

void snescore_hw_reset(void)
{
    if (!g_snes) return;
    snes_generic_frame_driver_reset();
    g_snesrecomp_last_hdmaen = 0;
    g_memsel = 0;
    snes_reset(g_snes, true);
    cpu_state_init(&g_cpu, g_ram);
    rtl_reset_host_pacing();
    snes_rebase_master_clock(g_snes, g_cpu.master_cycles);
    SnesEnterNativeMode();
    s_apu_frame_target = g_snes->apu ? g_snes->apu->portClock : 0u;
}

void snescore_hw_shutdown(void)
{
    if (g_snes) {
        snes_free(g_snes);
        g_snes = NULL;
    }
    g_ppu = NULL;
    g_dma = NULL;
    g_rom = NULL;
    g_sram = NULL;
    g_sram_size = 0;
    snes_generic_frame_driver_reset();
}

void snescore_hw_frame(uint16_t p1_bits,
                       uint8_t *bgrx_out,
                       int16_t *pcm32k_out,
                       int max_audio_frames,
                       int *out_audio_frames)
{
    if (out_audio_frames) *out_audio_frames = 0;
    if (!g_snes || !g_ppu) return;

    uint16_t raw = joypad_auto_read_word(p1_bits);
    g_snes->input1_currentState = raw;
    joypad_set_pad(0, raw);

    snes_generic_frame_driver_run_frame();

    PpuBeginDrawing(g_ppu, bgrx_out, (size_t)SNESCORE_FB_W * 4u, 0u);
    snes_generic_frame_driver_draw_ppu_frame();

    if (g_snes->apu && g_snes->apu->dsp) {
        uint32_t guard = 0;
        while (dsp_available(g_snes->apu->dsp) < SNESCORE_DSP_FRAME_SAMPLES && guard < 32768u) {
            apu_cycle(g_snes->apu);
            ++guard;
        }
        uint32_t want = SNESCORE_DSP_FRAME_SAMPLES;
        if (want > (uint32_t)max_audio_frames) want = (uint32_t)max_audio_frames;
        uint32_t avail = dsp_available(g_snes->apu->dsp);
        if (avail > want) {
            dsp_trimSamples(g_snes->apu->dsp, want);
            avail = want;
        }
        if (avail > 0u && pcm32k_out) {
            uint32_t got = dsp_getSamples(g_snes->apu->dsp, pcm32k_out, (int)avail);
            if (out_audio_frames) *out_audio_frames = (int)got;
        }
    }
}

typedef struct {
    CpuState cpu;
    uint32_t resume_pc;
    uint8_t  last_hdmaen;
    uint8_t  memsel;
    uint16_t pad_reserved;
    uint64_t apu_frame_target;
} SnescoreExtraState;

bool snescore_hw_state_save(void *buf, size_t cap, size_t *out_len)
{
    if (!g_snes || !buf) return false;
    MemSli m = {
        .base = { .func = mem_sli_func, .peek = NULL },
        .buf = (uint8_t *)buf,
        .cap = cap,
        .pos = 0,
        .saving = true,
        .error = false,
    };
    snes_saveload_set_version(20u);
    snes_saveload(g_snes, &m.base);
    SnescoreExtraState ex = {
        .cpu = g_cpu,
        .resume_pc = snes_generic_frame_driver_get_resume_pc(),
        .last_hdmaen = g_snesrecomp_last_hdmaen,
        .memsel = g_memsel,
        .pad_reserved = 0,
        .apu_frame_target = s_apu_frame_target,
    };
    ex.cpu.ram = NULL;
    mem_sli_func(&m.base, &ex, sizeof(ex));
    if (m.error) return false;
    if (out_len) *out_len = m.pos;
    return true;
}

bool snescore_hw_state_load(const void *buf, size_t len)
{
    if (!g_snes || !buf || len < sizeof(SnescoreExtraState)) return false;
    MemSli m = {
        .base = { .func = mem_sli_func, .peek = mem_sli_peek },
        .buf = (uint8_t *)(uintptr_t)buf,
        .cap = len,
        .pos = 0,
        .saving = false,
        .error = false,
    };
    snes_saveload_set_version(20u);
    snes_saveload(g_snes, &m.base);
    SnescoreExtraState ex;
    mem_sli_func(&m.base, &ex, sizeof(ex));
    if (m.error) return false;
    g_cpu = ex.cpu;
    g_cpu.ram = g_ram;
    snes_generic_frame_driver_set_resume_pc(ex.resume_pc);
    g_snesrecomp_last_hdmaen = ex.last_hdmaen;
    g_memsel = ex.memsel;
    s_apu_frame_target = ex.apu_frame_target;
    return true;
}
