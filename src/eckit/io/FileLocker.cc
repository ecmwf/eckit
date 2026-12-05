// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <fcntl.h>

#include "eckit/eckit.h"
#include "eckit/exception/Exceptions.h"
#include "eckit/io/FileLocker.h"

#include <unistd.h>

namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

FileLocker::FileLocker(int fd, bool ofd) : fd_(fd), ofd_(ofd), locked_(false) {}

FileLocker::~FileLocker() {}

void FileLocker::lockExclusive(off_t off, off_t len) {
    ASSERT(!locked_);
    ASSERT(lockRange(off, len, ofd_ ? F_OFD_SETLKW : F_SETLKW, F_WRLCK));
    locked_ = true;
}

void FileLocker::lockShared(off_t off, off_t len) {
    ASSERT(!locked_);
    ASSERT(lockRange(off, len, ofd_ ? F_OFD_SETLKW : F_SETLKW, F_RDLCK));
    locked_ = true;
}

bool FileLocker::tryLockExclusive(off_t off, off_t len) {
    ASSERT(!locked_);
    return (locked_ = lockRange(off, len, ofd_ ? F_OFD_SETLK : F_SETLK, F_WRLCK));
}

bool FileLocker::tryLockShared(off_t off, off_t len) {
    ASSERT(!locked_);
    return (locked_ = lockRange(off, len, ofd_ ? F_OFD_SETLK : F_SETLK, F_RDLCK));
}

void FileLocker::unlock(off_t off, off_t len) {
    ASSERT(locked_);
    lockRange(off, len, ofd_ ? F_OFD_SETLK : F_SETLK, F_UNLCK);
    locked_ = false;
}

bool FileLocker::lockRange(off_t start, off_t len, int cmd, int type) {
    struct flock lock;

    lock.l_type   = type;
    lock.l_whence = SEEK_SET;
    lock.l_start  = start;
    lock.l_len    = len;
    lock.l_pid    = 0;

    while (::fcntl(fd_, cmd, &lock) < 0) {
        int err = errno;
        if (err == EACCES || err == EAGAIN || err == EWOULDBLOCK) {
            return false;
        }
        if (err != EINTR) {
            throw FailedSystemCall("fcntl", Here());
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit
