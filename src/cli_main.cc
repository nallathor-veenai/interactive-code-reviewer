#include "GitService.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits.h>
#include <sstream>
#include <string>
#include <unistd.h>

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: kindle-git <git_root_path>" << std::endl;
    std::cerr << "   or: kindle-git (defaults to current directory)"
              << std::endl;
    // In real impl, we'd detect CWD
    // return 1;
  }

  std::string gitPath = ".";
  if (argc >= 2) {
    gitPath = argv[1];
  }

  // Resolve absolute path (simplistic version)
  char resolved_path[PATH_MAX];
  if (realpath(gitPath.c_str(), resolved_path) == NULL) {
    perror("realpath");
    return 1;
  }
  std::string fullPath(resolved_path);

  std::cout << "Registering repo at: " << fullPath << std::endl;

  // --- Generate and Print Diff Locally ---
  GitService::init();
  GitService gitService;
  auto diffs = gitService.getDiff(fullPath, "HEAD~1", "HEAD");

  std::cout << "\n--- DIFF PREVIEW ---\n";
  if (diffs.empty()) {
    std::cout << "No diffs found (or error opening repo).\n";
  } else {
    for (const auto &file : diffs) {
      std::cout << "File: " << file.oldPath << " -> " << file.newPath << "\n";
      for (const auto &hunk : file.hunks) {
        std::cout << "  " << hunk.header;
        for (const auto &line : hunk.lines) {
          std::cout << line.origin << line.content << "\n";
        }
      }
    }
  }
  std::cout << "--------------------\n\n";
  GitService::shutdown();
  // ---------------------------------------

  // Use curl to make the HTTP request
  std::stringstream curlCmd;
  curlCmd << "curl -s -X POST http://127.0.0.1:8080/api/register "
          << "-H 'Content-Type: application/json' "
          << "-d '{\"path\":\"" << fullPath << "\"}'";

  FILE *pipe = popen(curlCmd.str().c_str(), "r");
  if (!pipe) {
    std::cerr << "Failed to execute curl command" << std::endl;
    return 1;
  }

  std::string result;
  char buffer[128];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    result += buffer;
  }
  int exitCode = pclose(pipe);

  if (exitCode == 0 && !result.empty()) {
    std::cout << "Success! Open this URL on your Kindle/Device:" << std::endl;

    // Parse JSON to extract URL (simple string search for demo)
    size_t urlPos = result.find("\"url\"");
    if (urlPos != std::string::npos) {
      size_t start = result.find("http", urlPos);
      size_t end = result.find("\"", start);
      if (start != std::string::npos && end != std::string::npos) {
        std::string url = result.substr(start, end - start);
        std::cout << url << std::endl;
      } else {
        std::cout << result << std::endl;
      }
    } else {
      std::cout << result << std::endl;
    }
  } else {
    std::cerr << "Failed to register repo." << std::endl;
    std::cerr << "Response: " << result << std::endl;
  }

  return 0;
}
