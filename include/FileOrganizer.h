#ifndef FILE_ORGANIZER_H
#define FILE_ORGANIZER_H

#include <vector>
#include <memory>
#include "FileInfo.h"
#include "IOrganizeRule.h"
#include "OperationLogger.h"

// FileOrganizer is the "manager" class - it scans a folder, and uses
// whatever IOrganizeRule it was given to decide where each file goes.
//
// Notice this class has NO idea whether it's sorting by file type or
// by size. It just calls rule->decideFolder(file). That's the whole
// point of programming against an interface instead of a concrete class.
class FileOrganizer {
private:
    fs::path targetDirectory;
    std::unique_ptr<IOrganizeRule> rule;
    bool dryRun;
    OperationLogger logger;

public:
    FileOrganizer(const fs::path& directory, std::unique_ptr<IOrganizeRule> organizeRule, bool isDryRun);

    // Scans the target directory (non-recursive) and returns FileInfo
    // objects for every regular file found (skips subfolders and
    // skips the tool's own hidden undo-log file).
    std::vector<FileInfo> scanFiles();

    // Moves each file into a subfolder decided by the rule, and
    // records each move so it can be undone later with --undo.
    // If dryRun is true, it only prints what WOULD happen - nothing
    // is actually moved and nothing is logged. This protects a
    // first-time user from accidentally scrambling their folder.
    void organize(std::vector<FileInfo>& files);
};

#endif
