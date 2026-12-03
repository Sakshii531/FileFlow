# FilePilot

**A C++17 command-line tool that organizes messy folders, finds duplicate files by content, and can safely undo itself — built to demonstrate core object-oriented design, not just file-handling scripts.**

FilePilot scans any folder, sorts files into categorized subfolders, detects duplicates using content hashing (not filenames), and logs every move so it can be reversed with a single command. Everything runs through a dry-run preview by default — nothing is touched on disk until you explicitly confirm it.

```
$ ./organizer --scan ~/Downloads

Scanned 7 file(s) in /home/user/Downloads

Found 2 group(s) of duplicate files:
----------------------------------------------------
Group 1 (2 identical files):
    /home/user/Downloads/report.pdf
    /home/user/Downloads/report_copy.pdf
Group 2 (2 identical files):
    /home/user/Downloads/photo.jpg
    /home/user/Downloads/photo_duplicate.jpg
----------------------------------------------------
Tip: keep one copy from each group and remove the rest.
Potential space savings: 0.8500 MB

Organizing using rule: By File Type
----------------------------------------------------
[DRY RUN] Would move: report.pdf  ->  Documents/
[DRY RUN] Would move: photo.jpg   ->  Images/
[DRY RUN] Would move: movie.mp4   ->  Videos/
----------------------------------------------------
Would organize 7 file(s).

(This is a preview. Add --apply to actually move the files.)
```

---

## Table of Contents

