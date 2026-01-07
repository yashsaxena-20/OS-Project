#include <unistd.h>
#include <stdio.h>
int main()
{
int p=0;
printf("Job A start\n");
for(int i=1;i<=3;i++)
{
p++;
}
printf("Job A end\n");
return 0;
}

