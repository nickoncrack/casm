#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "args.h"


CommandLineArgs *parse_args(int argc, char *argv[]) {
    CommandLineArgs *args = calloc(1, sizeof(CommandLineArgs));

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--bios")) {
            if (args->bios_bin_path) {
                perror("BIOS binary path already set\n");

                free(args);
                return NULL;
            }

            if (++i == argc) {
                perror("Missing required argument: bios_path\n");

                free(args);
                return NULL;
            } 

            args->bios_bin_path = argv[i];
        } else if (!strcmp(argv[i], "--kernel")) {
            if (args->kernel_bin_path) {
                perror("Kernel binary path already set\n");

                free(args);
                return NULL;
            }

            if (++i == argc) {
                perror("Missing required argument: kernel_path\n");

                free(args);
                return NULL;
            }

            args->kernel_bin_path = argv[i];
        } else if (!strcmp(argv[i], "-d") || !strcmp(argv[i], "--debug")) {
            if (args->debug) {
                perror("Debug already set\n");

                free(args);
                return NULL;
            }

            args->debug = true;
        } else if (!strcmp(argv[i], "--show-ints")) {
            if (args->show_int) {
                perror("Interrupt displaying already set\n");
                
                free(args);
                return NULL;
            }

            args->show_int = true;
        } else if (!strcmp(argv[i], "--serial")) {
            if (args->serial_output_path) {
                perror("Serial output path already set.\n");
                
                free(args);
                return NULL;
            }

            args->serial_output_path = argv[i];
        } else {
            perror("Unknown argument\n");
            
            free(args);
            return NULL;
        }
    }

    return args;
}