#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "./src/third-party/nob.h"

#define BUILD_DIR "./build/"
#define SRC_DIR "./src/"
#define ASSETS_DIR "./assets/"

//#define BUILD_ASCII2UXNSPRITES
#define BUILD_WINDOW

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
#elifdef BUILD_WINDOW
    cmd_append(&cmd, BUILD_DIR"ascii2uxnsprites", "-i", ASSETS_DIR"txt", "-o", ASSETS_DIR"tal", "-c", ASSETS_DIR"tal/sprites.tal");
    if (!cmd_run(&cmd)) return 1;
    
    cmd_append(&cmd, "uxnasm", SRC_DIR"window.tal", BUILD_DIR"window.rom");
    if (!cmd_run(&cmd)) return 1;
    
    if (argc > 0) {
      const char* arg = shift(argv, argc);
      if (strcmp(arg, "run") == 0) {
        cmd_append(&cmd, "uxn2", "-2", BUILD_DIR"window.rom");
        if (!cmd_run(&cmd)) return 1;
      }
    } 
#else
    nob_log(ERROR, "Nothing to build!!!");
    return 1;
#endif

    
    
    return 0;
}
