// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0


#include "eckit/geo/LibEcKitGeo.h"

#include <unistd.h>

#include <algorithm>
#include <regex>
#include <sstream>

#include "eckit/cache/DiskCache.h"
#include "eckit/cache/LibEcKitCache.h"
#include "eckit/cache/MemoryCache.h"
#include "eckit/config/Resource.h"
#include "eckit/eckit.h"
#include "eckit/eckit_version.h"
#include "eckit/exception/Exceptions.h"
#include "eckit/filesystem/PathName.h"
#include "eckit/geo/cache/CropCache.h"
#include "eckit/geo/cache/SearchCache.h"
#include "eckit/geo/eckit_geo_config.h"
#include "eckit/log/JSON.h"
#include "eckit/utils/SafeCasts.h"
#include "eckit/utils/StringTools.h"

#if eckit_HAVE_OMP
#include <omp.h>
#endif

#if eckit_HAVE_PROJ
#include "eckit/geo/projection/PROJ.h"
#endif


namespace eckit {


static std::vector<PathName> paths(const std::string& rsrc, const std::string& rsrc_default,
                                   const std::string& path_in_cache) {
    auto vs = StringTools::split(":", LibResource<std::string, LibEcKitGeo>(rsrc, rsrc_default));
    std::vector<PathName> ps(vs.begin(), vs.end());

    // as cached, if found, in the reverse order of the cache roots: later files replace earlier definitions, so the
    // first root has precedence (as it is searched first)
    const auto& roots = LibEcKitGeo::cacheRoots().paths();
    for (auto root = roots.rbegin(); root != roots.rend(); ++root) {
        ps.emplace_back(*root / path_in_cache);
    }

    return ps;
}


REGISTER_LIBRARY(LibEcKitGeo);


LibEcKitGeo::LibEcKitGeo() : Library("eckit_geo") {}


LibEcKitGeo& LibEcKitGeo::instance() {
    static LibEcKitGeo lib;
    return lib;
}


std::vector<PathName> LibEcKitGeo::shareArea() {
    static const auto ps = paths("eckit-geo-share-area;$ECKIT_GEO_SHARE_AREA", eckit_GEO_SHARE_AREA, "area.yaml");
    return ps;
}


std::vector<PathName> LibEcKitGeo::shareGrid() {
    static const auto ps = paths("eckit-geo-share-grid;$ECKIT_GEO_SHARE_GRID", eckit_GEO_SHARE_GRID, "grid.yaml");
    return ps;
}


std::vector<PathName> LibEcKitGeo::shareProjection() {
    static const auto ps =
        paths("eckit-geo-share-projection;$ECKIT_GEO_SHARE_PROJECTION", eckit_GEO_SHARE_PROJECTION, "projection.yaml");
    return ps;
}


PathName LibEcKitGeo::cacheGrid() {
    return PathName(cacheDir()) / "grid.yaml";
}


namespace {


// A temporary directory of the process, removed at exit (not by a forked process, which inherits it)
class TemporaryDirectory {
public:

    TemporaryDirectory() : path_(make()), pid_(::getpid()) {}

    TemporaryDirectory(const TemporaryDirectory&)            = delete;
    TemporaryDirectory(TemporaryDirectory&&)                 = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(TemporaryDirectory&&)      = delete;

    ~TemporaryDirectory() {
        if (::getpid() == pid_) {
            try {
                cache::DiskCache::remove(path_);
            }
            catch (...) {
                // at exit, nothing to report to
            }
        }
    }

    const PathName& path() const { return path_; }

private:

    static PathName make() {
        static const std::string base{Resource<std::string>("$TMPDIR", "/tmp")};
        std::string tmpl = base + "/eckit-geo.XXXXXX";
        if (::mkdtemp(tmpl.data()) == nullptr) {
            throw FailedSystemCall("mkdtemp(" + tmpl + ")", Here());
        }
        return tmpl;
    }

