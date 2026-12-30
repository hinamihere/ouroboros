#define NOB_IMPLEMENTATION
#include "nob.h"

int main(int argc, char **argv)
{
        Nob_Cmd cmd = {0};

        NOB_GO_REBUILD_URSELF(argc, argv);

        if (!nob_mkdir_if_not_exists("build")) return 1;

        nob_cmd_append(&cmd, "cc", "-std=gnu89", "-Wall", "-Wextra", "-g");
        nob_cmd_append(&cmd, "-fsanitize=address,undefined");
	nob_cmd_append(&cmd, "-o", "build/test", "vm.c", "test.c");
        if (!nob_cmd_run(&cmd)) return 1;

        nob_cmd_append(&cmd, "./build/test");
        if (!nob_cmd_run(&cmd)) return 1;
	
	nob_cmd_append(&cmd, "cc", "-std=gnu89", "-Wall", "-Wextra", "-g");
	nob_cmd_append(&cmd, "-o", "build/ouroboros", "vm.c", "main.c");
	if (!nob_cmd_run(&cmd)) return 1;

	nob_cmd_append(&cmd, "cc", "-std=gnu89", "-Wall", "-Wextra", "-g");
	nob_cmd_append(&cmd, "-o", "build/asm", "asm.c");
	if (!nob_cmd_run(&cmd)) return 1;
	return 0;
}
