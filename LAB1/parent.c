#include <windows.h>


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

    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};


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

    HANDLE file = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        exit_with_error(err, "Error opening file! Exiting...\n");
    }

    HANDLE pipe_read, pipe_write;

    if (!CreatePipe(&pipe_read, &pipe_write, &sa, 0)) {
        exit_with_error(err, "Error create pipe! Exiting...\n");
    }

    if (!SetHandleInformation(pipe_read, HANDLE_FLAG_INHERIT, 0)) {
        exit_with_error(err, "SetHandleInformation for pipe(read) failed! Exiting...\n");
    }

    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = file;
    si.hStdOutput = pipe_write;
    si.hStdError = err;

    char* command = "child.exe";

    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        exit_with_error(err, "Error creating child process (child.exe). Exiting...\n");
    }

    CloseHandle(pi.hThread);
    CloseHandle(file);
    CloseHandle(pipe_write);

    char buffer[256];
    DWORD bytes_readed;
    while (ReadFile(pipe_read, buffer, sizeof(buffer), &bytes_readed, NULL) && bytes_readed > 0) {
        DWORD bytes_written;
        WriteFile(out, buffer, bytes_readed, &bytes_written, NULL);   
    }

    return 0;
}