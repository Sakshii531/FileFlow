#ifndef DUPLICATE_FINDER_H
#define DUPLICATE_FINDER_H

#include <vector>
#include <map>
#include <string>
#include "FileInfo.h"

// Finds files that have identical CONTENT, even if they have
// different names. Two files with the same bytes will have the
// same hash, so we just group files by hash and see which
// groups have more than one file in them.
class DuplicateFinder {
public:
    // Returns groups of duplicate files.
    // Key   = content hash
    // Value = list of file paths that share that hash
    std::map<std::string, std::vector<fs::path>> findDuplicates(std::vector<FileInfo>& files);

    // Prints a readable report of duplicate groups to the console.
    void printReport(const std::map<std::string, std::vector<fs::path>>& duplicates);

    // Returns total bytes that could be freed by deleting all but one
    // copy from each duplicate group.
    uintmax_t calculateWastedSpace(std::vector<FileInfo>& files,
                                    const std::map<std::string, std::vector<fs::path>>& duplicates);
};

#endif
