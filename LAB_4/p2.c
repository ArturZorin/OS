#include <stdio.h>
#include <windows.h>

typedef float (*sin_integral_fn)(float, float, float);
typedef float (*area_fn)(float, float);


static int load_lib(int impl_idx, HMODULE *out_lib, sin_integral_fn *out_sin, area_fn *out_area) {
    const char *dll_name;

    if (impl_idx == 1) {
        dll_name = "lib1.dll";
    } else {
        dll_name = "lib2.dll";
    }

    HMODULE curr_lib = LoadLibraryA(dll_name);
    if (curr_lib == NULL) {
        printf("Failed to load library:  %s\n", dll_name);
        return 0;
    }

    sin_integral_fn sin_fn = (sin_integral_fn)GetProcAddress(curr_lib, "sin_integral");
    area_fn area_fn_ptr = (area_fn)GetProcAddress(curr_lib, "area");
    if (sin_fn == NULL || area_fn_ptr == NULL) {
        printf("Failed load(%s(\n)", dll_name);
        FreeLibrary(curr_lib);
        return 0;
    }

    if (*out_lib != NULL) {
        FreeLibrary(*out_lib);
    }

    *out_lib = curr_lib;
    *out_sin = sin_fn;
    *out_area = area_fn_ptr;
    return 1;
}


int main(void) {
    int current_lib_num = 1;
    HMODULE curr_lib = NULL;
    sin_integral_fn sin_integral = NULL;
    area_fn area = NULL;

    if (!load_lib(current_lib_num, &curr_lib, &sin_integral, &area)) {
        return 1;
    }

        int cmd;
    while (scanf("%d", &cmd) == 1) {
        
        if (cmd == 0) {
            int next_lib;
            if (current_lib_num == 1) {
                next_lib = 2;
            } else {
                next_lib = 1;
            }
            
            if (load_lib(next_lib, &curr_lib, &sin_integral, &area)) {
                current_lib_num = next_lib;
                printf("Switched to lib%d.dll\n", current_lib_num);
            }
        } else if (cmd == 1) {
            float a, b, e;
            if (scanf("%f %f %f", &a, &b, &e) == 3) {
                printf("%f\n", sin_integral(a, b, e));
            }
        } else if (cmd == 2) {
            float a, b;
            if (scanf("%f %f", &a, &b) == 2) {
                printf("%f\n", area(a, b));
            }
        }
    }

    if (curr_lib != NULL) {
        FreeLibrary(curr_lib);
    }
    return 0;
}

