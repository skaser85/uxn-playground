#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "./third-party/nob.h"

#define BUILD_DIR "../build/"
#define SRC_DIR "./"

int main(int argc, char **argv)
{
    NOB_GO_REBUILD_URSELF(argc, argv);
    Nob_Cmd cmd = {0};
    cmd_append(&cmd, "cc", "-Wall", "-Wextra", "-ggdb", "-o", BUILD_DIR"ascii2hex", SRC_DIR"ascii2hex.c");
    if (!cmd_run(&cmd)) return 1;
   
    const char* program_name = shift(argv, argc);
    
    if (argc > 0) {
      const char* arg = shift(argv, argc);
      if (strcmp(arg, "run") == 0) {
        cmd_append(&cmd, BUILD_DIR"ascii2hex");
        if (!cmd_run(&cmd)) return 1;
      }
    } 
    
    return 0;
}
