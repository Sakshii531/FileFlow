#ifndef BY_SIZE_RULE_H
#define BY_SIZE_RULE_H

#include "IOrganizeRule.h"

// A second, completely different way to organize files - by how big
// they are. This exists mainly to prove the point: FileOrganizer works
// with ANY class that implements IOrganizeRule, unchanged.
class BySizeRule : public IOrganizeRule {
public:
    std::string decideFolder(const FileInfo& file) const override {
        uintmax_t sizeInMB = file.getSize() / (1024 * 1024);

        if (sizeInMB < 1) {
            return "Small_Under_1MB";
        } else if (sizeInMB < 100) {
            return "Medium_1MB_to_100MB";
        } else {
            return "Large_Over_100MB";
        }
    }

    std::string ruleName() const override {
        return "By File Size";
    }
};

#endif
