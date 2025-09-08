#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/riscv.h"
#include "kernel/param.h" 

#define PGSIZE 4096
#define TEST_SIZE PGSIZE   
#define MESSAGE "Hello daddy" 
int DISABLE_UNMAP = 0;  

void print_proc_size(char *label) {
  printf("%s: Process size = %d bytes\n", label, (uint64)sbrk(0));
}

int main(int argc, char *argv[]) {
  // Parse command-line argument
  if (argc > 1) {
    DISABLE_UNMAP = atoi(argv[1]);
  }

  int parent_pid = getpid();
  char *shared_data = malloc(TEST_SIZE);
  if (!shared_data) {
    printf("malloc failed\n");
    exit(1);
  }

  print_proc_size("Parent before fork");

  int pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    // Child
    print_proc_size("Child before mapping");

    uint64 shared_addr = map_shared_pages(parent_pid, getpid(), shared_data, TEST_SIZE);
    if (shared_addr == (uint64)-1 || shared_addr == 0) {
      printf("map_shared_pages failed\n");
      exit(1);
    }

    print_proc_size("Child after mapping");

    strcpy((char *)shared_addr,  MESSAGE);

    if (!DISABLE_UNMAP) {
      if (unmap_shared_pages((void *)shared_addr, TEST_SIZE) != 0) {
        printf("unmap_shared_pages failed\n");
        exit(1);
      }
      printf("Child unmapped shared memory\n");
      print_proc_size("Child after unmapping");
    } else {
      printf("Child did not unmap shared memory (DISABLE_UNMAP = 1)\n");
    }

    void *extra = malloc(40 * PGSIZE);
    if (!extra) {
      printf("Child malloc failed\n");
      exit(1);
    }

    print_proc_size("Child after extra malloc");

    exit(0);

  } else {
    // Parent
    wait(0);

    char buf[20] = {0};
    memcpy(buf, shared_data, strlen(MESSAGE) + 1);

    printf("Parent reads shared message: %s\n", buf);

    print_proc_size("Parent after child exit");
    exit(0);
  }
}

