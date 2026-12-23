#ifndef SPMS_CORE_TASK_H_
#define SPMS_CORE_TASK_H_

#include <string>
#include <vector>

#include "spms/commit.h"

namespace spms {

class Task {
 public:
  Task(const std::string& name, const std::string& description);
  const std::string& name() const;
  const std::string& description() const;
  int completion_percent() const;
  const std::vector<Commit>& history() const;
  void commit(const std::string& author, int percent);
  void addCommit(const Commit& commit);

 private:
  std::string name_;
  std::string description_;
  int completion_percent_;
  std::vector<Commit> history_;
};

}

#endif
