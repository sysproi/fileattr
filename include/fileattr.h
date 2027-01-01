#ifndef SYSPROI_FILEATTR_H
#define SYSPROI_FILEATTR_H

typedef struct fileattr {
	char* filename;
} fileattr_t;

bool fileattr_get(fileattr_t* output, char* filename) {
	output->filename = filename;
	return true;
}

#endif