- [Why This Project Exists](#why-this-project-exists)
- [Quick Start](#quick-start)
- [Usage](#usage)
- [Features & the C++ Concept Behind Each One](#features--the-c-concept-behind-each-one)
- [Architecture](#architecture)
- [Class Reference](#class-reference)
- [Design Decisions Worth Knowing About](#design-decisions-worth-knowing-about)
- [Project Structure](#project-structure)
- [Known Limitations](#known-limitations)
- [License](#license)

---

## Why This Project Exists

Every Downloads or Desktop folder eventually turns into chaos — screenshots, installers, PDFs, and duplicate copies of the same file all mixed together. FilePilot is a small, dependency-free tool that fixes both problems in one pass, and — unlike most quick scripts people write for this — it keeps a record of what it did, so it can put everything back if you don't like the result.

Beyond the utility itself, the project exists as a compact, self-contained demonstration of applying object-oriented design in modern C++ to a real problem, rather than to a textbook example.

---

## Quick Start

**Requirements:** a C++17 compiler (g++ or clang++) and `make`. No external libraries.

```bash
git clone https://github.com/<your-username>/FilePilot.git
cd FilePilot
make
./organizer --scan tests/sample_downloads
```

That last command runs against a sample messy folder that ships with the repo — nothing needs to be set up or downloaded first. To see it actually move files and then undo it:

```bash
./organizer --scan tests/sample_downloads --apply
./organizer --scan tests/sample_downloads --undo
```

**On Windows** (MinGW / MSVC with a C++17-capable compiler):

```bash
g++ -std=c++17 -Wall -Iinclude src/*.cpp -o organizer.exe
organizer.exe --scan tests\sample_downloads
```

---

## Usage

| Command | What it does |
|---|---|
| `./organizer --scan <folder>` | Preview only — shows duplicates and planned moves, changes nothing |
| `./organizer --scan <folder> --apply` | Actually sorts the files into subfolders |
| `./organizer --scan <folder> --undo` | Reverses the most recent `--apply` run, file by file |
| `./organizer --scan <folder> --rule=size` | Sorts by file size instead of file type |
| `./organizer --scan <folder> --dedupe-only` | Reports duplicates without organizing anything |

---

## Features & the C++ Concept Behind Each One

This is the part most portfolio projects skip — here's exactly which technique powers each feature, so it's easy to point to during a discussion.

| Feature | What it does | C++ / CS concept applied |
|---|---|---|
| **Pluggable sorting rules** | Swap between "by file type" and "by file size" sorting with a CLI flag, no code changes | **Strategy design pattern** via an abstract interface (`IOrganizeRule`) with virtual functions and runtime **polymorphism** |
| **Duplicate detection** | Finds files with identical content, even if renamed | **FNV-1a hashing** implemented from scratch, files grouped using `std::map<string, vector<path>>` |
| **Large-file-safe hashing** | Doesn't choke or balloon in memory on huge files | **Streamed / chunked I/O** — reads through a fixed 64 KB buffer instead of loading a whole file into memory |
| **Undo / rollback** | Reverses an entire organize run on request | An **operation log** pattern — the same core idea behind a database transaction log — implemented with file I/O and a `vector` of move records |
| **Safe-by-default execution** | Nothing is moved until explicitly confirmed | Defensive **state management** (`dryRun` flag threaded through the object) rather than relying on the caller to be careful |
| **Metadata handling** | Every file's path, size, extension, and hash are computed once and reused | **Encapsulation** — `FileInfo` hides raw `std::filesystem::path` details behind a clean interface, with **lazy evaluation** for the hash (only computed when needed) |
| **Memory-safe resource handling** | No manual `new`/`delete`, no dangling pointers | **RAII** and `std::unique_ptr` for owning the active sorting rule |
| **Cross-platform file operations** | Works the same way on Linux, macOS, and Windows | `std::filesystem` (C++17) for all path, move, and directory operations |

---

## Architecture

The core design principle: **the class that organizes files never knows *how* the sorting decision gets made.**

```
                 +------------------------+
                 |     IOrganizeRule       |   <- abstract interface
                 |   + decideFolder()      |
                 +-----------+-------------+
                              |  implemented by
              +----------------+-----------------+
              |                                   |
   +----------------------+           +------------------------+
   |    ByFileTypeRule      |           |      BySizeRule          |
   |  sorts by extension     |           |   sorts by file size       |
   +-------------------------+           +----------------------------+

        FileOrganizer only ever calls rule->decideFolder(file).
        It has zero knowledge of which concrete rule is active.
```

This is the **Strategy pattern**: behavior is injected from the outside (see `main.cpp`, where the rule is chosen from a CLI flag and passed into `FileOrganizer` as a `std::unique_ptr<IOrganizeRule>`), instead of being hardcoded as `if/else` branches inside the class that does the organizing. Adding a new rule — sort by date modified, for example — means writing one small new class. Nothing else in the codebase changes.

---

## Class Reference

| Class | Responsibility | Key techniques |
|---|---|---|
| `FileInfo` | Wraps one file's path, size, extension, and content hash | Encapsulation, lazy evaluation, `std::filesystem::path` |
| `IOrganizeRule` | Interface answering "which folder should this file go in?" | Abstract base class, pure virtual functions |
| `ByFileTypeRule` / `BySizeRule` | Concrete sorting strategies | Polymorphism, `std::map` for category lookup |
| `FileOrganizer` | Scans a folder and moves files using whichever rule it's given | Composition (`std::unique_ptr<IOrganizeRule>`), orchestration |
| `DuplicateFinder` | Groups files by content hash, calculates wasted disk space | Hash-based grouping, `std::map<string, vector<path>>` |
| `OperationLogger` | Records every move during `--apply`; reverses them on `--undo` | File-based operation log, reverse-order replay |

---

## Design Decisions Worth Knowing About

A few choices in this codebase were made deliberately, not by accident — worth being able to speak to these:

**Why `using namespace std;` appears in `.cpp` files but never in headers.**
Putting it in a header means every file that `#include`s that header also inherits the entire `std` namespace in its global scope — on a larger project that's exactly how silent naming collisions creep in. Scoping it to `.cpp` files gets the readability benefit without leaking anything outside that one translation unit.

**Why duplicate detection uses FNV-1a instead of a cryptographic hash.**
The goal is catching *accidental* duplicates, not defending against someone deliberately engineering a hash collision — so a fast, non-cryptographic hash is the right tool, and a heavier algorithm like SHA-256 would be solving a problem this tool doesn't have.

**Why file hashing reads in 64 KB chunks instead of loading the whole file.**
An earlier version read entire files into memory before hashing them. Pointing that at a multi-gigabyte video file meant trying to allocate multiple gigabytes of RAM just to check its hash. Streaming through a fixed-size buffer keeps memory usage constant regardless of file size.

**Why undo is a log-and-replay system instead of just "remembering the last run" in memory.**
Because the log is written to disk, undo still works even if you close the terminal and come back later — it isn't tied to the program's runtime memory. It's a small-scale version of the same durability principle behind write-ahead logging in real databases.

---

## Project Structure

```
FilePilot/
├── include/                 # Header files — class declarations & interfaces
│   ├── FileInfo.h
│   ├── IOrganizeRule.h
│   ├── ByFileTypeRule.h
│   ├── BySizeRule.h
│   ├── FileOrganizer.h
│   ├── DuplicateFinder.h
│   └── OperationLogger.h
├── src/                      # Implementation files
│   ├── FileInfo.cpp
│   ├── FileOrganizer.cpp
│   ├── DuplicateFinder.cpp
│   ├── OperationLogger.cpp
│   └── main.cpp
├── tests/
│   └── sample_downloads/     # A ready-made messy folder to try the tool on immediately
├── Makefile
├── LICENSE
└── README.md
```

---

## Known Limitations

Left out deliberately to keep this project focused and reviewable, not because of a technical dead end:

- **No recursive scanning** — only sorts files directly inside the target folder, not nested subfolders
- **Single-run undo history** — only the most recent `--apply` run can be undone; running `--apply` again overwrites the previous undo log
- **Single-threaded hashing** — fine for a personal Downloads folder, would need a thread pool to scale to scanning very large directory trees quickly

## License

MIT — see [LICENSE](LICENSE).