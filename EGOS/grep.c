#include "app.h"
#include <string.h>

int main(int argc,char **argv) {
    if (argc!=3) {
        INFO("usage: grep [PATTERN] [FILE]");
        return -1;
    }

    char *pattern=argv[1];
    char *filename=argv[2];

    int file_ino=dir_lookup(workdir_ino,filename);
    if (file_ino<0) {
        INFO("grep: file %s not found",filename);
        return -1;
    }

    char buf[BLOCK_SIZE];
    char line[BLOCK_SIZE];
    int len=0;
    int offset=0;
    int flag=0; 

    while (1) 
    {
        int r=file_read(file_ino,offset,buf);
        if (r<0) 
            break;
        for (int i=0;i<BLOCK_SIZE; i++) 
        {
            if (buf[i]=='\n'||buf[i]=='\0')
            {
                line[len]='\0';
                if (strstr(line,pattern)!=0) 
                    printf("%s\n",line);
                len=0;
                if (buf[i]=='\0') //AI usage to debug TEDRR:
                {
                    flag=1;
                    break;
                }
            } 
            else 
            {
                if (len<(BLOCK_SIZE)-1) 
                    line[len++]=buf[i];
            }
        }
        if (flag==1) 
            break;
        offset++;
    }
    return 0;
}