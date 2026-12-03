#include "DuplicateFinder.h"
#include <iostream>

using namespace std;

map<string, vector<fs::path>> DuplicateFinder::findDuplicates(vector<FileInfo>& files) {
    map<string, vector<fs::path>> hashGroups;

    for (auto& file : files) {
        string hash = file.getContentHash();
        if (hash.empty()) continue; // skip files we couldn't read
        hashGroups[hash].push_back(file.getPath());
    }

    // Only keep groups that actually have more than one file -
    // a group of one is not a duplicate, it's just a normal file.
    map<string, vector<fs::path>> duplicates;
    for (const auto& [hash, paths] : hashGroups) {
        if (paths.size() > 1) {
            duplicates[hash] = paths;
        }
    }

    return duplicates;
}

void DuplicateFinder::printReport(const map<string, vector<fs::path>>& duplicates) {
    if (duplicates.empty()) {
        cout << "No duplicate files found. Nice and clean!\n";
        return;
    }

    cout << "\nFound " << duplicates.size() << " group(s) of duplicate files:\n";
    cout << "----------------------------------------------------\n";

    int groupNumber = 1;
    for (const auto& [hash, paths] : duplicates) {
        cout << "Group " << groupNumber++ << " (" << paths.size() << " identical files):\n";
        for (const auto& p : paths) {
            cout << "    " << p.string() << "\n";
        }
    }
    cout << "----------------------------------------------------\n";
    cout << "Tip: keep one copy from each group and remove the rest.\n";
}

uintmax_t DuplicateFinder::calculateWastedSpace(vector<FileInfo>& files,
                                                 const map<string, vector<fs::path>>& duplicates) {
    uintmax_t wasted = 0;

    for (const auto& [hash, paths] : duplicates) {
        // Find the size of one representative file in this group
        for (auto& file : files) {
            if (file.getPath() == paths[0]) {
                // (paths.size() - 1) copies are "extra" - the wasted space
                wasted += file.getSize() * (paths.size() - 1);
                break;
            }
        }
    }

    return wasted;
}
