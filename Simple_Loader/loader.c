#include "loader.h"

Elf32_Ehdr *ehdr;
Elf32_Phdr *phdr;
int fd;
void *virtual_mem=NULL;
size_t virtual_size=0;
/*
 * release memory and other cleanups
 */
void loader_cleanup() {
    if(virtual_mem)
    {
      munmap(virtual_mem,virtual_size); //AI Usage: took minimal help from the Ai to understand the cleanup of mmap() function and the functionality of munmap() function
      virtual_mem=NULL;
      virtual_size=0;
    }
    free(ehdr);
    free(phdr);
    close(fd);
  
}
/*
 * Load and run the ELF executable file
 */
void load_and_run_elf(char** exe) {
  fd = open(exe[1], O_RDONLY);
  
  if(fd<0) //Error Handling 
  {
    perror("File open Error");
    exit(1);
  }
  ehdr=(Elf32_Ehdr*)malloc(sizeof(Elf32_Ehdr)); //Allocating memory to ELF header
  if(ehdr==NULL) //Error Handling 
  {
    fprintf(stderr,"malloc failed\n");
    exit(1);
  }
  ssize_t read_eh=read(fd,ehdr,sizeof(Elf32_Ehdr)); //Contents of ELF Header are read now
  if(read_eh!=sizeof(Elf32_Ehdr))
  {
    fprintf(stderr,"failed to read ELF Header"); //Error Handling
    exit(1);
  }
  phdr=(Elf32_Phdr*)malloc(sizeof(Elf32_Phdr)*ehdr->e_phnum); //Allocating memory for all program headers 
  int p1=lseek(fd,ehdr->e_phoff,SEEK_SET); 
  if(p1==-1) //Error Handling 02
  {
    perror("lseek error in program header");
    exit(1);
  }
  if(phdr==NULL) //Error Handling 03
  {
    fprintf(stderr,"malloc failed\n");
    exit(1);
  }
  ssize_t read_ph=read(fd,phdr,sizeof(Elf32_Phdr)*ehdr->e_phnum); //Reading the contents of Program Header
  if(read_ph!=sizeof(Elf32_Phdr)*ehdr->e_phnum) //Error Handling
  {
    fprintf(stderr,"failed to read Program Header");
    exit(1);
  }
  for(int i=0;i<ehdr->e_phnum;i++)
  {
    if(phdr[i].p_type==PT_LOAD)
    {
        Elf32_Addr start=phdr[i].p_vaddr;
        Elf32_Addr end=phdr[i].p_vaddr+phdr[i].p_memsz;
        //3. Allocate memory of the size "p_memsz" using mmap function and then copy the segment content
        virtual_mem=mmap(NULL,phdr[i].p_memsz,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_ANONYMOUS|MAP_PRIVATE,0,0); //Using the given mmap function
        if(virtual_mem==MAP_FAILED) //Error Handling 
        {
          perror("mmap");
          loader_cleanup();
          exit(1);
        }
        virtual_size=phdr[i].p_memsz;
        int p2=lseek(fd,phdr[i].p_offset,SEEK_SET);
        if(p2==-1) //Error Handling 
        {
          perror("lseek error in segments");
          exit(1);
        }
        ssize_t read_seg=read(fd,virtual_mem,phdr[i].p_filesz); //reading the segment content
        if(read_seg!=(ssize_t)phdr[i].p_filesz) //Error Handling 06
        {
          fprintf(stderr, "failed to read segment %d\n", i);
          loader_cleanup();
          exit(1);
        }

        if(ehdr->e_entry>=start&&ehdr->e_entry<end)
        {
          // 4. Navigate to the entrypoint address into the segment loaded in the memory in above step
          Elf32_Addr entry=ehdr->e_entry-start;
          // 5. Typecast the address to that of function pointer matching "_start" method in fib.c.
          typedef int(*entry_fn)(); //AI Usage: Took help from Ai tool to create the function pointer and its functionality and its final implementation
          entry_fn _start=(entry_fn)((char*)virtual_mem+entry);
          // 6. Call the "_start" method and print the value returned from the "_start"
          int val=_start();
          printf("User _start returned value: %d\n",val);
          break;
        }
    }
  } 
}

int main(int argc, char** argv) 
{
  if(argc != 2) {
    printf("Usage: %s <ELF Executable> \n",argv[0]);
    exit(1);
  }
  // 1. carry out necessary checks on the input ELF file
  // 2. passing it to the loader for carrying out the loading/execution
  load_and_run_elf(argv);
  // 3. invoke the cleanup routine inside the loader  
  loader_cleanup();
  return 0;
}