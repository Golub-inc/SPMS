#include "spms/project.h"

#include <stdexcept>
#include <string>
#include <vector>

namespace spms {

Project::Project(const std::string& theme, const std::string& description,
                 const std::string& curator, const std::string& start_date)
    : theme_(theme),
      description_(description),
      curator_(curator),
      start_date_(start_date) {}

const std::string& Project::theme() const { return theme_; }

const std::string& Project::description() const { return description_; }

const std::string& Project::curator() const { return curator_; }

const std::string& Project::start_date() const { return start_date_; }

const std::string& Project::date_of_end() const { return date_of_end_; }

const std::vector<Task>& Project::tasks() const { return tasks_; }

void Project::addTask(const std::string& name, const std::string& description) {
  tasks_.push_back(Task(name, description));
}

void Project::commit(int task_index, const std::string& author, int percent) {
  if (task_index < 0 || task_index >= static_cast<int>(tasks_.size())) {
    throw std::out_of_range("task index out of range");
  }
  tasks_[task_index].commit(author, percent);
}

void Project::addCommit(int task_index, const Commit& commit) {
  if (task_index < 0 || task_index >= static_cast<int>(tasks_.size())) {
    throw std::out_of_range("task index out of range");
  }
  tasks_[task_index].addCommit(commit);
}

void Project::endProject() { endProject(currentDate()); }

void Project::endProject(const std::string& date) {
  if (!date_of_end_.empty()) {
    throw std::logic_error("project already ended");
  }
  date_of_end_ = date;
}

int Project::calculatePercent() const {
  if (tasks_.empty()) {
    return 0;
  }
  int total = 0;
  for (const Task& task : tasks_) {
    total += task.completion_percent();
  }
  return total / static_cast<int>(tasks_.size());
}

std::vector<Commit> Project::commitsBy(const std::string& author) const {
  std::vector<Commit> result;
  for (const Task& task : tasks_) {
    for (const Commit& commit : task.history()) {
      if (commit.author() == author) {
        result.push_back(commit);
      }
    }
  }
  return result;
}

}
