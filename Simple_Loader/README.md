**Assignment-01: Simple Loader**

**Operating Systems (Section-A)**

**Code - Explanation:**

**void loader_cleanup( ):** It is a cleanup function to delete the dynamically allocated memory for the ELF Header and Program Header via malloc and closes the ELF File descriptor. 

**void load_and_run_elf(..):** This is the most important function of the program that ensures the entire functioning of the loader.
Opens the ELF File using the open() function 

  1. Allocates dynamic memory for the ELF Header of its size and reads from the file via read( )

  2. Same it does for the Program Header and allocated memory of size (size of ELF times the number of program headers) and then jumps to the program header offset via lseek( ) function and read the contents of the program headers via the read( ) function

  3. Now, we are iterating over all the program header and check for their type and if it matches PT_LOAD

  4. We compute the start address where the first byte of this segment is and the end address of this segment which is the start + phdr[i].memsz (which is the total size in memory)

  5. Allocate virtual memory for the segment via mmap(...) function of size phdr[i].memsz, which is the total size of the segment

  6. Having allocating memory we jump to the 1st line of this segment via the lseek() function and then read its content  for phdr[i].p_filesz

  7. Now we check for the entry point inside this segment and compute its address by ELF header entry address - start address of the segment

  8. So we basically create a typedef for a special function that adds the ELF Header address to the virtual memory offset to get the actual in-memory address of entry function inside our loaded segment

  9. Then the _start() function is called and its return value is stored in result and printed on terminal

**int main(..):** It calls the load_and_run_elf() function by passing the input ELF file and cleans up resources via loader_cleanup()


**Contribution:**
  
  **Yash Saxena:** Did the initial implementation of the logic including the memory allocation and reading contents of the ELF and Program Headers as well as the other functionality of the loader like the allocation of virtual memory and loading the content of segment PT_LOAD
  
  **Ritik:** Did the navigation of the entry function part and the final address of the entry point. Checked the final execution and debugging of the program. Added the error handling part and the final checks of the program. 
We have done the initial research, understanding and the whole assignment collaboratively with an almost a 50-50 contribution and integration

**Git-Hub Repo:**
  
  https://github.com/yashsaxena-20/Simple_Loader.git


