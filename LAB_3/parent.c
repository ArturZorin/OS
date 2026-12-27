#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SHARED_BUF_SIZE 4096
#define NAME_BUF_LEN 128

typedef struct {
    DWORD size;
    BOOL  done;
    char  buf[SHARED_BUF_SIZE];
} Shared;

void print_data(HANDLE out, const char* data) {
    DWORD written;
    WriteFile(out, data, lstrlenA(data), &written, NULL);
}

void exit_with_error(HANDLE err, const char* msg) {
    print_data(err, msg);
    ExitProcess(1);
}

int main() {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE err = GetStdHandle(STD_ERROR_HANDLE);

    print_data(out, "Print filename: ");
    char filename[256];
    DWORD readed;
    ReadFile(in, filename, sizeof(filename) - 1, &readed, NULL);

    for (DWORD i = 1; i < readed; i++) {
        if (filename[i] == '\r' || filename[i] == '\n') {
            filename[i] = '\0';
            break;
        }
    }

    HANDLE file = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        exit_with_error(err, "Error opening file! Exiting...\n");
    }

    DWORD pid = GetCurrentProcessId();
    char shm_name[NAME_BUF_LEN];
    char sem_parent_name[NAME_BUF_LEN];
    char sem_child_name[NAME_BUF_LEN];

    snprintf(shm_name, sizeof(shm_name), "shm_%lu", (unsigned long)pid);
    snprintf(sem_parent_name, sizeof(sem_parent_name), "sem_parent_%lu", (unsigned long)pid);
    snprintf(sem_child_name, sizeof(sem_child_name), "sem_child_%lu", (unsigned long)pid);

    HANDLE hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)sizeof(Shared), shm_name);

    Shared* sh = (Shared*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared));

    HANDLE sem_parent = CreateSemaphoreA(NULL, 1, 1, sem_parent_name);
    HANDLE sem_child  = CreateSemaphoreA(NULL, 0, 1, sem_child_name);
    if (sem_parent == NULL || sem_child == NULL) {
        if (sem_parent) {
            CloseHandle(sem_parent);
        } 

        if (sem_child) {
            CloseHandle(sem_child);
        } 
        
        UnmapViewOfFile(sh);
        CloseHandle(hMap);
        CloseHandle(file);
        exit_with_error(err, "Error creating semaphores! Exiting...\n");
    }

    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    char command[NAME_BUF_LEN * 4];
    snprintf(command, sizeof(command), "child.exe \"%s\" \"%s\" \"%s\"", shm_name, sem_parent_name, sem_child_name);

    if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        exit_with_error(err, "Error creating child process (child.exe). Exiting...\n");
    }

    CloseHandle(pi.hThread);
   
    char part[SHARED_BUF_SIZE - 1];
    DWORD bytes_read = 0;

    while (ReadFile(file, part, sizeof(part), &bytes_read, NULL) && bytes_read > 0) {
        WaitForSingleObject(sem_parent, INFINITE);

        memcpy(sh->buf, part, bytes_read);
        sh->buf[bytes_read] = '\0';
        sh->size = bytes_read;
        sh->done = FALSE;

        ReleaseSemaphore(sem_child, 1, NULL);

        WaitForSingleObject(sem_parent, INFINITE);
        DWORD written;
        WriteFile(out, sh->buf, sh->size, &written, NULL);
        ReleaseSemaphore(sem_parent, 1, NULL);
    }

    WaitForSingleObject(sem_parent, INFINITE);
    sh->done = TRUE;
    sh->size = 0;
    sh->buf[0] = '\0';
    ReleaseSemaphore(sem_child, 1, NULL);

    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(sem_child);
    CloseHandle(sem_parent);
    UnmapViewOfFile(sh);
    CloseHandle(hMap);
    CloseHandle(file);

    return 0;
}