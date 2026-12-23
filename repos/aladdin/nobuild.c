#define NOBUILD_IMPLEMENTATION
#include "nobuild.h"
#include "systems/snes/runtime/snescore_nobuild.h"
#include "systems/snes/runtime/snescore_cyc_port.h"

static const char *const GEN_SOURCES[] = {
    "core/generated/bank00_v2.c",
    "core/generated/bank80_v2.c",
    "core/generated/bank81_v2.c",
    "core/generated/dispatch_v2.c",
    "core/generated/module_v2.c",
    "core/generated/source_reads_v2.c",
    "core/generated/unresolved_stubs_v2.c",
};

int main(int argc, char **argv)
{
    static const SnescoreCycPort cfg = {
        .game          = "aladdin",
        .rom_env       = "ALADDIN_ROM",
        .rom_usage     = "aladdin: pass the Aladdin (USA) .sfc ROM path or set ALADDIN_ROM",
        .so            = "build/libaladdinmod.so",
        .module_src    = "module/nsomod.c",
        .module_obj    = "build/nsomod.o",
        .assets_symbol = "aladdin_assets",
        .rom_skip      = 0,
        .rom_limit     = 1310720,
        .gen_sources   = GEN_SOURCES,
        .gen_count     = sizeof(GEN_SOURCES) / sizeof(GEN_SOURCES[0]),
    };
    return snescore_cyc_port_main(argc, argv, &cfg, __FILE__);
}
