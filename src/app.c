#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <stddef.h>

#define VERSION "0.1"
#define COPYRIGHT "Copyright (c) 2026 SysProI"
#define LICENSE "MIT"
#define LICENSE_DESC "The Massachusetts Institute of Technology License"

#define STR_(x) #x
#define STR(x) STR_(x)

int version = 0, verbose = 0, machine = 0;

static struct option long_options[] = {
	{"version", no_argument, NULL, 'v'},
	{"machine", no_argument, NULL, 'm'},
	{0, 0, 0, 0}
};

void fatal(const char* msg) {
	fprintf(stderr, "\033[31mfatal: %s\033[0m", msg);
}

void hint(const char* msg) {
	if (msg == NULL) hint("run 'fileattr --help' for usage\n");
	else fprintf(stderr, "\033[33mhint: %s\033[0m", msg);
}

void fatal_exit(const char* msg) {
	fatal(msg);
	hint(NULL);
	exit(1);
}

int main(int argc, char** argv) {
	int opt;
	int longindex = -1;
	while ((opt = getopt_long(argc, argv, "vm", long_options, &longindex)) != -1)
		switch (opt) {
			case 'v': version = 1; break;
			case 'm': machine = 1; break;
			case '?':
				fatal_exit("unknown option\n");

			case 0: break;
			case ':': break;
			default: abort();
		}

	if (version) {
		if (machine) {
			printf(VERSION ";" TARGET_TRIPLE ";" LICENSE ";;");
		} else {
			printf(
				"SysProI Fileattr " VERSION "\n"
				"Built for " TARGET_TRIPLE "\n"
				COPYRIGHT "\n"
				"License " LICENSE ": " LICENSE_DESC "\n"
				"This is free software: "
					"you are free to change and redistribute it.\n"
			);
		}
		return 0;
	}

	if (optind >= argc)
		fatal_exit("missing <filename>\n");

	const char* filename = argv[optind];
	puts(filename);
	
	return 0;
}
