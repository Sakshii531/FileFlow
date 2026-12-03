#ifndef BY_FILE_TYPE_RULE_H
#define BY_FILE_TYPE_RULE_H

#include "IOrganizeRule.h"
#include <map>
#include <vector>

// Sorts files into folders like "Images", "Documents", "Videos"
// based on their extension.
class ByFileTypeRule : public IOrganizeRule {
private:
    // Maps a category name to the list of extensions that belong to it.
    std::map<std::string, std::vector<std::string>> categories = {
        {"Images",    {".jpg", ".jpeg", ".png", ".gif", ".bmp", ".svg", ".webp"}},
        {"Documents", {".pdf", ".doc", ".docx", ".txt", ".xlsx", ".ppt", ".pptx", ".csv"}},
        {"Videos",    {".mp4", ".mkv", ".mov", ".avi", ".webm"}},
        {"Audio",     {".mp3", ".wav", ".flac", ".aac"}},
        {"Archives",  {".zip", ".rar", ".7z", ".tar", ".gz"}},
        {"Installers",{".exe", ".msi", ".dmg", ".deb", ".apk"}},
        {"Code",      {".cpp", ".h", ".py", ".js", ".java", ".html", ".css"}}
    };

public:
    std::string decideFolder(const FileInfo& file) const override {
        std::string ext = file.getExtension();
        // lowercase the extension so ".JPG" and ".jpg" are treated the same
        for (auto& c : ext) c = tolower(c);

        for (const auto& [folderName, extensions] : categories) {
            for (const auto& knownExt : extensions) {
                if (ext == knownExt) {
                    return folderName;
                }
            }
        }
        return "Others"; // fallback bucket for anything we don't recognize
    }

    std::string ruleName() const override {
        return "By File Type";
    }
};

#endif
