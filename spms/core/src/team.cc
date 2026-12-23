#include "spms/team.h"

#include "spms/project.h"
#include "spms/student.h"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace spms {

Team::Team(const std::string& name, Project* project, Student* captain)
    : name_(name), project_(project), captain_(captain) {
  if (project_ == nullptr) {
    throw std::invalid_argument("project must not be null");
  }
  if (captain_ == nullptr) {
    throw std::invalid_argument("captain must not be null");
  }
  members_.push_back(captain_);
  // captain ∈ members
}

const std::string& Team::name() const { return name_; }

Project* Team::project() const { return project_; }

Student* Team::captain() const { return captain_; }

const std::vector<Student*>& Team::members() const { return members_; }

void Team::addMember(Student* student) {
  if (student == nullptr) {
    throw std::invalid_argument("student must not be null");
  }
  for (Student* member : members_) {
    if (member == student) {
      throw std::invalid_argument("student is already a team member");
    }
  }
  members_.push_back(student);
}

void Team::removeMember(Student* student) {
  if (student == nullptr) {
    throw std::invalid_argument("student must not be null");
  }
  if (student == captain_) {
    throw std::logic_error("cannot remove team captain");
  }
  for (int i = 0; i < static_cast<int>(members_.size()); ++i) {
    if (members_[i] == student) {
      members_.erase(members_.begin() + i);
      return;
    }
  }
  throw std::invalid_argument("student is not a team member");
}

void Team::changeCaptain(Student* student) {
  if (student == nullptr) {
    throw std::invalid_argument("captain must be a team member");
  }
  for (Student* member : members_) {
    if (member == student) {
      captain_ = student;
      return;
    }
  }
  throw std::invalid_argument("captain must be a team member");
}

void Team::rateMember(int grade, const std::string& id) {
  Student* found = nullptr;
  int matches_count = 0;
  for (Student* member : members_) {
    if (member->matches(id)) {
      ++matches_count;
      found = member;
    }
  }
  if (matches_count == 0) {
    throw std::invalid_argument("student not found: " + id);
  }
  if (matches_count > 1) {
    throw std::invalid_argument("ambiguous student id: " + id);
  }
  found->setGrade(grade);
}

std::string Team::teamStatistic() const {
  std::ostringstream out;
  out << "Team: " << name_ << "\n";
  out << "Project: " << project_->theme() << " ("
      << project_->calculatePercent() << "%)\n";
  out << "Captain: " << *captain_ << "\n";
  out << "Members: " << members_.size() << "\n";
  for (Student* member : members_) {
    out << "- " << *member << "\n";
  }
  return out.str();
}

std::string Team::studentStatistic(const Student& student) const {
  std::vector<Commit> history = getCommitHistory(student);
  int total_percent = 0;
  for (const Commit& commit : history) {
    total_percent += commit.percent();
  }
  std::ostringstream out;
  out << student.full_name() << "\n";
  out << "Commits: " << history.size() << "\n";
  out << "Total percent: " << total_percent << "\n";
  for (const Commit& commit : history) {
    out << commit << "\n";
  }
  return out.str();
}

std::vector<Commit> Team::getCommitHistory(const Student& student) const {
  return project_->commitsBy(student.full_name());
}

}
