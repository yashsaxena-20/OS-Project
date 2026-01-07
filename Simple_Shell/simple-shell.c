#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <signal.h>

#define MAX 100 //Assumed maximum commands can be 100

typedef struct{ //A struct to store all info about a command
  char* cmd;
  pid_t pid;
  time_t start;
  time_t end;
} Command;

Command history[MAX];
int count=0;

int pipe_index(char*word[],int n) //checks for 1st pipe index in a command
{
    for(int i=0;i<n;i++)
    {
        if(strcmp(word[i],"|")==0)
        return i;
    }
    return -1;
}

void exe(char *words[], int idx)
{
    pid_t pid=fork();
    if(pid==0)
    {
        if (execvp(words[0],words)==-1)
        {
            fprintf(stderr,"command not found: %s\n",words[0]); //command not in execvp
            exit(1);
        }
    }
    else if(pid>0)
    {
        history[idx].pid=pid;
        history[idx].start=time(NULL);
        if(waitpid(pid,NULL,0)==-1)
            perror("waitpid() failed"); //waitpid error reported
        history[idx].end=time(NULL);
    }
    else
    {
        perror("fork failed");
        exit(1);
    }
}

void launch(char *words[],int hisIdx)
{
    int n=0;
    while(words[n]!=NULL)
      n++;
    int idx=pipe_index(words,n);
    if(idx==-1)
    {
        exe(words,hisIdx); //non pipe command
        return;
    }
    //Pipe Handling
    char *first[MAX]; //Read End
    char *rest[MAX]; // Write End
    int i=0;
    for(i=0;i<idx;i++)
        first[i]=words[i];
    first[i]=NULL;
    int k=0;
    for(i=idx+1;words[i]!=NULL;i++)
        rest[k++]=words[i];
    rest[k]=NULL;
    int fd[2];
    if(pipe(fd)==-1)
    {
        perror("pipe() failed");
        exit(1);
    }
    pid_t pid1=fork();
    if(pid1<0)
    {
        perror("fork() failed");
        return;
    }
    if(pid1==0)
    {
        if(dup2(fd[1],STDOUT_FILENO)==-1)
        {
            perror("dup2 failed");
            exit(1);
        }
        close(fd[0]);
        close(fd[1]);
        if(execvp(first[0],first)==-1)
        {
            fprintf(stderr,"command not found: %s\n",first[0]);
            exit(1);
        }
    }
    else
    {
        history[hisIdx].pid=pid1;
        history[hisIdx].start=time(NULL);
    }
    pid_t pid2=fork();
    if(pid2<0)
    {
        perror("fork() failed");
        return;
    }
    if(pid2==0)
    {
        if(dup2(fd[0],STDIN_FILENO)==-1)
        {
            perror("dup2 failed");
            exit(1);
        }
        close(fd[1]);
        close(fd[0]);
        launch(rest,hisIdx);
        exit(0);
    }
    close(fd[0]);
    close(fd[1]);
    if(waitpid(pid1,NULL,0)==-1)
        perror("waitpid() failed");
    if(waitpid(pid2,NULL,0)==-1)
        perror("waitpid() failed");
    if(pid1>0)
      history[hisIdx].end=time(NULL);
}

void terminate() //print the execution summary
{
    for(int j=0;j<count;j++) 
    {
        double duration=difftime(history[j].end,history[j].start); //AI Usage: Took Ai help to implement the time functionality in the program and basic understanding of functions like difftime(), ctime() and all
        char* start_time=ctime(&history[j].start);
        if(start_time!=NULL)
            start_time[strcspn(start_time,"\n")]=0;
        printf("\nCommand %d: %s\n",j+1,history[j].cmd);
        printf("  PID:%d Started:%s Approximate Duration:%.1f seconds\n",history[j].pid,start_time,duration);
    }
    for(int j=0;j<count;j++)
        free(history[j].cmd); //to avoid memory leaks
    exit(0);

}

void sig_handler(int signo)
{
    printf(" [SIGNINT]:\n");
    terminate();
}

int main()
{
    char command[MAX];
    char *words[MAX];
    int i=0;
    signal(SIGINT,sig_handler);
    do
    {
        printf("yash-shell> ");
        if(fgets(command,sizeof(command),stdin)==NULL)
            break;
        else
        {
            command[strcspn(command,"\n")]=0;
            if(strlen(command)==0)
                continue;
            if(strcmp(command,"exit")==0)
                terminate();
            if (strcmp(command, "history") == 0) {
                for (int j=0;j<count;j++)
                    printf("%d: %s\n",(j+1),history[j].cmd);
                continue;
            }
           
            history[count].cmd=strdup(command);
            history[count].pid=-1;
            history[count].start=0;
            history[count].end=0;

            i=0;
            char *token=strtok(command," ");
            while(token!=NULL && i<MAX)
            {
                words[i++]=token;
                token=strtok(NULL," ");
            }
            words[i]=NULL;
            launch(words,count);
            count++;
        }
    }while(1);
    return (0);
}