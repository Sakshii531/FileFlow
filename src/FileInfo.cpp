#include "FileInfo.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdint>

// "using namespace std" is fine here because this is a .cpp file - it
// only affects this translation unit, not anything that includes
// FileInfo.h. Headers stay fully qualified (std::string, std::vector...)
// on purpose, so nobody who includes them gets std pulled into their
// own global namespace without asking for it.
using namespace std;

FileInfo::FileInfo(const fs::path& filePath) : path(filePath) {
    extension = path.has_extension() ? path.extension().string() : "";
    sizeInBytes = fs::exists(path) ? fs::file_size(path) : 0;
    contentHash = ""; // not computed yet - only done if actually needed
}

fs::path FileInfo::getPath() const {
    return path;
}

string FileInfo::getFileName() const {
    return path.filename().string();
}

string FileInfo::getExtension() const {
    return extension;
}

uintmax_t FileInfo::getSize() const {
    return sizeInBytes;
}

string FileInfo::getContentHash() {
    // If we already computed it once, don't do the work again.
    if (!contentHash.empty()) {
        return contentHash;
    }

    ifstream file(path, ios::binary);
    if (!file) {
        return "";
    }

    // FNV-1a: a small, fast, non-cryptographic hash. It's a good fit
    // here because the goal is catching accidental duplicate files,
    // not defending against someone deliberately engineering a hash
    // collision - a full cryptographic hash (SHA-256) would be
    // overkill for that job.
    //
    // Earlier version of this method read the ENTIRE file into memory
    // with an ostringstream before hashing it. That's a real problem:
    // point this at a 4 GB video file and you'd try to allocate 4 GB
    // of RAM just to check its hash. FNV-1a is an incremental hash,
    // so instead we stream the file through a small fixed-size buffer,
    // updating a running hash value chunk by chunk. Memory usage stays
    // constant (64 KB) no matter how large the file is.
    const uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
    const uint64_t FNV_PRIME = 1099511628211ULL;
    uint64_t hash = FNV_OFFSET_BASIS;

    const size_t CHUNK_SIZE = 65536; // 64 KB per read
    vector<char> buffer(CHUNK_SIZE);

    while (file.read(buffer.data(), static_cast<streamsize>(CHUNK_SIZE)) || file.gcount() > 0) {
        streamsize bytesRead = file.gcount();
        for (streamsize i = 0; i < bytesRead; i++) {
            hash ^= static_cast<uint8_t>(buffer[static_cast<size_t>(i)]);
            hash *= FNV_PRIME;
        }
        if (bytesRead < static_cast<streamsize>(CHUNK_SIZE)) {
            break; // reached end of file
        }
    }

    // Combine the hash with file size to further reduce the (already
    // tiny) chance of two genuinely different files colliding.
    ostringstream result;
    result << hash << "_" << sizeInBytes;
    contentHash = result.str();

    return contentHash;
}
