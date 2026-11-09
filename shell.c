#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <wait.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#define BSIZE 20

/***********************************************************************
 * This starter shell implements a simple shell that implements:
 * 
 * (1) An internal EXIT command that exits the shell.
 * (2) Executes a external program without any command line arguments
 * 
 ***********************************************************************/

void sigintHandler(int sig){
    write(STDOUT_FILENO, "\n", 1);
}

void set_handler(){
    struct sigaction current;
    sigemptyset(&current.sa_mask);
    current.sa_flags = 0;
    current.sa_handler = sigintHandler;
    sigaction(SIGINT, &current, NULL);
}

 int main(int argc, char *argv[]){
    char buffer[BSIZE];
    pid_t child;
    int status;
    char *args[BSIZE/2+1];
    char *token;
    int i;
    set_handler();

    while(1){
        printf("shell> ");
        fgets(buffer,BSIZE-1,stdin);
        buffer[(strlen(buffer)-1)]='\0';  //Remove NewLine
        i = 0;
        token = strtok(buffer, " \t");

        while(token != NULL){
            args[i] = token;
            i++;
            token = strtok(NULL, " \t");
        }
        args[i] = NULL;

        if(args[0] == NULL){
            continue;
        }

        //** Internal Command **
        if(strcmp(args[0],"exit")==0){
            printf("Leaving shell\n");
            break;
        }

        if(strcmp(args[0],"cd")==0){
            if(args[1] != NULL){
                chdir(args[1]);
            }
            continue;
        }

        //** External Command **
        child = fork();
        if(child==0){
            //*** Child Process ***
            signal(SIGINT, SIG_DFL);
            execvp(args[0],args);
            exit(0);
        }else{
            //*** Parent Process **
            waitpid(-1,&status,0);
        }

    }
    return 0;
}