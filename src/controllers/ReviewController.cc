#include "ReviewController.h"
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>

// Initialize static members
std::unordered_map<std::string, std::string> ReviewController::_sessionRepos;
std::mutex ReviewController::_sessionMutex;

std::string generateSessionID() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);

  const char *hex_chars = "0123456789abcdef";
  std::string id;
  for (int i = 0; i < 16; ++i) {
    id += hex_chars[dis(gen)];
  }
  return id;
}

void ReviewController::registerRepo(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback) {
  auto json = req->getJsonObject();
  if (!json || !json->isMember("path")) {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k400BadRequest);
    resp->setBody("Missing 'path' in JSON body");
    callback(resp);
    return;
  }

  std::string path = (*json)["path"].asString();

  // Generate unique session ID and store the repository path
  std::string sessionID = generateSessionID();

  {
    std::lock_guard<std::mutex> lock(_sessionMutex);
    _sessionRepos[sessionID] = path;
  }

  Json::Value ret;
  ret["status"] = "ok";
  ret["id"] = sessionID;
  ret["url"] = "http://localhost:8080/review/" + sessionID;

  auto resp = HttpResponse::newHttpJsonResponse(ret);
  callback(resp);
}

void ReviewController::viewReview(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback, std::string id) {

  // Look up the repository path for this session
  std::string repoPath;
  {
    std::lock_guard<std::mutex> lock(_sessionMutex);
    auto it = _sessionRepos.find(id);
    if (it == _sessionRepos.end()) {
      auto resp = HttpResponse::newHttpResponse();
      resp->setStatusCode(k404NotFound);
      resp->setBody("Session not found");
      callback(resp);
      return;
    }
    repoPath = it->second;
  }

  // Load the HTML template
  std::string htmlContent;
  {
    std::ifstream file("./views/review.html");
    if (file) {
      std::stringstream buffer;
      buffer << file.rdbuf();
      htmlContent = buffer.str();
    } else {
      htmlContent =
          "<html><body><h1>Error: Template not found</h1></body></html>";
    }
  }

  // Get Diffs using the registered repository path
  std::cout << "DEBUG: viewReview called for ID: " << id << std::endl;
  std::cout << "DEBUG: Found repo path: " << repoPath << std::endl;

  auto diffs = _gitService.getDiff(repoPath, "HEAD~1", "HEAD");
  std::cout << "DEBUG: gitService returned " << diffs.size() << " diff files."
            << std::endl;

  Json::Value diffJson(Json::arrayValue);
  for (const auto &file : diffs) {
    Json::Value fileObj;
    fileObj["oldPath"] = file.oldPath;
    fileObj["newPath"] = file.newPath;
    Json::Value hunksArr(Json::arrayValue);
    for (const auto &hunk : file.hunks) {
      Json::Value hunkObj;
      hunkObj["header"] = hunk.header;
      Json::Value linesArr(Json::arrayValue);
      for (const auto &line : hunk.lines) {
        Json::Value lineObj;
        lineObj["origin"] = std::string(1, line.origin);
        lineObj["oldLineno"] = line.oldLineno;
        lineObj["newLineno"] = line.newLineno;
        lineObj["content"] = line.content;
        linesArr.append(lineObj);
      }
      hunkObj["lines"] = linesArr;
      hunksArr.append(hunkObj);
    }
    fileObj["hunks"] = hunksArr;
    diffJson.append(fileObj);
  }

  Json::StreamWriterBuilder writer;
  writer["indentation"] = ""; // Minify for embedding
  std::string diffDataStr = Json::writeString(writer, diffJson);

  // Escape the JSON string for safe embedding in HTML/JavaScript
  auto escapeForJS = [](const std::string& str) -> std::string {
    std::string result;
    result.reserve(str.length());
    for (char c : str) {
      switch (c) {
        case '\\': result += "\\\\"; break;
        case '"': result += "\\\""; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default: result += c; break;
      }
    }
    return result;
  };

  // Embed as a JSON string that will be parsed by JavaScript
  std::string safeDiffData = "JSON.parse(\"" + escapeForJS(diffDataStr) + "\")";

  // Template substitution
  std::string repoName = "Current Repo";

  auto replaceAll = [&](std::string &str, const std::string &from,
                        const std::string &to) {
    size_t start_pos = 0;
    while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
      str.replace(start_pos, from.length(), to);
      start_pos += to.length();
    }
  };

  replaceAll(htmlContent, "{{repoName}}", repoName);
  replaceAll(htmlContent, "{{reviewId}}", id);
  replaceAll(htmlContent, "{{diffData}}", safeDiffData);

  auto resp = HttpResponse::newHttpResponse();
  resp->setBody(htmlContent);
  callback(resp);
}
