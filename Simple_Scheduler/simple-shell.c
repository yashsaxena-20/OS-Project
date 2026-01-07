#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>

#define MAX 100

typedef struct {
    char message[MAX];
    int ready;
} Shared;

int NCPU;
int TSLICE;
char *submit="submit";
char *ex ="exit";

Shared *setup(int *shm_fd) //Shared Memory Setup
{
    *shm_fd=shm_open("/simple_shm",O_CREAT|O_RDWR, 0666);
    ftruncate(*shm_fd,sizeof(Shared));
    Shared *shm_ptr=mmap(NULL,sizeof(Shared),PROT_READ|PROT_WRITE,MAP_SHARED,*shm_fd,0);
    shm_ptr->ready=0;
    return (shm_ptr);
}

void close_shared(Shared *shm_ptr,int shm_fd) //Shared Memory Cleanup
{
    munmap(shm_ptr,sizeof(Shared));
    close(shm_fd);
    shm_unlink("/simple_shm");
}

void communicate(Shared *shm_ptr, const char*msg)
{
    while(shm_ptr->ready==1)
        usleep(10000); // 10ms sleep to avoid busy waiting
    
    strncpy(shm_ptr->message,msg,MAX-1); //Saving message in shared memory
    shm_ptr->message[MAX-1]='\0';
    shm_ptr->ready=1;
    
    while(shm_ptr->ready==1)
        usleep(10000);
}

void execute(char*path,Shared* shm_ptr)
{
    pid_t pid=fork();
    if(pid==0)
    {
        raise(SIGSTOP);
        execlp(path,path,NULL); //child running the process 
        perror("execlp failed");
        exit(1);
    }
    else if(pid>0)
    {
        int status;
        waitpid(pid,&status,WUNTRACED);
        if(WIFSTOPPED(status))
        {
            char msg[MAX];
            snprintf(msg,sizeof(msg),"SUBMIT %d %s",pid,path);
            communicate(shm_ptr, msg); //parent executing 
            printf("Submitted job: %s (PID=%d)\n",path,pid);
        }
        else
        {
            printf("Failed to stop child process\n");
        }
    }
    else
    {
        perror("fork failed");
    }
}

int main(int argc, char*argv[])
{
    if(argc!=3)
    {
        fprintf(stderr, "Usage: %s <NCPU> <TSLICE>\n", argv[0]);
        exit(1);
    }
    
    NCPU=atoi(argv[1]);
    TSLICE=atoi(argv[2]);
    int fd;
    Shared *ptr=setup(&fd);
    pid_t pid=fork();
    if(pid==0)
    {
        //child runnning the process
        char ncpu[10];
        char tslice[10];
        sprintf(ncpu,"%d",NCPU);
        sprintf(tslice,"%d",TSLICE);
        execlp("./simple-scheduler","simple-scheduler",ncpu,tslice,NULL);
        perror("Failed to start scheduler");
        exit(1);
    }
    else if(pid>0)
    {
        //parent: shell
        printf("SimpleShell started (Scheduler PID=%d)\n", pid);
        printf("NCPU=%d, TSLICE=%dms\n", NCPU, TSLICE);
        
        usleep(100000); // 100ms
        char cmd[MAX];
        while(1)
        {
            printf("simple-shell> ");
            fflush(stdout);
            if(fgets(cmd,sizeof(cmd),stdin)==NULL)
                break;
            cmd[strcspn(cmd,"\n")]='\0';
            // Skip empty commands
            if(strlen(cmd)==0)
                continue;
            if(strncmp(cmd,submit,strlen(submit))==0)
            {
                char *prog=cmd+strlen(submit);
                while(*prog==' '||*prog=='\t') 
                    prog++;
                if(strlen(prog)>0)
                    execute(prog,ptr);
                else
                    printf("Usage: submit <program>\n");
            }
            else if(strncmp(cmd,ex,strlen(ex))==0)
            {
                communicate(ptr,"SHUTDOWN");
                printf("Waiting for scheduler (PID=%d)...\n",pid);
                waitpid(pid,NULL,0);
                break;
            }
            else
            {
                printf("Unknown command: %s\n",cmd);
                printf("Available commands: submit <program>, exit\n");
            }
        }
        close_shared(ptr,fd); //close shared memory
        printf("Exiting Shell\n");
    }
    else
    {
        perror("fork failed");
        close_shared(ptr,fd);
        exit(1);
    }
    return 0;
}
