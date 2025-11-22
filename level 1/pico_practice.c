#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

int    picoshell(char *cmds[])
{
    int i = 0;
    int fd[2];
    pid_t pid;
    int prev_read_end = -1;
    int status;

    while(cmds[i] && cmds[i][0])
    {
        if(cmds[i + 1])
        {
            if(pipe(fd) == -1)
                return(1);            
        }
        else
        {
            fd[0] = -1;
            fd[1] = -1;
        }
        pid = fork();
        if(pid == -1)
        {
            if(fd[0] != -1)
                close(fd[0]); 
            if(fd[1] != -1)
                close(fd[1]);
            if(prev_read_end != -1)
                close(prev_read_end);
            return(1);  
        }
        if(pid == 0)
        {
            if(prev_read_end != -1)
            {
                if(dup2(prev_read_end, STDIN_FILENO) == -1)
                    exit(1);
                close(prev_read_end);
            }
            if(fd[1] != -1)
            {
                close(fd[0]);
                if(dup2(fd[1], STDOUT_FILENO) == -1)
                    exit(1);
                close(fd[1]);
            }
            execvp(cmds[i][0], cmds[i]);
            exit(0);
        }
        if(prev_read_end != -1)
            close(prev_read_end);
        if(fd[1] != -1)
        {
            close(fd[1]);
            prev_read_end = fd[0];
        }
        i++;
    }
    while(wait(&status) > 0)
    {
        if(!WIFEXITED(status))
            return(1);
        else if(WEXITSTATUS(status) != 0)
            return(1);
    }
    if(prev_read_end != -1)
    

    
}
