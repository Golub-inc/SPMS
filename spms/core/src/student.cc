#include "spms/student.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace spms {

Student::Student(const std::string& first_name, const std::string& last_name,
                 const std::string& patronymic, int age,
                 const std::string& group)
    : first_name_(first_name),
      last_name_(last_name),
      patronymic_(patronymic),
      age_(age),
      group_(group),
      grade_(0) {}

const std::string& Student::first_name() const { return first_name_; }

const std::string& Student::last_name() const { return last_name_; }

const std::string& Student::patronymic() const { return patronymic_; }

int Student::age() const { return age_; }

const std::string& Student::group() const { return group_; }

int Student::grade() const { return grade_; }

void Student::setGrade(int grade) {
  if (grade < 0 || grade > 5) {
    throw std::out_of_range("grade must be in range 0..5");
  }
  grade_ = grade;
}

bool Student::matches(const std::string& id) const {
  if (id.empty()) {
    return false;
  }
  return first_name_.find(id) != std::string::npos ||
         last_name_.find(id) != std::string::npos ||
         patronymic_.find(id) != std::string::npos ||
         full_name().find(id) != std::string::npos;
}

std::string Student::full_name() const {
  std::string result = last_name_;
  if (!first_name_.empty()) {
    if (!result.empty()) {
      result += " ";
    }
    result += first_name_;
  }
  if (!patronymic_.empty()) {
    if (!result.empty()) {
      result += " ";
    }
    result += patronymic_;
  }
  return result;
}

std::ostream& operator<<(std::ostream& os, const Student& student) {
  os << student.full_name() << " | " << student.group() << " | age "
     << student.age() << " | grade " << student.grade();
  return os;
}

}
