// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "eckit/io/FileLock.h"

#include <fcntl.h>
#include <unistd.h>

#include "eckit/exception/Exceptions.h"
#include "eckit/log/Log.h"
#include "eckit/os/AutoUmask.h"

namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

static int openLock(const PathName& lockFile) {
    AutoUmask mask(0);
    int fd = 0;
    lockFile.dirName().mkdir(0777);
    SYSCALL2(fd = ::open(lockFile.asString().c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0777), lockFile);
    return fd;
}


FileLock::FileLock(const PathName& lockFile, bool unlink_at_destruction, bool ofd) :
    lockFile_(lockFile), unlink_(unlink_at_destruction), ofd_(ofd), fd_(-1) {}


FileLock::~FileLock() {
    if (fd_ != -1) {
        ::close(fd_);
    }
    if (unlink_ && fd_ != -1) {
        try {
            lockFile_.unlink(false);
        }
        catch (const FailedSystemCall& e) {
            Log::warning() << "Failed to unlink lock file " << lockFile_ << " -- " << e.what() << std::endl;
        }
    }
}


FileLocker& FileLock::locker() {
    if (!locker_) {
        fd_ = openLock(lockFile_);
        locker_.emplace(fd_, ofd_);
    }
    return *locker_;
}

void FileLock::lock(off_t offset, off_t length) {
    offset_ = offset;
    length_ = length;
    locker().lockExclusive(offset_, length_);
}

void FileLock::lock_shared(off_t offset, off_t length) {
    offset_ = offset;
    length_ = length;
    locker().lockShared(offset_, length_);
}

bool FileLock::try_lock(off_t offset, off_t length) {
    offset_ = offset;
    length_ = length;
    return locker().tryLockExclusive(offset_, length_);
}

bool FileLock::try_lock_shared(off_t offset, off_t length) {
    offset_ = offset;
    length_ = length;
    return locker().tryLockShared(offset_, length_);
}

void FileLock::unlock() {
    ASSERT(locker_);  // nothing was ever locked
    locker_->unlock(offset_, length_);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit
