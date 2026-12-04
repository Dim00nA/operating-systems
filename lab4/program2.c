#include <dlfcn.h>
#include <stdlib.h>
#include "library.h"
#include "io.h"

static void *library;
static sin_integral_func *sin_integral_impl;
static gcd_func *gcd_impl;

static int load_library(int number) {
    const char *paths[] = {"./lib1.so", "./lib2.so"};
    library = dlopen(paths[number], RTLD_NOW | RTLD_LOCAL);

    if (library == NULL) {
        print_text("Cannot load library\n");
        return 0;
    }

    sin_integral_impl = dlsym(library, "sin_integral");
    gcd_impl = dlsym(library, "gcd");

    if (sin_integral_impl == NULL || gcd_impl == NULL) {
        print_text("Cannot find library functions\n");
        dlclose(library);
        return 0;
    }

    print_text("Library ");
    print_int(number + 1);
    print_text("\n");
    return 1;
}

int main(void) {
    int current = 0;
    char line[256];

    if (!load_library(current)) {
        return 1;
    }

    print_text("0 - switch library\n1 a b e - integral\n2 a b - GCD\nCtrl+D - exit\n");

    while (read_line(line, sizeof(line))) {
        char *position;
        int command = strtol(line, &position, 10);
        if (position == line) {
            continue;
        }

        if (command == 0) {
            dlclose(library);
            current = 1 - current;
            if (!load_library(current)) {
                return 1;
            }
        } else if (command == 1) {
            float a = strtof(position, &position);
            float b = strtof(position, &position);
            float e = strtof(position, &position);

            if (a > b || e <= 0) {
                print_text("Required: a <= b, e > 0\n");
                continue;
            }

            print_text("Integral: ");
            print_float(sin_integral_impl(a, b, e));
            print_text("\n");
        } else if (command == 2) {
            int a = strtol(position, &position, 10);
            int b = strtol(position, &position, 10);

            if (a <= 0 || b <= 0) {
                print_text("Required: a > 0, b > 0\n");
                continue;
            }

            print_text("GCD: ");
            print_int(gcd_impl(a, b));
            print_text("\n");
        } else {
            print_text("Unknown command\n");
        }
    }

    dlclose(library);
    return 0;
}
