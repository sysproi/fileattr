#ifndef SYSPROI_FILEATTR_H
#define SYSPROI_FILEATTR_H

#include <sys/stat.h>
#include <unistd.h>
#include <mntent.h>
#include <stdio.h>
#include <string.h>
#include <sys/sysmacros.h>
#include <pwd.h>
#include <sys/types.h>
#include <grp.h>
#include <time.h>

typedef unsigned fa_mode_t;
typedef unsigned fa_devi_t;
typedef struct fileattr_dev_structure {
	fa_devi_t majordev;
	fa_devi_t minordev;
} fa_dev_t;
typedef unsigned fa_inode_t;
typedef unsigned fa_nlink_t;
typedef unsigned fa_uid_t;
typedef unsigned fa_gid_t;
typedef unsigned long long fa_off_t;
typedef unsigned fa_blksize_t;
typedef unsigned fa_blkcnt_t;

typedef struct fileattr_structure {
	char* filename;
	fa_mode_t mode;
	fa_dev_t  device;
	fa_inode_t inode;
	fa_nlink_t nlink;
	fa_uid_t uid;
	fa_gid_t gid;
	fa_dev_t rdev;
	fa_off_t size;
	fa_blksize_t blksize;
	fa_blkcnt_t blks;
	struct timespec atime;
	struct timespec mtime;
	struct timespec ctime;
} fileattr_t;

bool fileattr_get(fileattr_t* out, char* filename) {
	out->filename = filename;

	struct stat st;
	if (lstat(filename, &st) == -1)
		return false;

	dev_t dev = st.st_dev;
	out->device.majordev = major(dev);
	out->device.minordev = minor(dev);

	if (S_ISBLK(st.st_mode) || S_ISCHR(st.st_mode)) {
		dev_t rdev = st.st_rdev;
		out->rdev.majordev = major(rdev);
		out->rdev.minordev = minor(rdev);
	} else {
		out->rdev.majordev = 0;
		out->rdev.minordev = 0;
	}

	out->mode = st.st_mode;
	out->inode = st.st_ino;
	out->nlink = st.st_nlink;
	out->uid = st.st_uid;
	out->gid = st.st_gid;
	out->size = st.st_size;
	out->blksize = st.st_blksize;
	out->blks = st.st_blocks;
	out->atime = st.st_atim;
	out->mtime = st.st_mtim;
	out->ctime = st.st_ctim;
	
	return true;
}

void fileattr_mode_readable(char buf[11], fa_mode_t m) {
	if (S_ISREG(m)) buf[0] = '-';
	else if (S_ISDIR(m)) buf[0] = 'd';
	else if (S_ISLNK(m)) buf[0] = 'l';
	else if (S_ISCHR(m)) buf[0] = 'c';
	else if (S_ISBLK(m)) buf[0] = 'b';
	else if (S_ISFIFO(m)) buf[0] = 'p';
	else if (S_ISSOCK(m)) buf[0] = 's';
	else buf[0] = '?';

	buf[1] = (m & S_IRUSR) ? 'r' : '-';
	buf[2] = (m & S_IWUSR) ? 'w' : '-';
	buf[3] = (m & S_IXUSR)
		? ((m & S_ISUID) ? 's' : 'x')
		: ((m & S_ISUID) ? 'S' : '-');

	buf[4] = (m & S_IRGRP) ? 'r' : '-';
	buf[5] = (m & S_IWGRP) ? 'w' : '-';
	buf[6] = (m & S_IXGRP)
		? ((m & S_ISGID) ? 's' : 'x')
		: ((m & S_ISGID) ? 'S' : '-');

	buf[7] = (m & S_IROTH) ? 'r' : '-';
	buf[8] = (m & S_IWOTH) ? 'w' : '-';
	buf[9] = (m & S_IXOTH)
		? ((m & S_ISVTX) ? 't' : 'x')
		: ((m & S_ISVTX) ? 'T' : '-');

	buf[10] = '\0';
}

// Need free
void fileattr_device_readable(char** out, fa_dev_t dev) {
	FILE* fp = fopen("/etc/mtab", "r");
	if (!fp) fp = fopen("/proc/mounts", "r");
	if (!fp) goto not_found;

	unsigned maj = dev.majordev,
		min = dev.minordev;
	struct mntent* me;
	bool found = false;
	while ((me = getmntent(fp)) != NULL) {
		struct stat st;
		if (!stat(me->mnt_dir, &st)
			&& major(st.st_dev) == maj && minor(st.st_dev) == min)
		{
			char* buf = malloc(64);
			snprintf(buf, 64, "%s on %s (%u:%u)",
				me->mnt_fsname, me->mnt_dir, maj, min);
			*out = buf;
			found = true;
			break;
		}
	}
	if (!found) {
	not_found:
		char* buf = malloc(64);
		snprintf(buf, 64, "??? on ??? (%u:%u)", dev.majordev, dev.minordev);
		*out = buf;
	}
	
	fclose(fp);
}

// Need free
void fileattr_uid_readable(char** out, fa_uid_t uid) {
	struct passwd* pw = getpwuid(uid);
	if (pw == NULL) {
		char* buf = malloc(16);
		snprintf(buf, 16, "%u", uid);
		*out = buf;
	} else *out = strdup(pw->pw_name);
}

// Need free
void fileattr_gid_readable(char** out, fa_gid_t gid) {
	struct group* gr = getgrgid(gid);
	if (gr == NULL) {
		char* buf = malloc(16);
		snprintf(buf, 16, "%u", gid);
		*out = buf;
	} else *out = strdup(gr->gr_name);
}

// Need free
void fileattr_size_readable(char** out, fa_off_t size) {
	static const char* units[] = {
		"B", "KB", "MB", "GB", "TB", "PB", "EB"
	};
	const int num_units = sizeof(units) / sizeof(units[0]);

	if (size < 1024ULL) {
		char buf[16];
		snprintf(buf, 16, "%llu%s", size, units[0]);
		*out = strdup(buf);
		return;
	}

	double value = (double)size;
	int idx = 0;
	while (value >= 1024.0 && idx < num_units - 1) {
		value /= 1024.0;
		++idx;
	}

	char buf[16];
	if (value >= 100)
		snprintf(buf, 16, "%.0f%s", value, units[idx]);
	else snprintf(buf, 16, "%.1f%s", value, units[idx]);

	*out = strdup(buf);
}

// Need free
void fileattr_timespec_readable(char** out, struct timespec ts) {
	struct tm tm;
	time_t sec = ts.tv_sec;

	localtime_r(&sec, &tm);
	char buf[64];
	strftime(buf, 64, "%Y-%m-%d %H:%M:%S.", &tm);

	char nsbuf[16];
	snprintf(nsbuf, 16, "%09ld", ts.tv_nsec);
	strncat(buf, nsbuf, 64 - 1);

	*out = strdup(buf);
}

#endif
