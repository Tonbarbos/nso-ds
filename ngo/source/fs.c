// NitroFS montado uma unica vez.
//
// nitroFSInit() so pode ser chamado uma vez: a segunda chamada devolve ENODEV,
// e como bank.c, live.c e o soundbank montavam cada um por conta propria, o
// primeiro a rodar ficava com o sistema de arquivos e os outros falhavam.
#include <nds.h>
#include <filesystem.h>
#include "fs.h"

int fs_ok;

int fs_mount(void)
{
    if (!fs_ok && nitroFSInit(NULL)) fs_ok = 1;
    return fs_ok;
}
