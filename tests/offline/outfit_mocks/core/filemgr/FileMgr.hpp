#pragma once
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
namespace YimMenu {
inline std::filesystem::path outfitTestRoot;
struct File { std::filesystem::path path; const auto& Path() const { return path; } };
struct Folder {
 std::filesystem::path path;
 const auto& Path() const { return path; }
 File GetFile(const std::filesystem::path& name) const { return {path/name}; }
};
struct FileMgr {
 static Folder GetProjectFolder(const std::filesystem::path& name) {
  const auto path=outfitTestRoot/name;std::filesystem::create_directories(path);return {path};
 }
};
}
