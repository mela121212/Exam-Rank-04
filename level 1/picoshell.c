/* Assignment name:    picoshell
Expected files:        picoshell.c
Allowed functions:    close, fork, wait, exit, execvp, dup2, pipe
___

Write the following function:

int    picoshell(char *cmds[]);

The goal of this function is to execute a pipeline. It must execute each
commands [sic] of cmds and connect the output of one to the input of the
next command (just like a shell).

Cmds contains a null-terminated list of valid commands. Each rows [sic]
of cmds are an argv array directly usable for a call to execvp. The first
arguments [sic] of each command is the command name or path and can be passed
directly as the first argument of execvp.

If any error occur [sic], The function must return 1 (you must of course
close all the open fds before). otherwise the function must wait all child
processes and return 0. You will find in this directory a file main.c which
contain [sic] something to help you test your function.


Examples: 
./picoshell /bin/ls "|" /usr/bin/grep picoshell
picoshell
./picoshell echo 'squalala' "|" cat "|" sed 's/a/b/g'
squblblb/
*/

#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <stdlib.h>
#include <stdio.h>

int picoshell(char **cmds[])
{
    int i = 0;
    int fd[2];
    pid_t   pid;
    int prev_read_end = -1;
    int status;

    while(cmds[i] && cmds[i][0])
    {
        if (cmds[i + 1]) //si no es último cmd, hacer pipe
        {
            if(pipe(fd) == -1)
                return(1);
        }
        else //si es último cmd
        {
            fd[0] = -1;
            fd[1] = -1;
        }
        pid = fork(); //forkear
        if (pid == -1) //si va mal, cerrar todo (fds y prev_read_end)
        {
            if(fd[0] != -1)
                close(fd[0]);
            if(fd[1] != -1)
                close(fd[1]);
            if(prev_read_end != -1)
                close(prev_read_end);
            return(1);
        }
        if (pid == 0) //proceso hijo: redirecciones y execvp
        {
            if (prev_read_end != -1) //si no es primer cmd
            {
                if(dup2(prev_read_end, STDIN_FILENO) == -1)
                    exit(1);
                close(prev_read_end);
            }
            if (fd[1] != -1) //si no es último cmd
            {
                close(fd[0]);
                if(dup2(fd[1], STDOUT_FILENO) == -1)
                    exit(1);
                close(fd[1]);
            }
            execvp(cmds[i][0], cmds[i]);
            exit(1);
        }
        //proceso padre
        if(prev_read_end != -1)
            close(prev_read_end);
        if(fd[1] != -1) //si no es el ultimo, cerrar y copiar
        {
            close(fd[1]);
            prev_read_end = fd[0];
        }
        i ++;
    }
    //padre fuera del while
    while(wait(&status) > 0);
    /*{
        if(!WIFEXITED(status))
            return(1);
        else if (WEXITSTATUS(status) != 0)
            return (1);
    }*/
    if (prev_read_end != -1)
        close(prev_read_end);
    return(0);
}

/*int main()
{
    int num_cmds = 400;
    char ***cmds = malloc((num_cmds + 1) * sizeof(char**));
    int i = 0;

    while (i < num_cmds)
    {
        cmds[i] = malloc(sizeof(char*) * 3);
        cmds[i][0] = "echo";
        cmds[i][1] = "x";
        cmds[i][2] = NULL;
        i ++;
    }
    cmds[i] = NULL;
    
    int res = picoshell(cmds);
    if (res == 0)
        printf("picoshell terminada correctamente\n");
    else
        printf("picoshell termianda con exit status: %d\n", res);
    return(0);
}*/