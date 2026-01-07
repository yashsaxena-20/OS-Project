#include "app.h"
#include <string.h>

int main(int argc,char **argv) {
    if (argc != 2) {
        INFO("usage: wcl [FILE]");
        return -1;
    }
    char *filename=argv[1];
    int file_ino=dir_lookup(workdir_ino,filename);
    if (file_ino<0) {
        INFO("wcl: file %s not found",filename);
        return -1;
    }
    char buf[BLOCK_SIZE];
    int offset=0;
    int flag=0;
    int line_count=1;
    while (1)
    {
        int r=file_read(file_ino,offset,buf);
        if (r<=0)
            break;
        if (buf[0]=='\0')
            break;
        for (int i=0;i<BLOCK_SIZE;i++)
        {
            if (buf[i]== '\0') //AI usage to debug TEDRR
            {
                flag=1;
                break;
            }
            if (buf[i]=='\n')
                line_count++;
        }
        if (flag== 1)
            break;
        offset++;
    }
    printf("%d\n",line_count);
    return 0;
}
