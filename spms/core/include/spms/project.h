#ifndef SPMS_CORE_PROJECT_H_
#define SPMS_CORE_PROJECT_H_

#include <string>
#include <vector>

#include "spms/commit.h"
#include "spms/task.h"

namespace spms {

class Project {
 public:
  Project(const std::string& theme, const std::string& description,
          const std::string& curator, const std::string& start_date);
  const std::string& theme() const;
  const std::string& description() const;
  const std::string& curator() const;
  const std::string& start_date() const;
  const std::string& date_of_end() const;
  const std::vector<Task>& tasks() const;
  void addTask(const std::string& name, const std::string& description);
  void commit(int task_index, const std::string& author, int percent);
  void addCommit(int task_index, const Commit& commit);
  void endProject();
  void endProject(const std::string& date);
  int calculatePercent() const;
  std::vector<Commit> commitsBy(const std::string& author) const;

 private:
  std::string theme_;
  std::string description_;
  std::string curator_;
  std::string start_date_;
  std::string date_of_end_;
  std::vector<Task> tasks_;
};

}

#endif
