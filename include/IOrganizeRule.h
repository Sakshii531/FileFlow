#ifndef IORGANIZE_RULE_H
#define IORGANIZE_RULE_H

#include <string>
#include "FileInfo.h"

// This is the heart of the design: any "rule" for organizing files
// just needs to answer one question - "which folder should this file
// go into?". FileOrganizer doesn't care HOW that decision is made.
//
// This means we can add new sorting strategies later (by date, by
// project name, by size, whatever) without changing FileOrganizer
// at all. That's the Strategy design pattern.
class IOrganizeRule {
public:
    virtual std::string decideFolder(const FileInfo& file) const = 0;
    virtual std::string ruleName() const = 0;
    virtual ~IOrganizeRule() = default;
};

#endif
