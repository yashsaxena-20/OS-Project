#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdbool.h>
#include <errno.h>

#define MAX 100

typedef struct{ //Shared Memory 
   char message[MAX];
   int ready;
} Shared;

typedef struct{ //Each process struct
   pid_t pid;
   char name[MAX];
   int submission_slice;
   int completion_slice;
   int slices_ran;   
   int slices_waited;   
   int completed;
   int started;
} Process;

typedef struct{ //Queue Implementation
   Process arr[MAX];
   int front;
   int rear;
   int size;
} Queue;

Shared *setup(int *shm_fd) //Shared Memory Setup
{
   *shm_fd=shm_open("/simple_shm",O_CREAT|O_RDWR,0666);
   if(*shm_fd==-1)
   {
       perror("shm_open");
       exit(1);
   }
   ftruncate(*shm_fd,sizeof(Shared));
   Shared *shm_ptr=mmap(NULL,sizeof(Shared),PROT_READ|PROT_WRITE,MAP_SHARED,*shm_fd,0);
   if(shm_ptr==MAP_FAILED)
   {
       perror("mmap");
       exit(1);
   }
   shm_ptr->ready=0;
   return (shm_ptr); //returning shared pointer 
}

void close_shared(Shared *shm_ptr,int shm_fd) //Shared Memory Cleanup
{
   munmap(shm_ptr,sizeof(Shared));
   close(shm_fd);
   shm_unlink("/simple_shm");
}

//Basic Queue Implementation via Array
void initQueue(Queue*q){ 
   q->front=0;
   q->rear=0;
   q->size=0;
}

void enqueue(Queue*q,Process p){ 
   q->arr[q->rear]=p;
   q->rear=(q->rear+1)%MAX;
   q->size++;
}

bool isEmpty(Queue*q){
   return(q->size==0);
}

Process deque(Queue *q){
   if (isEmpty(q))
       return(Process){0};
   Process p=q->arr[q->front];
   q->front=(q->front+1)%MAX;
   q->size--;
   return p;
}

void increment_wait(Queue *q) { //Increment Wait time
   for(int i=0;i<q->size;i++) {
       int idx=(q->front+i)%MAX;
       q->arr[idx].slices_waited++;
   }
}

void scheduler(Shared *shm_ptr,int n,int t) 
{
   Queue q;
   initQueue(&q);
   Process completed[MAX];
   int completed_count=0;
   int current_slice=0; // Global slice counter
   printf("[Scheduler] Running with NCPU=%d,TSLICE=%dms\n",n,t);
   while(1)
   {
       if(shm_ptr->ready==1)
       {
           if(strncmp(shm_ptr->message,"SHUTDOWN",8)==0) //Checking for SHUTDOWN
           {
               printf("[Scheduler] Received SHUTDOWN.\n");
               shm_ptr->ready=0;
               break;
           }
           else if(strncmp(shm_ptr->message,"SUBMIT",6)==0) //Checking for SUBMIT
           {
               Process p={0};
               sscanf(shm_ptr->message,"SUBMIT %d %s",&p.pid,p.name);
               p.completed=0; //Initializing all parameters of Process
               p.slices_ran=0;
               p.slices_waited=0;
               p.submission_slice=current_slice;
               p.started=0;
               enqueue(&q,p);
               printf("[Scheduler] Queued job: %s (PID=%d) at slice %d\n",p.name,p.pid,current_slice);
           }
           shm_ptr->ready=0;
       }

       if(isEmpty(&q))
       {
           usleep(1000);// 1ms idle check
           continue;
       }

        //Total time controller
       Process running[n];
       int running_count=0;
       for(int i= 0;i<n&&!isEmpty(&q);i++)
       {
           Process p=deque(&q);
           if(kill(p.pid,0)==0) //Check if process still exists
           {
               running[running_count++]=p;
           }
           else
           {
               p.completed=1; //Changing exited process paramters
               p.completion_slice=current_slice;
               completed[completed_count++]=p;
               printf("[Scheduler] Job %s (PID=%d) no longer exists\n",p.name,p.pid);
           }
       }
      increment_wait(&q);
      for(int i=0;i<running_count;i++) //Start all selected processes for this slice
       {
           Process *p=&running[i];
           if(kill(p->pid,SIGCONT)==-1)
           {
               perror("kill SIGCONT");
               p->completed=1; 
               p->completion_slice=current_slice;
               completed[completed_count++]=*p;
               running[i].completed=1;// Mark for cleanup
           }
           else
           {
               p->started=1;
           }
       }
       usleep(t*1000); // Let them all run for the time slice

       for(int i=0;i<running_count;i++)
       {
           Process *p=&running[i];
           if(p->completed) continue;// Already marked as dead
           if(!p->completed) p->slices_ran++;
           kill(p->pid,SIGSTOP); // Stop the process
           int status;
           pid_t result=waitpid(p->pid,&status,WNOHANG); // Check if process finished
           if(result==p->pid || (kill(p->pid,0)==-1 && errno==ESRCH))
           {
               // Process finished
               p->completed=1;
               p->completion_slice=current_slice;
               completed[completed_count++]=*p;
               printf("[Scheduler] Job %s (PID=%d) completed after %d slices\n",p->name,p->pid,p->slices_ran);
           }
           else
           {
               enqueue(&q,*p);
           }
        }
        current_slice++;      
    }
 
   printf("[Scheduler] Clean up\n"); //Doing Scheduler Cleanup
   while(!isEmpty(&q))
   {
       Process p=deque(&q); //All process removal
       printf("[Scheduler] Waiting for %s (PID=%d)\n",p.name,p.pid);
       kill(p.pid,SIGCONT);
       int status;
       waitpid(p.pid,&status,0);
       p.completed=1;
       p.completion_slice=current_slice;
       completed[completed_count++]=p;
   }

   printf("\nScheduler Summary\n"); //Final summary
   printf("Program      PID  Slices Ran Turnaround-Units Wait-Units\n");

   for (int i=0;i<completed_count;i++) {
       int turnaround_time=(completed[i].completion_slice-completed[i].submission_slice);
       int wait_time=completed[i].slices_waited;
       printf("%s %d        %d         %d        %d\n",completed[i].name,completed[i].pid,completed[i].slices_ran,turnaround_time,wait_time);
   }
   printf("[Scheduler] Total slices: %d\n",current_slice);
   printf("[Scheduler] Exiting gracefully.\n");
}

int main(int argc,char *argv[]) {
   if (argc != 3) {
       fprintf(stderr,"Usage: %s <NCPU> <TSLICE>\n",argv[0]);
       exit(1);
   }
   int N=atoi(argv[1]); //Input from Terminal
   int T=atoi(argv[2]);
   int fd;
   Shared *ptr=setup(&fd); //Shared Memory Creation
   scheduler(ptr,N,T);
   close_shared(ptr,fd); //Shared Memory Cleanup
   return 0;
}

