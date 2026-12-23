/*
 * PSP Forwarder Base (RetroArch PSP / ARK-5)
 * Generado por PSP Forwarder Studio
 *
 * Lee rom.cfg en la misma carpeta que este EBOOT.PBP:
 *   core = "ms0:/PSP/GAME/retroarch/cores/snes9x2005_plus_libretro_psp1.PBP"
 *   rom = "ms0:/ROMS/SNES/Super Metroid.sfc"
 *
 * Lanza directamente el core de RetroArch pasandole la ruta de la ROM como argv[1].
 */

#include <pspkernel.h>
#include <pspdebug.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

PSP_MODULE_INFO("PSPForwarder", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static void trim_line(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static int parse_cfg_value(const char *line, const char *key, char *out, size_t out_size) {
    size_t klen = strlen(key);
    if (strncmp(line, key, klen) != 0) return 0;

    const char *eq = strchr(line + klen, '=');
    if (!eq) return 0;
    const char *val = eq + 1;
    while (*val == ' ' || *val == '\t') val++;

    if (*val == '"') {
        val++;
        const char *end = strrchr(val, '"');
        size_t n = end ? (size_t)(end - val) : strlen(val);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, val, n);
        out[n] = '\0';
    } else {
        strncpy(out, val, out_size - 1);
        out[out_size - 1] = '\0';
        trim_line(out);
    }
    return 1;
}

static int read_rom_cfg(const char *cfg_path, char *core_out, size_t core_size, char *rom_out, size_t rom_size) {
    FILE *fp = fopen(cfg_path, "r");
    if (!fp) return -1;

    char line[512];
    int got_core = 0;
    int got_rom = 0;

    while (fgets(line, sizeof(line), fp)) {
        trim_line(line);
        if (line[0] == '#' || line[0] == '\0') continue;
        if (parse_cfg_value(line, "core", core_out, core_size)) got_core = 1;
        if (parse_cfg_value(line, "rom", rom_out, rom_size)) got_rom = 1;
    }

    fclose(fp);
    return (got_core && got_rom) ? 0 : -2;
}

int main(int argc, char *argv[]) {
    pspDebugScreenInit();

    char cfg_path[512];
    strncpy(cfg_path, "rom.cfg", sizeof(cfg_path) - 1);
    cfg_path[sizeof(cfg_path) - 1] = '\0';

    /* Resolver ruta absoluta de rom.cfg junto a este EBOOT.PBP */
    if (argc > 0 && argv[0]) {
        const char *slash = strrchr(argv[0], '/');
        if (slash) {
            size_t dir_len = (size_t)(slash - argv[0] + 1);
            if (dir_len + 8 < sizeof(cfg_path)) {
                memcpy(cfg_path, argv[0], dir_len);
                strcpy(cfg_path + dir_len, "rom.cfg");
            }
        }
    }

    char core_path[256] = {0};
    char rom_path[512] = {0};

    if (read_rom_cfg(cfg_path, core_path, sizeof(core_path), rom_path, sizeof(rom_path)) != 0) {
        pspDebugScreenPrintf("PSP Forwarder Studio\n\n");
        pspDebugScreenPrintf("Error: no se pudo leer %s\n", cfg_path);
        pspDebugScreenPrintf("Comprueba que core = ... y rom = ... existen.\n");
        sceKernelDelayThread(4000000);
        sceKernelExitGame();
        return 1;
    }

    /* Construir bloque argp: core_path\0rom_path\0 */
    char arg_block[1024];
    memset(arg_block, 0, sizeof(arg_block));

    size_t core_len = strlen(core_path) + 1;
    size_t rom_len = strlen(rom_path) + 1;

    if (core_len + rom_len >= sizeof(arg_block)) {
        pspDebugScreenPrintf("Error: ruta demasiado larga.\n");
        sceKernelDelayThread(4000000);
        sceKernelExitGame();
        return 1;
    }

    memcpy(arg_block, core_path, core_len);
    memcpy(arg_block + core_len, rom_path, rom_len);

    struct SceKernelLoadExecParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.args = (SceUInt)(core_len + rom_len);
    param.argp = arg_block;
    param.key  = "game";

    int res = sceKernelLoadExec(core_path, &param);

    /* Si falla en tu firmware, verifica que el core existe en ms0:/ */
    pspDebugScreenPrintf("Error sceKernelLoadExec (0x%08X)\n", res);
    pspDebugScreenPrintf("Core: %s\n", core_path);
    pspDebugScreenPrintf("ROM:  %s\n", rom_path);
    sceKernelDelayThread(5000000);
    sceKernelExitGame();
    return res;
}
