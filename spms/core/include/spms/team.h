#ifndef SPMS_CORE_TEAM_H_
#define SPMS_CORE_TEAM_H_

#include <string>
#include <vector>

#include "spms/commit.h"

namespace spms {

class Project;
class Student;

class Team {
 public:
  Team(const std::string& name, Project* project, Student* captain);
  const std::string& name() const;
  Project* project() const;
  Student* captain() const;
  const std::vector<Student*>& members() const;
  void addMember(Student* student);
  void removeMember(Student* student);
  void changeCaptain(Student* student);
  void rateMember(int grade, const std::string& id);
  std::string teamStatistic() const;
  std::string studentStatistic(const Student& student) const;
  std::vector<Commit> getCommitHistory(const Student& student) const;

 private:
  std::string name_;
  Project* project_;
  Student* captain_;
  std::vector<Student*> members_;
};

}

#endif
