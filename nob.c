#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "./src/third-party/nob.h"

#define BUILD_DIR "./build/"
#define SRC_DIR "./src/"
#define ASSETS_DIR "./assets/"

//#define BUILD_ASCII2UXNSPRITES
#define BUILD_BLOCK_DUDE
//#define BUILD_SPRITE_MAKER

int main(int argc, char **argv)
{
    NOB_GO_REBUILD_URSELF(argc, argv);
    Nob_Cmd cmd = {0};

    const char* program_name = shift(argv, argc);

#ifdef BUILD_ASCII2UXNSPRITES
    cmd_append(&cmd, "cc", "-Wall", "-Wextra", "-ggdb", "-o", BUILD_DIR"ascii2uxnsprites", SRC_DIR"ascii2uxnsprites.c");
    if (!cmd_run(&cmd)) return 1;
    if (argc > 0) {
      const char* arg = shift(argv, argc);
      if (strcmp(arg, "run") == 0) {
        cmd_append(&cmd, BUILD_DIR"ascii2uxnsprites");
        if (!cmd_run(&cmd)) return 1;
      }
    } 
#elifdef BUILD_BLOCK_DUDE
    cmd_append(&cmd, BUILD_DIR"ascii2uxnsprites", "-m", "tal2singlefile", "-i", ASSETS_DIR"tal", "-o", ASSETS_DIR"tal/sprites.tal");
    if (!cmd_run(&cmd)) return 1;
    
    cmd_append(&cmd, "uxnasm", SRC_DIR"block-dude.tal", BUILD_DIR"block-dude.rom");
    if (!cmd_run(&cmd)) return 1;
    
    if (argc > 0) {
      const char* arg = shift(argv, argc);
      if (strcmp(arg, "run") == 0) {
        cmd_append(&cmd, "uxn2", "-2", BUILD_DIR"block-dude.rom");
        if (!cmd_run(&cmd)) return 1;
      }
    }
#elifdef BUILD_SPRITE_MAKER
    cmd_append(&cmd, "cc", "-Wall", "-Wextra", "-ggdb");
    cmd_append(&cmd, "-I./src/third-party/raylib/src");
    cmd_append(&cmd, "-o", BUILD_DIR"sprite-maker", SRC_DIR"sprite-maker.c");
    cmd_append(&cmd, "./src/third-party/raylib/src/libraylib.a");
    cmd_append(&cmd, "-lGL", "-lm", "-lpthread", "-ldl", "-lrt", "-lX11");
    if (!cmd_run(&cmd)) return 1;

    if (argc > 0) {
      const char* arg = shift(argv, argc);
      if (strcmp(arg, "run") == 0) {
        cmd_append(&cmd, BUILD_DIR"sprite-maker");
        if (!cmd_run(&cmd)) return 1;
      }
    } 
#else
    nob_log(ERROR, "Nothing to build!!!");
    return 1;
#endif

    
    
    return 0;
}
