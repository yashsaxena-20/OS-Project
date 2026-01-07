# Simple_Shell
**Assignment-02: Simple Shell**

**Operating Systems (Section-A)**

Code - Explanation:

typedef struct Command: Created a struct of Command which contains the information about each Command in the shell which are *cmd: the command itself, pid: the process id of that command, start: the start time of the command

int pipe_index(...): This function receives the command space separated stored in words and returns the index of the 1st pipe or -1 if none is found. This function is basically used to check for pipe() command 

void exe(...): This function helps in executing a single command without pipes and records it in the history structure. It executes the command by creating a child process by calling fork() and execvp() function  and waitpid() function for the parent to wait for the child process to end. Proper Error Handling was implemented throughout the function for fork(), execvp() and waitpid()

void launch(...): This function helps in executing a single command with and without pipes. For without pipes we call the exe() function. We create 2 different character arrays to store the either side of the pipe. Therefore we create a pipe and 2 file descriptors one for read and one for write end. Now we fork() for the first command and redirect the stdout to the pipe via dup2 and execute the 1st command. Further on, we fork the second child, redirect the stdin to the pipe via dup2 and close the file unused ends and call the launch()  function recursively to handle multiple pipes. Lastly, close the pip in parent and wait for both children and record the end time of the pipe

int main(): This function reads the commands infinitely to read the command, tokenizes, executes and maintains the history. In the loop, we read the command, remove the trailing new line id and save the command in the history and all related command information like pid and time. Now we split the command about spaces using strtok() and store it in words[] array and initialize the last element as NULL for execvp() and call launch() for execution. Post the command we print all the commands, their pids, start time and duration and Memory cleanup() of history to prevent memory leaks


**Contribution:**
Yash Saxena: Whole assignment was implemented by me

**AI-Usage:**
Used it for the time implementation part of the program and understanding the important function related to it like timediff and ctime;
Used it for the Error Handling part of the program and for proper error reporting;
Used it initially for basic understanding of the assignment.

**Git-Hub Repo:**
https://github.com/yashsaxena-20/Simple_Shell.git





