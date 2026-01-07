#include <iostream>
#include <list>
#include <functional>
#include <stdlib.h>
#include <cstring>
#include <pthread.h>
#include <time.h>

using namespace std;

int user_main(int argc, char **argv);

void demonstration(std::function<void()> && lambda) {
  lambda();
}

//vector.cpp
inline double now_time() //AI Usage: for understanding time implementation
{
  struct timespec time;
  clock_gettime(CLOCK_MONOTONIC, &time);
  return time.tv_sec+time.tv_nsec/1e9;
}
  
typedef struct thread_tag
{
  int low;
  int high;
  function<void(int)> func;
}thread;

void vector_sum(int low,int high,function<void(int)> func) 
{
  for (int i=low;i<high;i++) 
  {
    func(i);
  }
}

void *func1(void *arg) //worker funtion for 1-d parallel_for
{
  thread *t = (thread *)arg;
  vector_sum(t->low,t->high,t->func);
  return (NULL);
}

static void parallel_for(int low,int high,function<void(int)> &&func,int num_threads)
{
  double start,end;
  if(num_threads<=0)
  {
    fprintf(stderr,"Invalid Num_Threads.");
    return;
  }
  start=now_time();
  pthread_t *threads=(pthread_t*)malloc(num_threads*sizeof(pthread_t));
  thread *t=(thread*)malloc(num_threads*sizeof(thread));
  if(!threads || !t)
  {
    fprintf(stderr,"malloc() failed");
    return;
  }
  int range=(high-low+num_threads-1)/num_threads; //partioning
  for (int i=0;i<num_threads-1;i++) 
  {
    t[i].low=i*range; 
    t[i].high=(i+1)*range;
    if(t[i].high>high) 
      t[i].high=high;
    t[i].func=func;
    int rc=pthread_create(&threads[i],NULL,func1,(void *)&t[i]); //creating thread
    if(rc!=0)
    {
      fprintf(stderr,"pthread_create failed");
      break;
    }
  }
  for(int i=(num_threads-1)*range;i<(num_threads)*range;i++) //main thread
    func(i);
  for (int i=0;i<num_threads-1;i++) 
  {
    int pc=pthread_join(threads[i],NULL); //joing the threads
    if(pc!=0)
    {
      fprintf(stderr,"pthread_join failed");
      break;
    }
  }
  end=now_time();
  double time_taken=double(end-start);
  cout<<"Time taken with "<<num_threads<<" threads is : "<<time_taken<<" sec"<<endl; //final summary
  free(threads);
  free(t);
  
}

//matrix.cpp
typedef struct thread_matrix_tag
{
  int low1;
  int low2;
  int high1;
  int high2;
  function<void(int,int)> func;
}thread_matrix;
void matrix_multi(int low1,int low2,int high1,int high2,function<void(int,int)> func) 
{
  for (int i=low1;i<high1;i++) 
  {
    for (int j=low2;j<high2;j++) 
    {
      func(i,j);
    }
  }
}
void *func2(void *arg) //worker for 2d parallel_for
{
  thread_matrix*t=(thread_matrix*)arg;
  matrix_multi(t->low1,t->low2,t->high1,t->high2,t->func);
  return (NULL);
}
static void parallel_for(int low1,int high1,int low2,int high2,function<void(int,int)> func,int num_threads)
{
  double start,end;
  if(num_threads<=0)
  {
    fprintf(stderr,"Invalid Num_Threads.");
    return;
  }
  start=now_time();
  
  pthread_t *threads=(pthread_t*)malloc(num_threads*sizeof(pthread_t));
  thread_matrix *t=(thread_matrix*)malloc(num_threads*sizeof(thread_matrix));
  if(!threads || !t)
  {
    fprintf(stderr,"malloc() failed");
    return;
  }
  int block=(high1-low1+num_threads-1)/num_threads; //partioning
  for (int i=0;i<num_threads-1;i++) 
  {
    t[i].low1=low1+i*block;
    t[i].high1=low1+(i+1)*block;
    if(t[i].high1>high1) 
      t[i].high1=high1;
    t[i].low2=low2;
    t[i].high2=high2;
    t[i].func = func;
    int rc=pthread_create(&threads[i],NULL,func2,(void *)&t[i]); //creating Threads
    if(rc!=0)
    {
      fprintf(stderr,"pthread_create failed");
      break;
    }
  }
   for(int i=low1+(num_threads-1)*block;i<low1+(num_threads)*block;i++)//main thread
    {
    for(int j=low2;j<high2;j++)
    {
      func(i,j);
      }
    }
  for (int i=0;i<num_threads-1;i++) 
  {
    int pc=pthread_join(threads[i],NULL); //joining the threads
    if(pc!=0)
    {
      fprintf(stderr,"pthread_join failed");
      break;
    }
  }
  end=now_time();
  double time_taken=double(end-start);
  cout<<"Time taken with "<<num_threads<<" threads is : "<<time_taken<<" sec"<<endl; //final summary
  free(threads);
  free(t);
}

int main(int argc, char **argv) {  //no change
  /* 
   * Declaration of a sample C++ lambda function
   * that captures variable 'x' by value and 'y'
   * by reference. Global variables are by default
   * captured by reference and are not to be supplied
   * in the capture list. Only local variables must be 
   * explicity captured if they are used inside lambda.
   */
  int x=5,y=1;
  // Declaring a lambda expression that accepts void type parameter
  auto /*name*/ lambda1 = /*capture list*/[/*by value*/ x, /*by reference*/ &y](void) {
    /* Any changes to 'x' will throw compilation error as x is captured by value */
    y = 5;
    std::cout<<"====== Welcome to Assignment-"<<y<<" of the CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  // Executing the lambda function
  demonstration(lambda1); // the value of x is still 5, but the value of y is now 5

  int rc = user_main(argc, argv);
 
  auto /*name*/ lambda2 = [/*nothing captured*/]() {
    std::cout<<"====== Hope you enjoyed CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  demonstration(lambda2);
  return rc;
}

#define main user_main


