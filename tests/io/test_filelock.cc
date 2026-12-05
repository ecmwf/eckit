// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <sys/wait.h>
#include <unistd.h>

#include "eckit/filesystem/PathName.h"
#include "eckit/filesystem/TmpDir.h"
#include "eckit/io/FileLock.h"
#include "eckit/thread/AutoLock.h"

#include "eckit/testing/Test.h"

namespace eckit::test {

//----------------------------------------------------------------------------------------------------------------------

CASE("test_eckit_io_filelock") {
    const PathName path("test.lock");
    if (path.exists()) {
        path.unlink();
    }

    {
        ASSERT(!path.exists());

        {
            FileLock file(path);
            AutoLock<FileLock> lock(file);

            EXPECT(path.exists());
        }

        EXPECT(path.exists());

        path.unlink(true);
    }

    {
        ASSERT(!path.exists());

        {
            FileLock file(path, true);
            AutoLock<FileLock> lock(file);

            EXPECT(path.exists());
        }

        EXPECT(!path.exists());
    }
}

CASE("test_eckit_io_filelock_is_lazy") {
    TmpDir tmp;
    const PathName dir  = PathName(tmp) / "a" / "b";
    const PathName path = dir / "lock";

    {
        FileLock file(path);

        // Constructing touches nothing
        EXPECT(!(PathName(tmp) / "a").exists());
        EXPECT(!path.exists());

        // The first lock creates the directory and the file
        file.lock();
        EXPECT(dir.exists());
        EXPECT(path.exists());
        file.unlock();

        // and later calls reuse the file
        EXPECT(file.try_lock());
        file.unlock();
        EXPECT(path.exists());
    }

    EXPECT(path.exists());

    path.unlink(true);

    {
        // Unlink at destruction, but nothing was ever locked, so nothing was created and there is nothing to unlink
        FileLock file(path, true);
        EXPECT(!path.exists());
    }

    EXPECT(!path.exists());

    {
        // Each locking call creates the file
        FileLock file(path, true);
        EXPECT(file.try_lock_shared());
        EXPECT(path.exists());
    }

    EXPECT(!path.exists());
}

CASE("test_eckit_io_filelock_unlock_without_lock") {
    TmpDir tmp;
    const PathName path = PathName(tmp) / "lock";

    FileLock file(path);
    EXPECT_THROWS_AS(file.unlock(), AssertionFailed);
    EXPECT(!path.exists());
}

CASE("test_eckit_io_filelock_parent_cannot_be_created") {
    TmpDir tmp;

    // a plain file, so nothing can be created below it
    const PathName plain = PathName(tmp) / "plain";
    plain.touch();

    // Does not throw at construction, throws on locking
    FileLock file(plain / "sub" / "lock");
    EXPECT_THROWS(file.lock());
    EXPECT_THROWS(file.try_lock());
    EXPECT_THROWS(file.try_lock_shared());
}

CASE("test_eckit_io_filelock_ofd_ranges_do_not_block_each_other") {
    TmpDir tmp;
    const PathName path = PathName(tmp) / "lock";

    // In a child with an alarm, so that a regression (the second lock blocking) cannot hang the test
    pid_t pid = ::fork();
    EXPECT(pid >= 0);

    if (pid == 0) {
        ::alarm(10);
        int code = 2;
        try {
            FileLock first(path, false, true);
            FileLock second(path, false, true);
            first.lock(1, 1);
            second.lock(2, 1);
            code = 0;
        }
        catch (...) {
        }
        ::_exit(code);
    }

    int status = 0;
    EXPECT(::waitpid(pid, &status, 0) == pid);
    EXPECT(WIFEXITED(status));
    EXPECT_EQUAL(WEXITSTATUS(status), 0);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::test

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
