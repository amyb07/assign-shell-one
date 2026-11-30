#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>

#define BSIZE 200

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

void inputRedir(char *filename){
    int fd; 

    fd = open(filename, O_RDONLY);
    if(fd == -1){
        perror("Open input");
        exit(1);
    }
    dup2(fd, STDIN_FILENO);
    close(fd);
}

void outputRedir(char *filename){
    int fd;
    fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd == -1){
        perror("Open output");
        exit(1);
    }
    dup2(fd, STDOUT_FILENO);
    close(fd);
}

void cmdPipeline(char *cmds[], int cmdCount){
    pid_t children[10];
    int pipes[9][2];
    char *args[10][BSIZE/2+1];
    char *inputFiles[10];
    char *outputFiles[10];
    int argCount;
    char *token;
    char *saveArgs;
    int i;
    int j;
    int status;
    
    //Sep args & refir files
    for(i = 0; i < cmdCount; i++){
        inputFiles[i] = NULL;
        outputFiles[i] = NULL;
        argCount = 0;
        token = strtok_r(cmds[i], " \t", &saveArgs);
        while(token != NULL && argCount < BSIZE/2){
            if(strcmp(token, "<") == 0){
                token = strtok_r(NULL, " \t", &saveArgs);
                
                if(token != NULL){
                    inputFiles[i] = token;
                }
            }
            else if(strcmp(token, ">") == 0){
                token = strtok_r(NULL, " \t", &saveArgs);
                
                if(token != NULL){
                    outputFiles[i] = token;
                }
            }
            else{
                args[i][argCount] = token;
                argCount++;
            }
            token = strtok_r(NULL, " \t", &saveArgs);
        }
        args[i][argCount] = NULL;
        if(args[i][0] == NULL){
            fprintf(stderr, "Invalid");
            return;
        }
    }

    //Pipes
    for(i = 0; i < cmdCount-1 ; i++){
        if(pipe(pipes[i]) == -1){
            perror("Pipe");
            return;
        }
    }

    //Child process
    for(i = 0; i < cmdCount ; i++){
        children[i] = fork();
        if(children[i] == 0){
            signal(SIGINT, SIG_DFL);

            if(i > 0){
                dup2(pipes[i-1][0], STDIN_FILENO);
            }

            if(i < cmdCount-1){
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            for(j = 0; j < cmdCount-1; j++){
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            if(inputFiles[i] != NULL){
                inputRedir(inputFiles[i]);
            }

            if(outputFiles[i] != NULL){
                outputRedir(outputFiles[i]);
            }
            execvp(args[i][0], args[i]);
            perror("Execvp");
            exit(1);
        }
        else if(children[i] == -1){
            perror("Fork");
            
            for(j = 0; j < cmdCount-1; j++){
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            for(j = 0; j < i; j++){
                waitpid(children[j], &status, 0);
            }
            return;
        }
    }

    for(i = 0; i < cmdCount -1; i++){
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    for(i = 0; i < cmdCount; i++){
        waitpid(children[i], &status, 0);
    }
}

int main(int argc, char *argv[]){
    char buffer[BSIZE];
    char *token;

    char *cmds[10];
    int cmdCount;
    char *savePipe;
    char checkBuffer[BSIZE];
    set_handler();

    while(1){
        printf("shell> ");
        fflush(stdout);
        if(fgets(buffer,BSIZE,stdin) == NULL){
            break;
        }
        buffer[strcspn(buffer, "\n")] = '\0';
        cmdCount = 0;
        token = strtok_r(buffer, "|", &savePipe);

        while(token != NULL && cmdCount < 10){
            cmds[cmdCount] = token;
            cmdCount++;
            token = strtok_r(NULL, "|", &savePipe);
        }

        if(cmdCount == 0){
            continue;
        }

        strcpy(checkBuffer, cmds[0]);
        token = strtok(checkBuffer, " \t");
        if(token == NULL){
            continue;
        }
        //** Internal Command **
        if(cmdCount == 1 && strcmp(token,"exit")==0){
            printf("Leaving shell\n");
            break;
        }

        if(cmdCount == 1 && strcmp(token,"cd")==0){
            token = strtok(NULL, " \t");
            if(token != NULL){
                if(chdir(token) == -1){
                    perror("cd");
                }
            }
            continue;
        }

        cmdPipeline(cmds, cmdCount);

    }
    return 0;
}