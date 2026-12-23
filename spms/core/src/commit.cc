#include "spms/commit.h"

#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>

namespace spms {

Commit::Commit(const std::string& author, int percent, const std::string& date)
    : author_(author), percent_(percent), date_(date) {}

const std::string& Commit::author() const { return author_; }

int Commit::percent() const { return percent_; }

const std::string& Commit::date() const { return date_; }

std::string currentDate() {
  std::time_t now = std::time(nullptr);
  std::tm local_time = {};
#ifdef _WIN32
  if (localtime_s(&local_time, &now) != 0) {
    throw std::runtime_error("failed to get current date");
  }
#else
  if (std::localtime_r(&now, &local_time) == nullptr) {
    throw std::runtime_error("failed to get current date");
  }
#endif
  char buffer[16] = {};
  if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local_time) == 0) {
    throw std::runtime_error("failed to get current date");
  }
  return std::string(buffer);
}

std::ostream& operator<<(std::ostream& os, const Commit& commit) {
  os << commit.date() << " | " << commit.author() << " | +" << commit.percent()
     << "%";
  return os;
}

}
