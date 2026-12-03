#ifndef FILE_INFO_H
#define FILE_INFO_H

#include <string>
#include <filesystem>

namespace fs = std::filesystem;

// FileInfo wraps everything we need to know about one file.
// The rest of the program never touches raw paths/sizes directly -
// it always goes through this class. That's basic encapsulation.
class FileInfo {
private:
    fs::path path;
    std::string extension;
    uintmax_t sizeInBytes;
    std::string contentHash; // filled in lazily, only when we need it

public:
    FileInfo(const fs::path& filePath);

    fs::path getPath() const;
    std::string getFileName() const;
    std::string getExtension() const;
    uintmax_t getSize() const;

    // Computes (and caches) a hash of the file's content.
    // Used by DuplicateFinder to detect files with identical content.
    std::string getContentHash();
};

#endif
