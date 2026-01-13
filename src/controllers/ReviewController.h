#pragma once
#include "GitService.h"
#include <drogon/HttpController.h>
#include <unordered_map>
#include <string>
#include <mutex>

using namespace drogon;

class ReviewController : public drogon::HttpController<ReviewController> {
public:
  METHOD_LIST_BEGIN
  // Access via POST /api/register
  ADD_METHOD_TO(ReviewController::registerRepo, "/api/register", Post);
  // Access via GET /review/{id}
  ADD_METHOD_TO(ReviewController::viewReview, "/review/{id}", Get);
  METHOD_LIST_END

  void registerRepo(const HttpRequestPtr &req,
                    std::function<void(const HttpResponsePtr &)> &&callback);
  void viewReview(const HttpRequestPtr &req,
                  std::function<void(const HttpResponsePtr &)> &&callback,
                  std::string id);

private:
  GitService _gitService;
  static std::unordered_map<std::string, std::string> _sessionRepos;
  static std::mutex _sessionMutex;
};
