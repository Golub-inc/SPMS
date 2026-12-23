#ifndef SPMS_CORE_COMMIT_H_
#define SPMS_CORE_COMMIT_H_

#include <iostream>
#include <string>

namespace spms {

class Commit {
 public:
  Commit(const std::string& author, int percent, const std::string& date);
  const std::string& author() const;
  int percent() const;
  const std::string& date() const;

 private:
  std::string author_;
  int percent_;
  std::string date_;
};

std::ostream& operator<<(std::ostream& os, const Commit& commit);
std::string currentDate();

}

#endif
