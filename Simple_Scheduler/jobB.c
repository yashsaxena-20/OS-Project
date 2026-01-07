#include <unistd.h>
#include <stdio.h>
int main()
{
printf("Job B start\n");
for(int i=1;i<=5;i++)
{
printf("Job B running slice %d\n",i);
usleep(400000);
}
printf("Job B end\n");
return 0;
}


