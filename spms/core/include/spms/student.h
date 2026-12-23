#ifndef SPMS_CORE_STUDENT_H_
#define SPMS_CORE_STUDENT_H_

#include <iostream>
#include <string>

namespace spms {

class Student {
 public:
  Student(const std::string& first_name, const std::string& last_name,
          const std::string& patronymic, int age, const std::string& group);
  const std::string& first_name() const;
  const std::string& last_name() const;
  const std::string& patronymic() const;
  int age() const;
  const std::string& group() const;
  int grade() const;
  void setGrade(int grade);
  bool matches(const std::string& id) const;
  std::string full_name() const;

 private:
  std::string first_name_;
  std::string last_name_;
  std::string patronymic_;
  int age_;
  std::string group_;
  int grade_;
};

std::ostream& operator<<(std::ostream& os, const Student& student);

}

#endif
