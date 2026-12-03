#ifndef OPERATION_LOGGER_H
#define OPERATION_LOGGER_H

#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

// One "this file moved from A to B" event.
struct MoveRecord {
    fs::path originalPath;
    fs::path newPath;
};

// OperationLogger gives the tool an undo button.
//
// The idea is simple and is the same basic principle behind a
// database transaction log: before you throw away the ability to
// reverse a change, write down what you're about to do. Every time
// FileOrganizer moves a file during an --apply run, it records
// (original location -> new location) here. Those records get saved
// to a small hidden log file inside the scanned folder. Running the
// tool again with --undo reads that log and moves everything back.
class OperationLogger {
private:
    fs::path logFilePath;
    std::vector<MoveRecord> records;

public:
    explicit OperationLogger(const fs::path& targetDirectory);

    // Returns the log file's name, so other classes (like
    // FileOrganizer) know to skip it when scanning for files to sort.
    static std::string logFileName();

    // Adds one move to the in-memory record list. Call saveToFile()
    // once all moves for this run are done.
    void recordMove(const fs::path& originalPath, const fs::path& newPath);

    // Writes every recorded move to the log file, overwriting
    // whatever was logged from a previous run.
    void saveToFile() const;

    // Loads the most recent log file, if one exists.
    // Returns false if there is nothing to undo.
    bool loadFromFile();

    // Moves every logged file back to where it came from, most
    // recent move first, then deletes the log so it can't be
    // accidentally undone twice. Returns how many files were restored.
    int undoLastRun();
};

#endif
