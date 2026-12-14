#define  _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <assert.h>

#include "lib.h"
#include "hw4.h"


int main(int argc, char * argv[])
{
    printf("cs361sh> ");
    fflush(stdout);

    // make copies of file descriptors just in case
    int orig_in = dup(0);
    int orig_out = dup(1);
    int orig_err = dup(2);

    char line[BSIZE+1];

    size_t amt;
    while((amt = read_line(STDIN_FILENO, line, BSIZE)) > 0)  {

        line[amt] = '\0';
        run_cmd(line);

        printf("cs361sh> ");
        fflush(stdout);
   }

    printf("\n");
    fflush(stdout);
    fflush(stderr);
    return 0;
}


void wc(void)
{
    char buff[BSIZE+1];
    size_t amt;
    int byteCount = 0, lineCount = 0, wordCount = 0;
    int inWord = 0;

    while((amt = read(STDIN_FILENO, buff, BSIZE)) > 0){
        byteCount += amt;
        for (size_t i = 0; i < amt; i++) {
            char c = buff[i];
            if (c == '\n') {
                lineCount++;
                if (buff[i+1] != '\n'){
                    wordCount++;
                }
            }

            if (c == ' ') {
                if (!inWord) {
                    wordCount++;
                    inWord = 1;
                }
            } else {
                inWord = 0;
            }
        }
    }
    print_result(byteCount, lineCount, wordCount);
}


void execute(char * input)
{
    char * sep = NULL;
    int original_stdout = -1;


    if((sep=strstr(input, "2>"))) {
        *sep = 0;
        char * fileout = sep + 2;

        // TODO: stderr redirect
    }

    if((sep=strstr(input,">"))) {
        *sep = 0;
        char *fileout = sep + 1;

        while (*fileout == ' ') fileout++;

        char *end = fileout + strlen(fileout) - 1;
        while (end > fileout && (*end == ' ' || *end == '\n' || *end == '\t')) {
            *end = '\0';
            end--;
        }

        int fd_out = open(fileout, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd_out < 0) {
            perror("Failed to open file for stdout redirection");
            dup2(original_stdout, STDOUT_FILENO);
            close(original_stdout);
            return;
        }
        original_stdout = dup(STDOUT_FILENO);
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }

    if((sep=strstr(input,"<"))) {
        *sep = 0;
        char * filein = sep + 1;

        // TODO: stdin redirect
    }

    char* argv[100];
    char* copy = input;
    char* filter = strtok(copy, "\n");
    char* res = strtok(filter, " ");

    char* filename = res;
    argv[0] = res;
    res = strtok(NULL, " ");

    int i = 1;
    while(res != NULL) {
        argv[i] = res;
        res = strtok(NULL, " ");
        i++;
    }
    argv[i] = NULL;
        
    pid_t cpid = fork();
    if(cpid > 0){
        int status;
        waitpid(cpid, &status, 0);
        
        if(WEXITSTATUS(status) != 0){
            fprintf(stderr, "cs361sh: command not found: %s\n", filename);
            fflush(stderr);
            return;
        }

        if (original_stdout != -1) {
            dup2(original_stdout, STDOUT_FILENO);
            close(original_stdout);
        }
        
    }
    else if(cpid == 0){
        char * cmd = strtok(input," \n");
        if (cmd == NULL){
            exit(0);
        }
            
        if (strcmp(cmd, "wc") == 0) {
            wc();
            exit(0);
        }

        if(strchr(filename, '/') == NULL){
            char* path_env = getenv("PATH");
            char* path = strtok(path_env, ":");
            char pathname[BSIZE];

            while(path != NULL){
                snprintf(pathname, sizeof(pathname), "%s/%s", path, filename);
                execv(pathname, argv); 
                path = strtok(NULL, ":");
            }
            exit(1);
        }
        else{
            execv(filename, argv);
            exit(1);
        }
    }
}

void run_cmd(char * line)
{
    char *sep = 0;

    if((sep=strstr(line,";"))) {
        *sep = 0;
        char *head = line;
        char *tail = sep + 1;
        
        sequence(head, tail);
    }
    else if((sep=strstr(line,"|"))) {
        *sep = 0;

        // TODO: pipeline
    }
    else {
        execute(line);
    }
}


void pipeline(char * head, char * tail)
{
    assert(0);
}


void sequence(char * head, char * tail)
{
    execute(head);
    run_cmd(tail);
}
