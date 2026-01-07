#include "loader.h"
#include <signal.h>
#include <ucontext.h>

#define SIZE 4096

Elf32_Ehdr *ehdr; //ELF header
Elf32_Phdr *phdr; //Program Header

int fd;
int faults=0;
int allocated=0;
int fragmentation=0;

void loader_cleanup()
{
    if(fd>=0)
        close(fd);
    if(ehdr)
    {
        free(ehdr);
        ehdr=NULL;
    }
    if(phdr)
    {
        free(phdr);
        phdr=NULL;
    }
}
void signal_handler(int signum,siginfo_t *info,void *context)
{
    faults++; //page_faults increase as segv received
    void *addr=info->si_addr;
    uintptr_t address=(uintptr_t)addr;
    printf("\nPage fault at address: %p\n",addr);

    Elf32_Phdr *target=NULL;
    for(int i=0;i<ehdr->e_phnum;i++)
    {
        Elf32_Phdr *seg=&phdr[i];
        if(seg->p_type!=PT_LOAD)
        {
            continue;
        }
        else     //searching for segments
        {
            uintptr_t start=(uintptr_t)seg->p_vaddr;
            uintptr_t end=seg->p_vaddr+seg->p_memsz;
            if(address>=start && address<end)
            {
                target=seg;          //setting target
                break;
            }
        }

    }
    if(target==NULL)
    {
        printf("No loadable segment found for address %p\n",addr);
        exit(0);
    }
    uintptr_t page_start=(uintptr_t)addr & ~(SIZE-1);    //Aliging the page start
    off_t offset=target->p_offset+(page_start-target->p_vaddr);
    size_t size=SIZE;
    size_t left=target->p_memsz-(page_start-target->p_vaddr);  //bytes left to read

    if(left<SIZE)
    {
        size=left;
        fragmentation+=SIZE-left;    //Fragmentation computation
    }

    void *mapped=mmap((void*)page_start,SIZE,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0); //mapping memory for the address

    if(mapped==MAP_FAILED)
    {
        perror("mmap failed start");
        signal(SIGSEGV,SIG_DFL);
        return;
    }

    if(lseek(fd,offset,SEEK_SET)==-1)   //lseek()
    {
      printf("lseek failed");
      exit(0);
    }

    if(read(fd,mapped,size)==-1)       //read()
    {
      printf("read failed");
      exit(0);
    }

    allocated+=1;                       //page-allocations increase

}

void sigsegv_handler(void)          //AI Usage: Helped in the SegV Signal Handler
{
    struct sigaction sa;
    sa.sa_flags=SA_SIGINFO;
    sa.sa_sigaction=signal_handler;
    sigemptyset(&sa.sa_mask);
    if(sigaction(SIGSEGV,&sa,NULL)<0)
    {
        perror("sigaction failed");
        exit(1);
    }
}

void load_and_run_elf(char **exe)     //Load ELF
{
    fd=open(exe[1],O_RDONLY);         //Open File
    if(fd<0)
    {
        perror("open failed");
        exit(1);
    }
    ehdr=(Elf32_Ehdr*)malloc(sizeof(Elf32_Ehdr));    //ELF Header Memory Allocation
    if(ehdr==NULL)
    {
        perror("malloc failed ehdr");
        exit(1);
    }
    if(read(fd,ehdr,sizeof(Elf32_Ehdr))==-1)
    {
        perror("read failed ehdr");
        exit(1);
    }
    phdr=(Elf32_Phdr *)malloc(sizeof(Elf32_Phdr)*ehdr->e_phnum);    //Program Header Memory Allocation
    if(phdr==NULL)
    {
        perror("malloc failed phdr");
        exit(1);
    }
    if(lseek(fd,ehdr->e_phoff,SEEK_SET)==-1)    //lseek to Program Header
    {
        perror("lseek failed phdr");
        exit(1);
    }
    if(read(fd,phdr,sizeof(Elf32_Phdr)*ehdr->e_phnum)==-1)
    {
        perror("read failed phdr");
        exit(1);
    }

    typedef int (*func)(void);
    func _start=(func)((uintptr_t)ehdr->e_entry); //set the entry point of elf_program

    int result=_start();
    double frag=(double)fragmentation/1024.0;

    printf("\n");                                //Prinitng results
    printf("_start() returned: %d\n",result);
    printf("Total Page Faults: %d\n",faults);
    printf("Total Page Allocations: %d\n",allocated);
    printf("Total Internal Fragmentation in Bytes: %.2f B\n",(double)fragmentation);
    printf("Total Internal Fragmentation in KB: %.2f KB\n",frag);
    printf("\n");
    loader_cleanup();
}

int main(int argc, char** argv)
{
    if(argc<2)
    {
        printf("Usage: %s <elf_executable>\n",argv[0]);
        return 1;
    }
    sigsegv_handler();
    load_and_run_elf(argv);
    return 0;
}

