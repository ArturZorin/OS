#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SHARED_BUF_SIZE 4096

typedef struct {
    DWORD size;
    BOOL  done;
    char  buf[SHARED_BUF_SIZE];
} Shared;

void print_int(HANDLE out, int num) {
    if (num == 0) {
        DWORD bytes_written;
        WriteFile(out, "0\n", 2, &bytes_written, NULL);
        return;
    }

    char buffer[16];
    int i = 15;
    buffer[i] = '\n';
    int sign = 1;
    unsigned int u;

    if (num < 0) {
        sign = -1;
        u = (unsigned int)(-(long long)num);
    } else {
        u = (unsigned int)num;
    }

    while (u > 0) {
        buffer[--i] = (char)('0' + (u % 10));
        u = u / 10;
    }

    if (sign == -1) {
        buffer[--i] = '-';
    }

    DWORD bytes_written;
    WriteFile(out, buffer + i, 16 - i, &bytes_written, NULL);
}

int main(int argc, char** argv) {
    if (argc < 4) {
        return 1;
    }


    const char* shm_name        = argv[1];
    const char* sem_parent_name = argv[2];
    const char* sem_child_name  = argv[3];

    HANDLE hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, shm_name);
    if (hMap == NULL) {
        return 1;
    }

    Shared* sh = (Shared*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared));
    if (sh == NULL) {
        CloseHandle(hMap);
        return 1;
    }

    HANDLE sem_parent = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, sem_parent_name);
    HANDLE sem_child  = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, sem_child_name);
    if (sem_parent == NULL || sem_child == NULL) {
        if (sem_parent) CloseHandle(sem_parent);
        if (sem_child) CloseHandle(sem_child);
        UnmapViewOfFile(sh);
        CloseHandle(hMap);
        return 1;
    }

        char out_buf[SHARED_BUF_SIZE];

    while (1) {
        WaitForSingleObject(sem_child, INFINITE);

        if (sh->done) {
            break;
        }

        int sum = 0;
        int current_num = 0;
        int sign = 1;
        int in_number = 0;
        int has_numbers = 0;
        DWORD out_pos = 0; 

        for (DWORD i = 0; i < sh->size; i++) {
            char c = sh->buf[i];

            if (c == '-') {
                sign = -1;
                in_number = 1;
            } else if (c >= '0' && c <= '9') {
                in_number = 1;
                has_numbers = 1;
                current_num = current_num * 10 + (c - '0');
            } else {
                sum += sign * current_num;
                current_num = 0;
                in_number = 0;
                sign = 1;
            }

            if (c == '\n' && has_numbers) {
                int w = snprintf(out_buf + out_pos, sizeof(out_buf) - out_pos, "%d\n", sum);
                if (w > 0) {
                    out_pos += (DWORD)w;
                }

                sum = 0;
                has_numbers = 0;    
            }
        }

        if (in_number) {
            sum += sign * current_num;
        }

         if (has_numbers) {
            int w = snprintf(out_buf + out_pos, sizeof(out_buf) - out_pos, "%d\n", sum);
            if (w > 0) out_pos += (DWORD)w;
        }

        memcpy(sh->buf, out_buf, out_pos);
        sh->size = out_pos;

        ReleaseSemaphore(sem_parent, 1, NULL);
    }


    UnmapViewOfFile(sh);
    CloseHandle(hMap);
    CloseHandle(sem_child);
    CloseHandle(sem_parent);

    return 0;
}