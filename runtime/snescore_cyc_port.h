/* snescore_cyc_port.h - NSO SNES framework (snescore): shared nobuild driver
 * for SNESRecomp ports.
 *
 * Each port's nobuild.c declares its game-specific metadata and generated bank
 * source list in a SnescoreCycPort struct, then delegates to
 * snescore_cyc_port_main(argc, argv, &cfg, __FILE__).
 *
 * Include after nobuild.h (with NOBUILD_IMPLEMENTATION) and snescore_nobuild.h. */
#ifndef SNESCORE_CYC_PORT_H
#define SNESCORE_CYC_PORT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *game;
    const char *rom_env;
    const char *rom_usage;
    const char *so;
    const char *module_src;
    const char *module_obj;
    const char *assets_symbol;
    size_t      rom_skip;
    size_t      rom_limit;
    const char *const *gen_sources;
    size_t      gen_count;
} SnescoreCycPort;

static const char *g_snes_rom;

static const char *const g_snescore_hw_sources[] = {
    "common_cpu_infra.c",
    "cpu_state.c",
    "crc32.c",
    "execution_mode.c",
    "generic_frame_driver.c",
    "guarded_patch.c",
    "program_module.c",
    "recomp_hw.c",
    "sha256.c",
    "util.c",
    "widescreen.c",
    "snes/apu.c",
    "snes/audio_shadow.c",
    "snes/cart.c",
    "snes/color_lut.c",
    "snes/cpu.c",
    "snes/cx4.c",
    "snes/dma.c",
    "snes/dsp.c",
    "snes/dsp_clock.c",
    "snes/dsp_shadow.c",
    "snes/dsp1.c",
    "snes/dsp1_hle.c",
    "snes/hd_jobs.c",
    "snes/interp_bridge.c",
    "snes/interp816.c",
    "snes/joypad.c",
    "snes/last_cycle.c",
    "snes/metatile_background.c",
    "snes/msu1.c",
    "snes/ppu.c",
    "snes/ppu_legacy.c",
    "snes/sa1.c",
    "snes/sdd1.c",
    "snes/snes.c",
    "snes/snes_other.c",
    "snes/spc.c",
    "snes/superfx.c",
    "snes/tier2_capture.c",
    "snes/ws_guard.c",
    "snes/ws_picture_extend.c",
    "snes/ws_region.c",
    "snes/ws_shadow.c",
};

static inline Cstr snescore_cyc_port_obj_for(Cstr prefix, Cstr rel)
{
    size_t n = strlen(rel);
    char *flat = (char *)malloc(n + 1);
    if (!flat) PANIC("oom");
    for (size_t i = 0; i < n; ++i) {
        flat[i] = (rel[i] == '/' || rel[i] == '.') ? '_' : rel[i];
    }
    flat[n] = '\0';
    return CONCAT("build/", prefix, flat, ".o");
}

static inline void snescore_cyc_port_run(Cstr_Array args)
{
    Cmd cmd = { .line = args };
    cmd_run_sync(cmd);
}

static inline int snescore_cyc_port_compile_strict(const SnescoreCycPort *cfg,
                                                   Cstr src, Cstr obj,
                                                   int include_nso_sdk)
{
    const char *nso = snescore_nb_nso_dir(cfg->game);
    Cstr hw = PATH(nso, "systems", "snes", "runtime", "snescore_hw");
    int dirty = !PATH_EXISTS(obj) || is_path1_modified_after_path2(src, obj) ||
                snescore_nb_snescore_changed(obj) ||
                (include_nso_sdk && snescore_nb_host_changed(cfg->game, obj));
    if (!dirty) return 0;

    Cstr_Array args = cstr_array_make(snescore_nb_cc(), SNESCORE_CFLAGS,
                                      snescore_nb_runtime_include(),
                                      CONCAT("-I", hw),
                                      CONCAT("-I", hw, "/snes"),
                                      NULL);
    if (include_nso_sdk) {
        args = cstr_array_append(args, CONCAT("-I", nso, "/sdk"));
        args = cstr_array_append(args, snescore_nb_raylib_include());
    }
    args = cstr_array_append(args, "-c");
    args = cstr_array_append(args, "-o");
    args = cstr_array_append(args, obj);
    args = cstr_array_append(args, src);
    snescore_cyc_port_run(args);
    return 1;
}

static inline int snescore_cyc_port_compile_thirdparty(const SnescoreCycPort *cfg,
                                                       Cstr src, Cstr obj,
                                                       int is_generated)
{
    const char *nso = snescore_nb_nso_dir(cfg->game);
    Cstr hw = PATH(nso, "systems", "snes", "runtime", "snescore_hw");
    int dirty = !PATH_EXISTS(obj) || is_path1_modified_after_path2(src, obj);
    if (!dirty) return 0;

    Cstr_Array args = cstr_array_make(
        snescore_nb_cc(),
        "-std=c11", "-O2", "-fPIC", "-fvisibility=hidden", "-w",
        "-DSNESRECOMP_TRACE=0", "-DSNESRECOMP_ENABLE_MODS=0",
        "-DSYSTEM_VOLUME_MIXER_AVAILABLE=0",
        "-DSNESRECOMP_APU_NATIVE=1", "-DSNESRECOMP_DSP_NATIVE_MIX=1",
        "-DSNESRECOMP_PPU_SPAN_RENDERER=1", "-DSNESRECOMP_INTERP_FUSED_ROM_READ=1",
        "-DSNESRECOMP_LEGACY_MODE7_NATIVE=1", "-DSNESRECOMP_SA1_TIMER_NATIVE=1",
        "-DSNESRECOMP_SUPERFX_IDLE_NATIVE=1", "-DSNESRECOMP_CX4_GRAPHICS_HLE=1",
        "-DSNESRECOMP_SUPERFX_TASK_HLE=1", "-DSNESRECOMP_CRC32_SLICES=8",
        "-DSNESRECOMP_EXECUTION_DEFAULT_MODE=0",
        CONCAT("-I", hw),
        CONCAT("-I", hw, "/snes"),
        NULL);
    if (is_generated) {
        args = cstr_array_append(args, "-Wno-implicit-function-declaration");
        args = cstr_array_append(args, "-Icore/generated");
    }
    args = cstr_array_append(args, "-c");
    args = cstr_array_append(args, "-o");
    args = cstr_array_append(args, obj);
    args = cstr_array_append(args, src);
    snescore_cyc_port_run(args);
    return 1;
}

