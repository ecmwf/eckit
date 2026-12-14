// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#pragma once

#include <string>
#include <vector>

#include "eckit/cache/MemoryUsage.h"
#include "eckit/cache/Roots.h"
#include "eckit/system/Library.h"


namespace eckit {
class JSON;
class PathName;
}  // namespace eckit

namespace eckit::cache {
class MemoryCaches;
}


namespace eckit {


class LibEcKitGeo final : public system::Library {
public:

    static LibEcKitGeo& instance();

    static std::vector<PathName> shareArea();
    static std::vector<PathName> shareGrid();
    static std::vector<PathName> shareProjection();

    static PathName cacheGrid();

    // -- Caching
    //
    // Expensive results (k-d trees, crops, grid coordinates) are cached in-process and in cache files, set by resources

    /**
     * If cache files are written (eckit-geo-caching;$ECKIT_GEO_CACHING, default from CMake feature GEO_CACHING);
     * otherwise cache files are only found, in any of the cache paths, and misses are computed in-process (searches in
     * memory, crops, grid coordinates) or fail (downloads)
     */
    static bool caching();

    /**
     * Cache directories, under "eckit/geo" of the cache paths (eckit-geo-cache-path;$ECKIT_GEO_CACHE_PATH,
     * "path1:path2:...", see eckit::cache::Roots) then of eckit's (see LibEcKitCache::cachePath), read once: searched
     * in order, written to the first writable (if caching; a read-only path is of a provisioned cache)
     */
    static const cache::Roots& cacheRoots();

    /// Cache paths of a kind (a subdirectory, e.g. downloads), not writable if throwing on a cache miss
    static cache::Roots cacheRoots(const std::string& kind);

    /// Cache paths of a kind of input files (downloads, or what is extracted from them): not caching, files are found
    /// in the cache paths, but written to a temporary directory of the process (removed at exit), never to the cache
    static cache::Roots cacheRootsOfInputs(const std::string& kind);

    /// Cache paths existing (searched) and writable (none if not caching), as they are when called
    static std::vector<PathName> cacheReadablePaths();
    static std::vector<PathName> cacheWritablePaths();

    /// Cache path for writing, the first writable (throws if none)
    static std::string cacheDir();

    /**
     * If a missing cache file is an error rather than computed or downloaded (searches, crops, downloads, not grid
     * coordinates), for provisioned caches (eckit-geo-cache-throw-on-miss;$ECKIT_GEO_CACHE_THROW_ON_MISS, default
     * LibEcKitCache::throwOnMiss)
     */
    static bool cacheThrowOnMiss();

    /// k-d tree loader (eckit-geo-search-loader;$ECKIT_GEO_SEARCH_LOADER, default mapped-file)
    static std::string searchCacheLoader();

    /// k-d tree fast build, if not in the search spec (eckit-geo-search-fast-build;$ECKIT_GEO_SEARCH_FAST_BUILD,
    /// default true)
    static bool searchFastBuild();

    /// Threads of many-point searches, if OpenMP (eckit-geo-search-num-threads;$ECKIT_GEO_SEARCH_NUM_THREADS, default
    /// 1; 0 as OpenMP), otherwise 1
    static size_t searchNumThreads();

    /**
     * If shared memory uses huge pages (where reserved), and if its size is rounded up to the huge page size
     * (eckit-geo-shared-memory-[round-]hugepages, default false)
     */
    static bool sharedMemoryHugePages();
    static bool sharedMemoryRoundHugePages();

    /**
     * In-process cache capacities, "process[,shared]" (eckit-geo-cache-{search,crop}-capacity, default from CMake
     * eckit_GEO_CACHE_{SEARCH,CROP}_CAPACITY; see eckit::cache::MemoryCache)
     */
    static cache::MemoryUsage searchCacheCapacity();
    static cache::MemoryUsage cropCacheCapacity();

    /// In-process cache eviction policies (eckit-geo-cache-{search,crop}-policy, default lru; see eckit::cache::Policy)
    static std::string searchCachePolicy();
    static std::string cropCachePolicy();

    /**
     * Release the in-process caches of searches and crops, both or by kind (cache files are kept); those in use stay
     * valid. Values returned by reference (e.g. Gaussian latitudes, grid coordinates) are kept, as grids use them.
     */
    static void purgeCache();
    static void purgeCacheSearch();
    static void purgeCacheCrop();
    static cache::MemoryUsage cacheFootprint();

    /// In-process caches of eckit::geo (see purgeCache and cacheFootprint)
    static cache::MemoryCaches& memoryCaches();

    /**
     * Caching state (JSON, sizes in bytes): memory, in-process (process and shared) footprint, capacity, policy and
     * statistics of searches and crops; disk, its control (caching, throw on miss, paths) and cache files by kind
     */
    static std::string cacheInfo();

    /// As cacheInfo, into a JSON (e.g. a section of the cache report of a library using eckit::geo)
    static void cacheInfo(JSON&);

    /// Remove the cache directory for writing, or its grid.yaml (none: nothing to remove)
    static void removeCacheDir();
    static void removeCacheGrid();

    static std::string url(const std::string& url_path);
    static std::string url(const std::string& url_path, const std::string& url_prefix);

    static bool projdb_is_available();
    static void projdb_set_search_paths(const std::string& db_path, const std::vector<std::string>& search_paths = {});
    static void projdb_reset();

    std::string version() const override;
    std::string gitsha1(unsigned int count) const override;

private:

    LibEcKitGeo();

    [[nodiscard]] const void* addr() const override;
};


}  // namespace eckit
