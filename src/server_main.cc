#include <drogon/drogon.h>
#include <iostream>
#include "GitService.h"

int main() {
  std::cout << "Starting E-ink Code Review Server on port 8080..." << std::endl;

  // Initialize libgit2
  GitService::init();

  // Set HTTP listener address and port
  drogon::app().addListener("0.0.0.0", 8080);

  // Serve static files
  drogon::app().setDocumentRoot("./");

  // Load config file
  // drogon::app().loadConfigFile("../config.json");

  // Run HTTP framework,the method will block in the internal event loop
  drogon::app().run();

  // Shutdown libgit2
  GitService::shutdown();

  return 0;
}