static inline int snescore_cyc_port_build_module(const SnescoreCycPort *cfg)
{
    const char *nso = snescore_nb_nso_dir(cfg->game);
    Cstr hw = PATH(nso, "systems", "snes", "runtime", "snescore_hw");
    int changed = 0;

    MKDIRS("build");
    if (!g_snes_rom) {
        PANIC("%s", cfg->rom_usage);
    }

    /* 1. Compile vendored LakeSnes + recomp bridge C files */
    size_t hw_count = sizeof(g_snescore_hw_sources) / sizeof(g_snescore_hw_sources[0]);
    for (size_t i = 0; i < hw_count; ++i) {
        Cstr src = PATH(hw, g_snescore_hw_sources[i]);
        Cstr obj = snescore_cyc_port_obj_for("hw_", g_snescore_hw_sources[i]);
        changed |= snescore_cyc_port_compile_thirdparty(cfg, src, obj, 0);
    }

    /* 2. Compile our strict-C23 snescore_rtl.c */
    Cstr rtl_src = PATH(hw, "snescore_rtl.c");
    Cstr rtl_obj = "build/hw_snescore_rtl.o";
    changed |= snescore_cyc_port_compile_strict(cfg, rtl_src, rtl_obj, 0);

    /* 3. Compile game's generated C files */
    for (size_t i = 0; i < cfg->gen_count; ++i) {
        Cstr src = cfg->gen_sources[i];
        Cstr obj = snescore_cyc_port_obj_for("gen_", src);
        changed |= snescore_cyc_port_compile_thirdparty(cfg, src, obj, 1);
    }

    /* 4. Bake ROM assets at build time */
    int embedded_changed = snescore_nb_embed_rom(g_snes_rom, cfg->assets_symbol,
                                                 cfg->rom_skip, cfg->rom_limit);
    if (embedded_changed && PATH_EXISTS("build/embedded_rom.o")) {
        RM("build/embedded_rom.o");
    }
    changed |= embedded_changed;
    changed |= snescore_cyc_port_compile_thirdparty(cfg, "build/embedded_rom.c",
                                                    "build/embedded_rom.o", 0);

    /* 5. Compile port's strict-C23 module/nsomod.c */
    changed |= snescore_cyc_port_compile_strict(cfg, cfg->module_src, cfg->module_obj, 1);

    /* 6. Link shared module */
    if (changed || !PATH_EXISTS(cfg->so) ||
        is_path1_modified_after_path2(SNESCORE_NB_EXPORT_MAP, cfg->so)) {
        Cstr_Array args = cstr_array_make(snescore_nb_cc(), "-shared", "-fPIC", "-fvisibility=hidden",
                                          "-o", cfg->so, cfg->module_obj, "build/embedded_rom.o",
                                          rtl_obj, NULL);
        for (size_t i = 0; i < hw_count; ++i) {
            args = cstr_array_append(args, snescore_cyc_port_obj_for("hw_", g_snescore_hw_sources[i]));
        }
        for (size_t i = 0; i < cfg->gen_count; ++i) {
            args = cstr_array_append(args, snescore_cyc_port_obj_for("gen_", cfg->gen_sources[i]));
        }
        args = cstr_array_append(args, "-lm");
        args = cstr_array_append(args, SNESCORE_NB_VERSION_SCRIPT);
        snescore_cyc_port_run(args);
    }
    return changed;
}

static inline int snescore_cyc_port_main(int argc, char **argv, const SnescoreCycPort *cfg,
                                         const char *driver_path)
{
    GO_REBUILD_URSELF(argc, argv);
    (void)driver_path;

    const char *cmd = (argc > 1) ? argv[1] : "module";
    g_snes_rom = (argc > 2) ? argv[2] : getenv(cfg->rom_env);

    if (strcmp(cmd, "clean") == 0) {
        CMD("rm", "-rf", "build");
        return 0;
    }
    if (strcmp(cmd, "module") == 0) {
        snescore_cyc_port_build_module(cfg);
        return 0;
    }
    if (strcmp(cmd, "install") == 0) {
        const char *nso = snescore_nb_nso_dir(cfg->game);
        Cstr dst_dir = PATH(nso, "systems", "snes", "games", cfg->game);
        Cstr dst_so = PATH(dst_dir, CONCAT("lib", cfg->game, "mod.so"));
        snescore_cyc_port_build_module(cfg);
        MKDIRS(dst_dir);
        CMD("/bin/cp", "-f", cfg->so, dst_so);
        return 0;
    }
    PANIC("unknown command '%s' (expected: module | install | clean)", cmd);
    return 1;
}

#endif /* SNESCORE_CYC_PORT_H */
