#define NOB_STRIP_PREFIX
#define NOB_IMPLEMENTATION
#include "nob.h"

int main(int argc, char *argv[])
{
    NOB_GO_REBUILD_URSELF(argc, argv);
    Cmd cmd = {0};
    cmd_append(&cmd, "clang", "-Wall", "-Wextra", "-pedantic", "-D_CRT_SECURE_NO_WARNINGS");
    cmd_append(&cmd, "-g", "-fsanitize=address");
    cmd_append(&cmd, "-o", "build/writer.exe");
    cmd_append(&cmd, "tarfile.c", "writer.c");
    cmd_run(&cmd);

    cmd_append(&cmd, "clang", "-Wall", "-Wextra", "-pedantic", "-D_CRT_SECURE_NO_WARNINGS");
    cmd_append(&cmd, "-o", "build/reader.exe");
    cmd_append(&cmd, "tarfile.c", "reader.c");
    cmd_run(&cmd);

    cmd_append(&cmd, "build/writer.exe", "output_act.tar", "writer.c");
    cmd_run(&cmd);
    cmd_append(&cmd, "tar", "cvf", "output_exp.tar", "writer.c");
    cmd_run(&cmd);

    return 0;
}
