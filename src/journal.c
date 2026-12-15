// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * t2-ccci-fsd: diagnostics, journal and CRC-32.
 *
 * Copyright (c) 2026 serlk <22211586+Serlk@users.noreply.github.com>
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "fsd.h"

#define JOURNAL_LIMIT (1024 * 1024)

void fsd_log(struct fsd *fsd, int debug, const char *fmt, ...)
{
	va_list ap;

	if (debug && !fsd->verbose)
		return;
	va_start(ap, fmt);
	fputs("t2-ccci-fsd: ", stderr);
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	va_end(ap);
}

int fsd_journal_open(struct fsd *fsd)
{
	fsd->journal_fd = openat(fsd->root_fd, "journal.log",
				 O_WRONLY | O_APPEND | O_CREAT | O_NOFOLLOW |
				 O_CLOEXEC | O_NOCTTY, 0600);
	if (fsd->journal_fd < 0)
		return -errno;
	return 0;
}

static int journal_prepare(struct fsd *fsd, size_t len)
{
	struct stat st;

	if (fsd->journal_fd < 0 && fsd_journal_open(fsd))
		return -1;
	if (fstat(fsd->journal_fd, &st) < 0)
		return -1;
	if (st.st_size <= JOURNAL_LIMIT - (off_t)len)
		return 0;

	/* Older versions may have left an oversized journal. */
	if (st.st_size > JOURNAL_LIMIT && ftruncate(fsd->journal_fd, JOURNAL_LIMIT))
		return -1;
	if (renameat(fsd->root_fd, "journal.log", fsd->root_fd, "journal.log.1"))
		return -1;
	close(fsd->journal_fd);
	return fsd_journal_open(fsd);
}

/* one line per event; written with a single write() so lines never mix */
void fsd_journal(struct fsd *fsd, const char *fmt, ...)
{
	char line[1024];
	struct timespec ts;
	struct tm tm;
	va_list ap;
	size_t n;
	ssize_t written;
	int r;

	clock_gettime(CLOCK_REALTIME, &ts);
	gmtime_r(&ts.tv_sec, &tm);
	n = strftime(line, sizeof(line), "%Y-%m-%dT%H:%M:%S", &tm);
	r = snprintf(line + n, sizeof(line) - n, ".%03ldZ ",
		     ts.tv_nsec / 1000000);
	if (r > 0)
		n += r;
	va_start(ap, fmt);
	r = vsnprintf(line + n, sizeof(line) - n - 1, fmt, ap);
	va_end(ap);
	if (r < 0)
		r = 0;
	n += (size_t)r < sizeof(line) - n - 1 ? (size_t)r : sizeof(line) - n - 2;
	line[n++] = '\n';

	if (fsd->verbose)
		fwrite(line, 1, n, stderr);
	if (journal_prepare(fsd, n)) {
		fsd_log(fsd, 0, "journal preparation failed: %s", strerror(errno));
		return;
	}
	written = write(fsd->journal_fd, line, n);
	if (written < 0)
		fsd_log(fsd, 0, "journal write failed: %s", strerror(errno));
	else if ((size_t)written != n)
		fsd_log(fsd, 0, "journal write incomplete: %zd/%zu bytes", written, n);
}

/* CRC-32 (IEEE 802.3, reflected 0xEDB88320), as zlib's crc32() */
uint32_t fsd_crc32(uint32_t crc, const void *buf, size_t len)
{
	static uint32_t table[256];
	const uint8_t *p = buf;
	size_t i;

	if (!table[1]) {
		for (uint32_t n = 0; n < 256; n++) {
			uint32_t c = n;

			for (int k = 0; k < 8; k++)
				c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			table[n] = c;
		}
	}
	crc = ~crc;
	for (i = 0; i < len; i++)
		crc = table[(crc ^ p[i]) & 0xff] ^ (crc >> 8);
	return ~crc;
}
