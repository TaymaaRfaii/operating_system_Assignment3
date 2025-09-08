#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PG_SIZE 4096

uint16 child_id = 0;

static inline uint64 align(uint64 addr) {
    return (addr + 3) & ~3;
}

void utoa(int x, char *s) {
    if (x == 0) {
        s[0] = '0'; s[1] = 0;
        return;
    }
    int i = 0, n = x;
    while (n) { i++; n /= 10; }
    s[i--] = 0;
    while (x) { s[i--] = '0' + (x % 10); x /= 10; }
}

void make_msg(int id, char *msg_buf) {
    char id_buf[8];
    utoa(id, id_buf);

    char *prefix = "Hi There I'm Child Number ";
    int idx = 0;
    for (int i = 0; prefix[i]; i++) msg_buf[idx++] = prefix[i];
    for (int i = 0; id_buf[i]; i++) msg_buf[idx++] = id_buf[i];
    msg_buf[idx] = 0;
}

int child_write(char* buffer) {
    void *va = buffer;

    while ((uint64)va + 4 <= (uint64)buffer + PG_SIZE) {
        char msg[64];
        make_msg(child_id , msg);
        uint32 len = strlen(msg);
        if ((uint64)va + 4 + len > (uint64)buffer + PG_SIZE) break;

        uint32 header = (child_id  << 16) | len;

        if (__sync_val_compare_and_swap((int*)va, 0, header) == 0) {
            va += 4;
            memmove(va, msg, len);
            va += len;
            va = (void*)align((uint64)va);
            sleep(1);
        } else {
            int old = *(int*)va;
            uint16 skip = old & 0xFFFF;
            va += 4 + skip;
            va = (void*)align((uint64)va);
        }
    }

    return 0;
}
int parent_read(int num, char* buffer) {
    int count = 0;
    int address = 0;

    while (address < PG_SIZE - 4) {
        uint32 header;

        // Wait until a non-zero header appears
        while ((header = __sync_val_compare_and_swap((uint32 *)(buffer + address), 0, 0)) == 0) {
            // Optional: sleep a bit to reduce CPU load 
            sleep(1);
        }
        uint16 idx = header >> 16;
        uint16 len = header & 0xFFFF;
        address += 4;

        if (address + len > PG_SIZE)
            break;

        char msg[len + 1];
        memmove(msg, buffer + address, len);
        msg[len] = 0;

        printf("Parent: Read from child %d (len=%d): %s\n", idx, len, msg);
        count++;

        address += len;
        address = align(address);
    }

    for (int i = 0; i < num; i++) {
        wait(0);
    }

    printf("Parent: Read %d messages total\n", count);
    printf("Parent: All children finished\n");
    return 0;
}



int main(int argc, char *argv[]) {
    int num_children = 4;
    if (argc == 2) {
        num_children = atoi(argv[1]);
        if (num_children < 1) {
            printf("error: number of children must be > 0\n");
            return 1;
        }
    }

    char *buffer = malloc(PG_SIZE);
    if (!buffer) {
        printf("error: malloc failed\n");
        return 1;
    }
    memset(buffer, 0, PG_SIZE);
    uint64 buffer_va = (uint64)buffer;
    int parent_pid = getpid();

    for (int cid = 1; cid <= num_children; cid++) {
        int pid = fork();
        if (pid < 0) {
            printf("error: fork failed\n");
            free(buffer);
            return 1;
        }
        if (pid == 0) {
            child_id = cid;
            break;
        }
    }

    if (child_id  > 0) {
        free(buffer);
        uint64 mapped = map_shared_pages(parent_pid, getpid(), (void*)buffer_va, PG_SIZE);
        if (mapped <= 0) {
            printf("error: map_shared_pages failed\n");
            return 1;
        }
        return child_write((char*)mapped);
    }
    else {
        return parent_read(num_children, buffer);
    }
}

