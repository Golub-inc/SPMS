#include "spms/task.h"

#include <stdexcept>
#include <string>

namespace spms {

Task::Task(const std::string& name, const std::string& description)
    : name_(name), description_(description), completion_percent_(0) {}

const std::string& Task::name() const { return name_; }

const std::string& Task::description() const { return description_; }

int Task::completion_percent() const { return completion_percent_; }

const std::vector<Commit>& Task::history() const { return history_; }

void Task::commit(const std::string& author, int percent) {
  // percent — прирост: значение добавляется к completion_percent_
  addCommit(Commit(author, percent, currentDate()));
}

void Task::addCommit(const Commit& commit) {
  if (commit.percent() <= 0) {
    throw std::invalid_argument("percent must be positive");
  }
  if (commit.percent() > 100 - completion_percent_) {
    throw std::out_of_range("task completion exceeds 100 percent");
  }
  history_.push_back(commit);
  completion_percent_ += commit.percent();
}

}
