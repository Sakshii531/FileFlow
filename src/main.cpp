#include <iostream>
#include <iomanip>
#include <memory>
#include "FileOrganizer.h"
#include "ByFileTypeRule.h"
#include "BySizeRule.h"
#include "DuplicateFinder.h"
#include "OperationLogger.h"

using namespace std;

void printUsage() {
    cout << "FilePilot - File Organizer & Duplicate Detector\n";
    cout << "------------------------------------------\n";
    cout << "Usage:\n";
    cout << "  ./organizer --scan <folder>                 Preview what would happen (safe, no files moved)\n";
    cout << "  ./organizer --scan <folder> --apply          Actually move files into folders\n";
    cout << "  ./organizer --scan <folder> --rule=size       Organize by file size instead of type\n";
    cout << "  ./organizer --scan <folder> --dedupe-only     Only report duplicates, don't organize\n";
    cout << "  ./organizer --scan <folder> --undo            Undo the last --apply run in that folder\n";
    cout << "\nExamples:\n";
    cout << "  ./organizer --scan ~/Downloads\n";
    cout << "  ./organizer --scan ~/Downloads --apply\n";
    cout << "  ./organizer --scan ~/Downloads --undo\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 0;
    }

    string targetFolder;
    bool apply = false;
    bool dedupeOnly = false;
    bool undo = false;
    string ruleType = "type"; // default rule

    // Very simple manual argument parsing - easy to read, no external
    // library needed for a mini project like this.
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (arg == "--scan" && i + 1 < argc) {
            targetFolder = argv[++i];
        } else if (arg == "--apply") {
            apply = true;
        } else if (arg == "--dedupe-only") {
            dedupeOnly = true;
        } else if (arg == "--undo") {
            undo = true;
        } else if (arg.rfind("--rule=", 0) == 0) {
            ruleType = arg.substr(7);
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        }
    }

    if (targetFolder.empty()) {
        cout << "Error: please provide a folder with --scan <folder>\n\n";
        printUsage();
        return 1;
    }

    if (!fs::exists(targetFolder) || !fs::is_directory(targetFolder)) {
        cout << "Error: '" << targetFolder << "' is not a valid folder.\n";
        return 1;
    }

    // --undo is handled first and separately - it doesn't need to scan
    // for files or pick a sorting rule, it just replays the log.
    if (undo) {
        OperationLogger logger(targetFolder);
        if (!logger.loadFromFile()) {
            cout << "Nothing to undo in " << targetFolder
                 << " (no previous --apply run found, or it was already undone).\n";
            return 0;
        }

        cout << "Undoing last organize run in " << targetFolder << "...\n";
        cout << "----------------------------------------------------\n";
        int restored = logger.undoLastRun();
        cout << "----------------------------------------------------\n";
        cout << "Restored " << restored << " file(s) to their original location.\n";
        return 0;
    }

    // Pick the rule based on user input. This is the polymorphism in
    // action - FileOrganizer below doesn't know or care which one we picked.
    unique_ptr<IOrganizeRule> rule;
    if (ruleType == "size") {
        rule = make_unique<BySizeRule>();
    } else {
        rule = make_unique<ByFileTypeRule>();
    }

    FileOrganizer organizer(targetFolder, std::move(rule), !apply);
    vector<FileInfo> files = organizer.scanFiles();

    if (files.empty()) {
        cout << "No files found in " << targetFolder << "\n";
        return 0;
    }

    cout << "Scanned " << files.size() << " file(s) in " << targetFolder << "\n";

    // Always check for duplicates first - the user should know about
    // wasted space before files get moved around.
    DuplicateFinder finder;
    auto duplicates = finder.findDuplicates(files);
    finder.printReport(duplicates);

    uintmax_t wastedBytes = finder.calculateWastedSpace(files, duplicates);
    if (wastedBytes > 0) {
        double wastedMB = wastedBytes / (1024.0 * 1024.0);
        cout << fixed << setprecision(4);
        cout << "Potential space savings: " << wastedMB << " MB\n";
        cout.unsetf(ios::fixed);
    }

    if (dedupeOnly) {
        return 0;
    }

    if (!apply) {
        cout << "\n(This is a preview. Add --apply to actually move the files.)\n";
    }

    organizer.organize(files);

    return 0;
}
