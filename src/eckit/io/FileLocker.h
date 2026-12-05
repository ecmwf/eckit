// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @author Baudouin Raoult
/// @date Feb 2002

#ifndef eckit_FileLocker_h
#define eckit_FileLocker_h

#include "sys/types.h"  // for off_t

#include "eckit/eckit.h"

namespace eckit {

//----------------------------------------------------------------------------------------------------------------------

class FileLocker {
public:

    FileLocker(int fd, bool ofd = false);
    ~FileLocker();

    FileLocker(const FileLocker&)            = delete;
    FileLocker& operator=(const FileLocker&) = delete;

    void lockShared(off_t off = 0, off_t len = 0);
    void lockExclusive(off_t off = 0, off_t len = 0);

    bool tryLockShared(off_t off = 0, off_t len = 0);
    bool tryLockExclusive(off_t off = 0, off_t len = 0);

    void unlock(off_t off = 0, off_t len = 0);

private:

    int fd_;
    bool ofd_;
    bool locked_;

    bool lockRange(off_t, off_t, int cmd, int type);
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit

#endif
