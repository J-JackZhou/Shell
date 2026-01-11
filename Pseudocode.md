**Deliverable 1** 
- Pseudo file
- Basic Shell - ask user for input in loops
---------------
**Pseudo Code**  

start program  
- main()  
  - while(true)
    - display shell prompt
    - read input from the user
      - if empty continue (reprompt)
    - use the parse() from helper to tokenize each of the input
        - store each parsed arg into an array
        - if it's not valid prompt the user continue
    - command = arg[0] (first input aka the command)
    - if/else if: 
      - command == 
        - help: call **help()**, 
          - help() - print the command with description
        - pwd: call **pwd()**
          - using getcwd() and print the directory
        - cd: call **cd(arg[1.....n])**
          - uses chdir()
        - exit: call **exit()** 
          - free the memory and end the program
      - Else --> command is not valid/listed and let user know command is unknown
--------------
      
      



**Notes:**
- getcwd
  - retrieve absolute pathname of the current directory and stored in the buffer provided
  - #include <unistd.h> 
  - char *
  - getcwd(char *buf, size_t size);
- chdir - basically cd 
  - syntax: int chdir(const char *path);
  - https://www.geeksforgeeks.org/linux-unix/chdir-in-c-language-with-examples/
