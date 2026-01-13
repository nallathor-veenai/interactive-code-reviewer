#include "GitService.h"
#include <iostream>

GitService::GitService() {
  // Instance init
}

GitService::~GitService() {}

void GitService::init() { git_libgit2_init(); }

void GitService::shutdown() { git_libgit2_shutdown(); }

std::vector<std::string>
GitService::listRepositories(const std::string &rootPath) {
  // Basic check if rootPath is a repo
  git_repository *repo = nullptr;
  if (git_repository_open(&repo, rootPath.c_str()) == 0) {
    git_repository_free(repo);
    return {rootPath};
  }
  return {};
}

std::vector<DiffFile> GitService::getDiff(const std::string &repoPath,
                                          const std::string &oldRev,
                                          const std::string &newRev) {
  std::vector<DiffFile> diffs;
  git_repository *repo = nullptr;
  std::cout << "DEBUG: Opening repo at: " << repoPath << std::endl;
  int err = git_repository_open(&repo, repoPath.c_str());
  if (err != 0) {
    const git_error *e = git_error_last();
    std::cerr << "Git error: Failed to open repository at " << repoPath << ": ";
    if (e) {
      std::cerr << e->message << std::endl;
    } else {
      std::cerr << "Unknown error" << std::endl;
    }
    return diffs;
  }
  std::cout << "Successfully opened repo: " << repoPath << std::endl;

  git_diff *diff = nullptr;
  git_object *oldObj = nullptr;
  git_object *newObj = nullptr;
  git_tree *oldTree = nullptr;
  git_tree *newTree = nullptr;

  if (git_revparse_single(&oldObj, repo, oldRev.c_str()) == 0) {
    git_commit *commit = (git_commit *)oldObj;
    git_commit_tree(&oldTree, commit);
  } else {
    std::cout << "DEBUG: Failed to parse old rev: " << oldRev << std::endl;
  }

  if (!newRev.empty()) {
    if (git_revparse_single(&newObj, repo, newRev.c_str()) == 0) {
      git_commit *commit = (git_commit *)newObj;
      git_commit_tree(&newTree, commit);
    } else {
      std::cout << "DEBUG: Failed to parse new rev: " << newRev << std::endl;
    }
  }

  git_diff_options opts = GIT_DIFF_OPTIONS_INIT;

  if (oldTree && newTree) {
    git_diff_tree_to_tree(&diff, repo, oldTree, newTree, &opts);
  } else if (oldTree) {
    // Diff tree to workdir if newRev is empty or invalid
    git_diff_tree_to_workdir(&diff, repo, oldTree, &opts);
  }

  if (oldTree)
    git_tree_free(oldTree);
  if (newTree)
    git_tree_free(newTree);
  if (oldObj)
    git_object_free(oldObj);
  if (newObj)
    git_object_free(newObj);

  if (!diff) {
    git_repository_free(repo);
    return diffs;
  }

  int num_deltas = git_diff_num_deltas(diff);
  for (int i = 0; i < num_deltas; ++i) {
    const git_diff_delta *delta = git_diff_get_delta(diff, i);

    DiffFile diffFile;
    diffFile.oldPath = delta->old_file.path;
    diffFile.newPath = delta->new_file.path;

    git_patch *patch = nullptr;
    if (git_patch_from_diff(&patch, diff, i) == 0) {
      size_t num_hunks = git_patch_num_hunks(patch);
      for (size_t h = 0; h < num_hunks; ++h) {
        const git_diff_hunk *hunk_ptr;
        size_t lines_in_hunk;
        git_patch_get_hunk(&hunk_ptr, &lines_in_hunk, patch, h);

        DiffHunk validHunk;
        validHunk.header = hunk_ptr->header;

        for (size_t l = 0; l < lines_in_hunk; ++l) {
          const git_diff_line *line_ptr;
          git_patch_get_line_in_hunk(&line_ptr, patch, h, l);

          DiffLine validLine;
          validLine.origin = line_ptr->origin;
          validLine.oldLineno = line_ptr->old_lineno;
          validLine.newLineno = line_ptr->new_lineno;
          validLine.content =
              std::string(line_ptr->content, line_ptr->content_len);
          if (!validLine.content.empty() && validLine.content.back() == '\n') {
            validLine.content.pop_back();
          }

          validHunk.lines.push_back(validLine);
        }
        diffFile.hunks.push_back(validHunk);
      }
      git_patch_free(patch);
    }
    diffs.push_back(diffFile);
  }

  git_diff_free(diff);
  git_repository_free(repo);
  return diffs;
}
