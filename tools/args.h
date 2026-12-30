#include <stdint.h>
#include <stdbool.h>


typedef struct {
    char *bios_bin_path;
    char *kernel_bin_path;
    char *serial_output_path;

    bool debug;
    bool show_int;
} CommandLineArgs;


CommandLineArgs *parse_args(int argc, char *argv[]);