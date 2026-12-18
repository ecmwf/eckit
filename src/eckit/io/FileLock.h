// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @author Baudouin Raoult
/// @author Tiago Quintino
///
/// @date   Oct 2016

#ifndef eckit_io_FileLock_h
#define eckit_io_FileLock_h

#include <optional>

#include "eckit/filesystem/PathName.h"
#include "eckit/io/FileLocker.h"

namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

class FileLock {

public:

    /// Constructor
    /// touches no file or directory: the directory and the lock file are created, and the file is opened, by the first
    /// lock, lock_shared, try_lock or try_lock_shared (which throw if that fails)
    explicit FileLock(const PathName& lockFile, bool unlink_at_destruction = false, bool ofd = false);

    FileLock(const FileLock&)            = delete;
    FileLock& operator=(const FileLock&) = delete;
    FileLock(FileLock&&)                 = delete;
    FileLock& operator=(FileLock&&)      = delete;

    ~FileLock();

    void lock(off_t offset = 0, off_t length = 0);
    void lock_shared(off_t offset = 0, off_t length = 0);

    bool try_lock(off_t offset = 0, off_t length = 0);
    bool try_lock_shared(off_t offset = 0, off_t length = 0);

    void unlock();

private:

    /// Creates the directory and opens the lock file at first use, later calls reuse the open file
    FileLocker& locker();

    const PathName lockFile_;
    const bool unlink_;
    const bool ofd_;
    int fd_;
    std::optional<FileLocker> locker_;

    off_t offset_ = 0;
    off_t length_ = 0;
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit

#endif
