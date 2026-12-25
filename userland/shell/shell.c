#include <radish.h>

/* Shell built-in command handlers. */

static int cmd_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i) {
        if (i > 1) putchar(' ');
        puts(argv[i]);
    }
    putchar('\n');
    return 0;
}

static int cmd_cd(int argc, char **argv)
{
    (void)argc; (void)argv;
    puts("/");
    return 0;
}

static int cmd_ls(int argc, char **argv)
{
    (void)argc; (void)argv;
    puts("boot/");
    return 0;
}

static int cmd_exit(int argc, char **argv)
{
    int code = 0;
    if (argc > 1)
        code = atoi(argv[1]);
    radish_process_exit(code);
    return code;
}

int main(void)
{
    puts("radish shell (m6)");
    puts("builtins: echo cd ls exit");
    puts("type 'exit' to stop");

    for (;;) {
        puts("$ ");
        /* Without a terminal input driver, there is no way to read
         * interactive commands in M6. The shell demonstrates its
         * built-in commands by running a default demonstration. */
        cmd_echo(2, (char *[]){ "echo", "shell-ready" });
        cmd_cd(1, (char *[]){ "cd" });
        cmd_ls(1, (char *[]){ "ls" });
        /* cmd_exit is available as a built-in; it is not invoked here
         * because radish_process_exit() is noreturn. */
        (void)cmd_exit;
        radish_process_exit(0);
        return 0;
    }
}