    const PathName path_;
    const pid_t pid_;
};


}  // namespace


bool LibEcKitGeo::caching() {
    static const bool yes{
        LibResource<bool, LibEcKitGeo>("eckit-geo-caching;$ECKIT_GEO_CACHING", eckit_HAVE_GEO_CACHING)};
    return yes;
}


const cache::Roots& LibEcKitGeo::cacheRoots() {
    static const std::string paths{
        LibResource<std::string, LibEcKitGeo>("eckit-geo-cache-path;$ECKIT_GEO_CACHE_PATH", eckit_GEO_CACHE_PATH)};

    // cache directories can be shared with other libraries (e.g. eckit's), so eckit::geo's files are under a prefix
    static const cache::Roots roots = LibEcKitCache::cacheRoots(paths, caching()) / "eckit/geo";
    return roots;
}


cache::Roots LibEcKitGeo::cacheRoots(const std::string& kind) {
    auto roots = cacheRoots() / kind;
    return cacheThrowOnMiss() ? cache::Roots{roots.paths(), false} : roots;
}


cache::Roots LibEcKitGeo::cacheRootsOfInputs(const std::string& kind) {
    auto roots = cacheRoots(kind);
    if (caching() || cacheThrowOnMiss()) {
        return roots;
    }

    // the temporary directory first, so it is the one written to (and searched first, it can't be stale)
    static const TemporaryDirectory temporary;

    std::vector<PathName> paths{temporary.path() / kind};
    const auto& cached = roots.paths();
    paths.insert(paths.end(), cached.begin(), cached.end());
    return cache::Roots{paths, true};
}


std::vector<PathName> LibEcKitGeo::cacheReadablePaths() {
    return cacheRoots().readablePaths();
}


std::vector<PathName> LibEcKitGeo::cacheWritablePaths() {
    return cacheRoots().writablePaths();
}


std::string LibEcKitGeo::cacheDir() {
    const auto writable = cacheWritablePaths();
    if (writable.empty()) {
        throw UserError(
            "LibEcKitGeo: no writable cache path (eckit-geo-cache-path;$ECKIT_GEO_CACHE_PATH, then "
            "eckit-cache-path;$ECKIT_CACHE_PATH), or not "
            "caching (eckit-geo-caching;$ECKIT_GEO_CACHING)",
            Here());
    }
    return writable.front().asString();
}


std::string LibEcKitGeo::searchCacheLoader() {
    static const std::string loader{
        LibResource<std::string, LibEcKitGeo>("eckit-geo-search-loader;$ECKIT_GEO_SEARCH_LOADER", "mapped-file")};
    return loader;
}


bool LibEcKitGeo::searchFastBuild() {
    static const bool yes{
        LibResource<bool, LibEcKitGeo>("eckit-geo-search-fast-build;$ECKIT_GEO_SEARCH_FAST_BUILD", true)};
    return yes;
}


size_t LibEcKitGeo::searchNumThreads() {
#if eckit_HAVE_OMP
    static const size_t num_threads = []() -> size_t {
        const long n{LibResource<long, LibEcKitGeo>("eckit-geo-search-num-threads;$ECKIT_GEO_SEARCH_NUM_THREADS", 1)};
        if (n < 0) {
            throw BadValue("LibEcKitGeo: eckit-geo-search-num-threads >= 0", Here());
        }
        return n > 0 ? into_unsigned(n) : into_unsigned(omp_get_max_threads());
    }();
    return num_threads;
#else
    return 1;
#endif
}


bool LibEcKitGeo::sharedMemoryHugePages() {
    static const bool yes{
        LibResource<bool, LibEcKitGeo>("eckit-geo-shared-memory-hugepages;$ECKIT_GEO_SHARED_MEMORY_HUGEPAGES", false)};
    return yes;
}


bool LibEcKitGeo::sharedMemoryRoundHugePages() {
    static const bool yes{LibResource<bool, LibEcKitGeo>(
        "eckit-geo-shared-memory-round-hugepages;$ECKIT_GEO_SHARED_MEMORY_ROUND_HUGEPAGES", false)};
    return yes;
}


cache::MemoryUsage LibEcKitGeo::searchCacheCapacity() {
    static const cache::MemoryUsage capacity{LibResource<std::string, LibEcKitGeo>(
        "eckit-geo-cache-search-capacity;$ECKIT_GEO_CACHE_SEARCH_CAPACITY", eckit_GEO_CACHE_SEARCH_CAPACITY)};
    return capacity;
}


cache::MemoryUsage LibEcKitGeo::cropCacheCapacity() {
    static const cache::MemoryUsage capacity{LibResource<std::string, LibEcKitGeo>(
        "eckit-geo-cache-crop-capacity;$ECKIT_GEO_CACHE_CROP_CAPACITY", eckit_GEO_CACHE_CROP_CAPACITY)};
    return capacity;
}


std::string LibEcKitGeo::searchCachePolicy() {
    static const std::string policy{
        LibResource<std::string, LibEcKitGeo>("eckit-geo-cache-search-policy;$ECKIT_GEO_CACHE_SEARCH_POLICY", "lru")};
    return policy;
}


std::string LibEcKitGeo::cropCachePolicy() {
    static const std::string policy{
        LibResource<std::string, LibEcKitGeo>("eckit-geo-cache-crop-policy;$ECKIT_GEO_CACHE_CROP_POLICY", "lru")};
    return policy;
}


bool LibEcKitGeo::cacheThrowOnMiss() {
    static const bool yes{LibResource<bool, LibEcKitGeo>("eckit-geo-cache-throw-on-miss;$ECKIT_GEO_CACHE_THROW_ON_MISS",
                                                         LibEcKitCache::throwOnMiss())};
    return yes;
}


cache::MemoryCaches& LibEcKitGeo::memoryCaches() {
    // never destroyed, as the caches (static objects) are destroyed in any order
    static auto* caches = new cache::MemoryCaches;
    return *caches;
}


void LibEcKitGeo::purgeCache() {
    // not the caches of values returned by reference (e.g. Gaussian latitudes, grid coordinates), which grids and their
    // iterators use
    purgeCacheSearch();
    purgeCacheCrop();
}


void LibEcKitGeo::purgeCacheSearch() {
    geo::cache::SearchCache::instance().purge();
}


void LibEcKitGeo::purgeCacheCrop() {
    geo::cache::CropCache::instance().purge();
}


cache::MemoryUsage LibEcKitGeo::cacheFootprint() {
    return memoryCaches().footprint();
}


namespace {


void json_usage(JSON& j, const cache::MemoryUsage& usage) {
    j.startObject();
    j << "process" << usage.processMemory() << "shared" << usage.sharedMemory();
    j.endObject();
}


template <typename Cache>
void json_memory_cache(JSON& j, const Cache& cache) {
    const auto stats = cache.statistics();

    j.startObject();
    j << "size" << cache.size();
    j << "policy" << cache.policy().name();
    j << "footprint";
    json_usage(j, cache.usage());
    j << "capacity";
    json_usage(j, cache.capacity());
    j << "statistics";
    j.startObject();
    j << "hits" << stats.hits << "misses" << stats.misses << "insertions" << stats.insertions << "evictions"
      << stats.evictions;
    j.endObject();
    j.endObject();
}


}  // namespace


std::string LibEcKitGeo::cacheInfo() {
    std::ostringstream out;
    JSON j(out);
    cacheInfo(j);
    return out.str();
}


void LibEcKitGeo::cacheInfo(JSON& j) {
    const auto writable = cacheWritablePaths();

    j.startObject();

    j << "memory";
    j.startObject();
    j << "footprint";
    json_usage(j, cacheFootprint());
    j << "search";
    json_memory_cache(j, geo::cache::SearchCache::instance());
    j << "crop";
    json_memory_cache(j, geo::cache::CropCache::instance());
    j.endObject();

    j << "disk";
    j.startObject();

    j << "control";
    j.startObject();
    j << "caching" << caching();
    j << "throw_on_miss" << cacheThrowOnMiss();
    j << "paths";
    j.startObject();
    j << "readable";
    j.startList();
    for (const auto& p : cacheReadablePaths()) {
        j << p.asString();
    }
    j.endList();
    j << "writable";
    j.startList();
    for (const auto& p : writable) {
        j << p.asString();
    }
    j.endList();
    j.endObject();
    j.endObject();

    // cache files size, where they are written (the first writable path)
    auto size = [&writable](const std::string& name) {
        return writable.empty() ? 0 : cache::DiskCache::size(writable.front() / name);
    };

    j << "search";
    j.startObject();
    j << "loader" << searchCacheLoader();
    j << "num_threads" << searchNumThreads();
    j << "shared_memory_huge_pages" << sharedMemoryHugePages();
    j << "shared_memory_round_huge_pages" << sharedMemoryRoundHugePages();
    j << "size" << size("search");
    j.endObject();

    const std::vector<std::string> names{"crop", "latlon", "download"};
    for (const std::string& name : names) {
        j << name;
        j.startObject();
        j << "size" << size(name);
        j.endObject();
    }

    j.endObject();

    j.endObject();
}


void LibEcKitGeo::removeCacheDir() {
    if (const auto writable = cacheWritablePaths(); !writable.empty()) {
        cache::DiskCache::remove(writable.front());
    }
}


void LibEcKitGeo::removeCacheGrid() {
    if (const auto writable = cacheWritablePaths(); !writable.empty()) {
        cache::DiskCache::remove(writable.front() / "grid.yaml");
    }
}


std::string LibEcKitGeo::url(const std::string& url_path) {
    static const std::string url_prefix(LibResource<std::string, LibEcKitGeo>(
        "eckit-geo-share-url-prefix;$ECKIT_GEO_SHARE_URL_PREFIX", eckit_GEO_SHARE_URL_PREFIX));
    return url(url_path, url_prefix);
}


std::string LibEcKitGeo::url(const std::string& url_path, const std::string& url_prefix) {
    static const std::regex has_scheme(R"(^[a-zA-Z][a-zA-Z0-9+\-.]*://)");

    auto sep =
        !url_prefix.empty() && url_prefix.back() != '/' && !url_path.empty() && url_path.front() != '/' ? "/" : "";

    return std::regex_search(url_path, has_scheme) ? url_path : url_prefix + sep + url_path;
}


bool LibEcKitGeo::projdb_is_available() {
#if eckit_HAVE_PROJ
    return geo::projection::PROJ::projdb_is_available();
#else
    return false;
#endif
}


void LibEcKitGeo::projdb_set_search_paths([[maybe_unused]] const std::string& db_path,
                                          [[maybe_unused]] const std::vector<std::string>& search_paths) {
#if eckit_HAVE_PROJ
    geo::projection::PROJ::projdb_set_search_paths(db_path, search_paths);
#endif
}


void LibEcKitGeo::projdb_reset() {
#if eckit_HAVE_PROJ
    geo::projection::PROJ::projdb_reset();
#endif
}


const void* LibEcKitGeo::addr() const {
    return this;
}


std::string LibEcKitGeo::version() const {
    return eckit_version_str();
}


std::string LibEcKitGeo::gitsha1(unsigned int count) const {
    std::string sha1(eckit_git_sha1());
    return sha1.empty() ? "not available" : sha1.substr(0, std::min(count, 40U));
}


}  // namespace eckit
