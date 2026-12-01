#include <windows.h>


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

int main () {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);

    int sum = 0;
    int current_num = 0;
    int sign = 1;
    int in_number = 0;
    int has_numbers = 0;

    char buffer[256];
    DWORD bytes_readed;

    while (ReadFile(in, buffer, sizeof(buffer), &bytes_readed, NULL) && bytes_readed > 0) {
        for (DWORD i = 0; i < bytes_readed; i++) {
            char c = buffer[i];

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
                print_int(out, sum);
                sum = 0;
                has_numbers = 0;    
            }
        }
    }

    if (in_number) {
        sum += sign * current_num;
    }

    if (has_numbers) {
        print_int(out, sum);
    }

    return 0;
}