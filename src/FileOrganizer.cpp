#include "FileOrganizer.h"
#include <iostream>

using namespace std;

FileOrganizer::FileOrganizer(const fs::path& directory, std::unique_ptr<IOrganizeRule> organizeRule, bool isDryRun)
    : targetDirectory(directory), rule(std::move(organizeRule)), dryRun(isDryRun), logger(directory) {
}

vector<FileInfo> FileOrganizer::scanFiles() {
    vector<FileInfo> files;

    for (const auto& entry : fs::directory_iterator(targetDirectory)) {
        if (!entry.is_regular_file()) {
            continue; // skip folders, including ones we created ourselves
        }

        // Never treat our own undo log as a file to organize - otherwise
        // it would get swept into "Others" like any other unknown file.
        if (entry.path().filename().string() == OperationLogger::logFileName()) {
            continue;
        }

        files.emplace_back(entry.path());
    }

    return files;
}

void FileOrganizer::organize(vector<FileInfo>& files) {
    cout << "\nOrganizing using rule: " << rule->ruleName() << "\n";
    cout << "----------------------------------------------------\n";

    int movedCount = 0;

    for (auto& file : files) {
        string folderName = rule->decideFolder(file);
        fs::path destinationFolder = targetDirectory / folderName;
        fs::path destinationPath = destinationFolder / file.getFileName();

        if (dryRun) {
            cout << "[DRY RUN] Would move: " << file.getFileName()
                 << "  ->  " << folderName << "/\n";
        } else {
            if (!fs::exists(destinationFolder)) {
                fs::create_directory(destinationFolder);
            }

            // Avoid overwriting a file that already exists at the destination.
            if (fs::exists(destinationPath)) {
                cout << "Skipped (already exists): " << file.getFileName() << "\n";
                continue;
            }

            fs::path originalPath = file.getPath();
            fs::rename(originalPath, destinationPath);
            cout << "Moved: " << file.getFileName() << "  ->  " << folderName << "/\n";

            // Record it so this move can be reversed later with --undo.
            logger.recordMove(originalPath, destinationPath);
        }
        movedCount++;
    }

    if (!dryRun) {
        logger.saveToFile();
    }

    cout << "----------------------------------------------------\n";
    cout << (dryRun ? "Would organize " : "Organized ") << movedCount << " file(s).\n";
    if (!dryRun && movedCount > 0) {
        cout << "Run with --undo if you want to reverse this.\n";
    }
}
