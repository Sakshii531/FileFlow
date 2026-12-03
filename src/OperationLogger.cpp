#include "OperationLogger.h"
#include <fstream>
#include <iostream>

using namespace std;

namespace {
    // Hidden file (leading dot) so it doesn't clutter a normal file
    // listing, and so FileOrganizer knows to never try to "organize"
    // its own undo log.
    const string LOG_FILE_NAME = ".organizer_undo_log.txt";
}

OperationLogger::OperationLogger(const fs::path& targetDirectory) {
    logFilePath = targetDirectory / LOG_FILE_NAME;
}

string OperationLogger::logFileName() {
    return LOG_FILE_NAME;
}

void OperationLogger::recordMove(const fs::path& originalPath, const fs::path& newPath) {
    records.push_back({originalPath, newPath});
}

void OperationLogger::saveToFile() const {
    if (records.empty()) {
        return;
    }

    ofstream out(logFilePath);
    if (!out) {
        cout << "Warning: could not write undo log - undo will not be available for this run.\n";
        return;
    }

    // Simple pipe-delimited format: one moved file per line.
    // "<where it used to be>|<where it is now>"
    for (const auto& record : records) {
        out << record.originalPath.string() << "|" << record.newPath.string() << "\n";
    }
}

bool OperationLogger::loadFromFile() {
    records.clear();

    ifstream in(logFilePath);
    if (!in) {
        return false;
    }

    string line;
    while (getline(in, line)) {
        size_t separator = line.find('|');
        if (separator == string::npos) {
            continue; // skip any malformed line rather than crashing
        }

        fs::path original = line.substr(0, separator);
        fs::path moved = line.substr(separator + 1);
        records.push_back({original, moved});
    }

    return !records.empty();
}

int OperationLogger::undoLastRun() {
    int restoredCount = 0;

    // Undo in reverse order. For this tool the moves don't actually
    // depend on each other, but reversing order is the correct habit
    // for any undo/rollback system in general, so it's worth doing
    // properly here too.
    for (auto it = records.rbegin(); it != records.rend(); ++it) {
        if (!fs::exists(it->newPath)) {
            cout << "Skipped (file no longer there): " << it->newPath.string() << "\n";
            continue;
        }

        try {
            // If the original folder was deleted in the meantime,
            // recreate it so the restore doesn't fail.
            if (it->originalPath.has_parent_path() && !fs::exists(it->originalPath.parent_path())) {
                fs::create_directories(it->originalPath.parent_path());
            }

            fs::rename(it->newPath, it->originalPath);
            cout << "Restored: " << it->newPath.filename().string() << "\n";
            restoredCount++;
        } catch (const fs::filesystem_error& e) {
            cout << "Could not restore " << it->newPath.string() << ": " << e.what() << "\n";
        }
    }

    // Whether or not everything restored cleanly, clear the log so
    // the same run can't be undone a second time by accident.
    fs::remove(logFilePath);
    records.clear();

    return restoredCount;
}
