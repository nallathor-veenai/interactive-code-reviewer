#pragma once
#include <git2.h>
#include <string>
#include <vector>

struct DiffLine {
  char origin; // '+', '-', ' '
  int oldLineno;
  int newLineno;
  std::string content;
};

struct DiffHunk {
  std::string header;
  std::vector<DiffLine> lines;
};

struct DiffFile {
  std::string oldPath;
  std::string newPath;
  std::vector<DiffHunk> hunks;
};

class GitService {
public:
  GitService();
  ~GitService();

  // Initialize libgit2
  static void init();
  static void shutdown();

  std::vector<std::string> listRepositories(const std::string &rootPath);
  std::vector<DiffFile> getDiff(const std::string &repoPath,
                                const std::string &oldRev,
                                const std::string &newRev);
};
