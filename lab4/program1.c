#include <stdlib.h>
#include "library.h"
#include "io.h"

int main(void) {
    char line[256];

    print_text("Library 1\n1 a b e - integral\n2 a b - GCD\nCtrl+D - exit\n");

    while (read_line(line, sizeof(line))) {
        char *position;
        int command = strtol(line, &position, 10);
        if (position == line) {
            continue;
        }

        if (command == 1) {
            float a = strtof(position, &position);
            float b = strtof(position, &position);
            float e = strtof(position, &position);

            if (a > b || e <= 0) {
                print_text("Required: a <= b, e > 0\n");
                continue;
            }

            print_text("Integral: ");
            print_float(sin_integral(a, b, e));
            print_text("\n");
        } else if (command == 2) {
            int a = strtol(position, &position, 10);
            int b = strtol(position, &position, 10);

            if (a <= 0 || b <= 0) {
                print_text("Required: a > 0, b > 0\n");
                continue;
            }

            print_text("GCD: ");
            print_int(gcd(a, b));
            print_text("\n");
        } else {
            print_text("Unknown command\n");
        }
    }

    return 0;
}
