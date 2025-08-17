#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int picoshell(char **cmds[])
{
    int pipefd[2];
    int pid;
    int i = 0;
    int in_fd = 0;

    while (cmds[i])
    {
        if (cmds[i + 1] && pipe(pipefd) == -1) {
            perror("pipe");
            return 1;
        }
        pid = fork();
        if (pid < 0) {
            perror("fork");
            return 1;
        }
        if (pid == 0)
        {
            if (in_fd)
            {
                dup2(in_fd, 0);
                close(in_fd);
            }
            if (cmds[i + 1])
            {
                close(pipefd[0]);
                dup2(pipefd[1], 1);
                close(pipefd[1]);
            }
            execvp(cmds[i][0], cmds[i]);
            perror("execvp");
            exit(1);
        }
        else {
            if (cmds[i + 1])
                close(pipefd[1]);
            if (in_fd != 0)
                close(in_fd);

            // if there is a next command, the read end of this pipe
            // becomes the input for the next command
            if (cmds[i + 1])
                in_fd = pipefd[0];
        }
        i++;
    }
    
    int status;
    while (wait(&status) > 0);

    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s cmd1 [args] '|' cmd2 [args] ...\n", argv[0]);
        return 1;
    }

    // allocate space for cmds (at most argc/2 + 1 commands)
    char ***cmds = malloc(sizeof(char **) * (argc + 1));
    if (!cmds)
    {
        perror("malloc");
        return 1;
    }

    int cmd_index = 0;
    int arg_start = 1;

    for (int i = 1; i <= argc; i++)
    {
        if (i == argc || strcmp(argv[i], "|") == 0)
        {
            int arg_count = i - arg_start;
            char **cmd_argv = malloc(sizeof(char *) * (arg_count + 1));
            if (!cmd_argv)
            {
                perror("malloc");
                return 1;
            }

            for (int j = 0; j < arg_count; j++)
                cmd_argv[j] = argv[arg_start + j];
            cmd_argv[arg_count] = NULL;

            cmds[cmd_index++] = cmd_argv;
            arg_start = i + 1;
        }
    }
    cmds[cmd_index] = NULL; // terminate cmds list

    // run pipeline
    int ret = picoshell(cmds);

    // free allocated memory for cmds
    for (int i = 0; i < cmd_index; i++)
        free(cmds[i]);
    free(cmds);

    return ret;
}
