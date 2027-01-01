#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <stddef.h>

#include "fileattr.h"
#include <errno.h>

#define VERSION "1.0"
#define COPYRIGHT "Copyright (c) 2026 SysProI"
#define LICENSE "MIT"
#define LICENSE_DESC "The Massachusetts Institute of Technology License"

#define STR_(x) #x
#define STR(x) STR_(x)

int version = 0, machine = 0, help = 0;

static struct option long_options[] = {
	{"version", no_argument, NULL, 'v'},
	{"machine", no_argument, NULL, 'm'},
	{"help",    no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

void fatal(const char* msg) {
	fprintf(stderr, "\033[31mfatal: %s\033[0m", msg);
}

void hint(const char* msg) {
	if (msg == NULL) hint("run 'fileattr --help' for usage\n");
	else fprintf(stderr, "\033[33mhint: %s\033[0m", msg);
}

void fatal_exit(const char* msg, bool hint_) {
	fatal(msg);
	if (hint_) hint(NULL);
	exit(1);
}

int main(int argc, char** argv) {
	int opt;
	int longindex = -1;
	while ((opt = getopt_long(argc, argv, "vmh", long_options, &longindex)) != -1)
		switch (opt) {
			case 'v': version = 1; break;
			case 'm': machine = 1; break;
			case 'h': help = 1; break;
			case '?':
				fatal_exit("unknown option\n", true);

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

	if (help) {
		if (machine)
			fatal_exit("'help' and 'machine' are mutually exclusive\n", true);
		printf(
			"usage: fileattr [-h | --help] [-v | --version] [-m | --machine]\n"
			"       [[--] <filename>]\n"
			"\n"
			"-h, --help: print help message\n"
			"-v, --version: print fileattr version and compile-time metadata\n"
			"-m, --machine: output machined\n"
			"\n"
			"Mutually exclusives:\n"
			"  'help' and 'machine'\n"
			"\n"
			"When use 'help' or 'version' option,\n"
			"filename will be optional or ignored.\n"
			"\n"
			"Option Priority:\n"
			"  1. help\n"
			"  2. version\n");
		return 0;
	}

	if (optind >= argc)
		fatal_exit("missing <filename>\n", true);

	fileattr_t attr = {};
	if (!fileattr_get(&attr, argv[optind]))
		fatal_exit(strerror(errno), false);

	if (machine) {
		printf("%s\x1f%u:%u\x1f%u\x1f%04o\x1f%u\x1f%u\x1f%u\x1f%u:%u\x1f%llu"
			"\x1f%u\x1f%u\x1f%ld.%ld\x1f%ld.%ld\x1f%ld.%ld",
			attr.filename, attr.device.majordev, attr.inode, attr.device.minordev,
			attr.mode, attr.nlink, attr.uid, attr.gid,
			attr.rdev.majordev, attr.rdev.minordev, attr.size, attr.blksize,
			attr.blks, attr.atime.tv_sec, attr.atime.tv_nsec, attr.mtime.tv_sec,
			attr.mtime.tv_nsec, attr.ctime.tv_sec, attr.ctime.tv_nsec);
	} else {
		char mode[11]; fileattr_mode_readable(mode, attr.mode);
		char* device; fileattr_device_readable(&device, attr.device);
		char* uid; fileattr_uid_readable(&uid, attr.uid);
		char* gid; fileattr_gid_readable(&gid, attr.gid);
		char* size; fileattr_size_readable(&size, attr.size);
		char* atime; fileattr_timespec_readable(&atime, attr.atime);
		char* mtime; fileattr_timespec_readable(&mtime, attr.mtime);
		char* ctime; fileattr_timespec_readable(&ctime, attr.ctime);

		if (gid == NULL) gid = uid;
		
		printf(
			"%s: %s %s\n"
			"  device:            %s\n"
			"  inode:             %u\n"
			"  mode:              %s (%04o)\n"
			"  link count:        %u\n"
			"  uid:               %s (%u)\n"
			"  gid:               %s (%u)\n"
			"  rdev:              %u:%u\n"
			"  size:              %s (%llu bytes)\n"
			"  block size:        %u\n"
			"  block count:       %u\n"
			"  access time:       %s\n"
			"  modification time: %s\n"
			"  change time:       %s\n",
			attr.filename, mode, size,
			device, attr.inode, mode, attr.mode,
			attr.nlink, uid, attr.uid, gid,
			attr.gid, attr.rdev.majordev, attr.rdev.minordev, size,
			attr.size, attr.blksize, attr.blks, atime,
			mtime, ctime);
		
		free(device);
		free(uid);
		if (uid != gid)
			free(gid);
		free(size);
		free(atime);
		free(mtime);
		free(ctime);
	}
	
	return 0;
}
