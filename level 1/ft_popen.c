/* Allowed functions: pipe, fork, dup2, execvp, close, exit

write the following function:

    int    ft_popen(const char *file, char *const argv[], char type)

The function must launch the executable file with the arguments argv (using execvp).
If the type is 'r' the function must return a file descriptor connected to the output of the command.
If the type is 'w' the function must return a file descriptor connected to the input of the command.
In case of error or invalid parameter the function must return -1.

example:

int main() {
    int fd = ft_popen("ls", (char const[]){"ls", NULL}, 'r');

    char line;
    while(line = get_next_line(fd))
        ft_putstr(line);
}

Hint: Do not leak file descriptors! */

#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

int ft_popen(const char *file, char *const argv[], char type)
{
    int fd[2];
    pid_t   pid;

    if (!file || !argv || (type != 'r' && type != 'w'))
        return (-1);

    if (pipe(fd) < 0)
        return (-1);
    pid = fork();
    if (pid < 0)
    {
        close(fd[0]);
        close(fd[1]);
        return (-1);
    }
    if (pid == 0)  //proceso hijo
    {
        if (type == 'r')
        {
            close(fd[0]);
            //Queremos leer el output del cmd, así que duplicamos stdout en write end
            if(dup2(fd[1], STDOUT_FILENO) < 0)
                exit(-1);
            close(fd[1]);
        }
        if (type == 'w')
        {
            close(fd[1]);
            //Queremos escribir en el input del cmd, así que duplicamos stdin en read end
             if(dup2(fd[0], STDIN_FILENO) < 0)
                exit(-1);
            close(fd[0]);
        }
        execvp(file, argv);
        exit(-1);
    }
    //cerramos lo que no se necesita
    //devolvemos el extremo que toca
    if (type == 'r')
    {
        close (fd[1]);
        return (fd[0]);
    }
    else
    {
        close(fd[0]);
        return (fd[1]);
    }
}

int main()
{
    printf("Read\n");
    char *args[] = {"ls", "-l", NULL};
    int fd = ft_popen("ls", args, 'r');

    char buffer[1024];
    ssize_t n;
    while ((n = read(fd, buffer, sizeof(buffer)-1)) > 0)
    {
        buffer[n] = '\0';
        printf("%s", buffer);
    }
	
    close(fd);

    printf("\nWrite\n");

    char *args2[] = {"cat", NULL};
    int fd2 = ft_popen("cat", args2, 'w');

    char *lines[] = {"Hello world\n", "Bye bye world\n"};
    int i = 0;

    while ( i < 2) //me escribe en terminal
    {
        write(fd2, lines[i], strlen(lines[i]));
        i ++;
    }

    close(fd2);
    wait(NULL);

    return (0);
    
}