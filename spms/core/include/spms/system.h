#ifndef SPMS_CORE_SYSTEM_H_
#define SPMS_CORE_SYSTEM_H_

#include <memory>
#include <string>
#include <vector>

#include "spms/project.h"
#include "spms/student.h"
#include "spms/team.h"

namespace spms {

class System {
 public:
  Student* addStudent(const std::string& first_name,
                      const std::string& last_name,
                      const std::string& patronymic, int age,
                      const std::string& group);
  Project* addProject(const std::string& theme, const std::string& description,
                      const std::string& curator,
                      const std::string& start_date);
  Team* addTeam(const std::string& name, Project* project, Student* captain);
  Student* student_at(int index);
  const Student* student_at(int index) const;
  Project* project_at(int index);
  const Project* project_at(int index) const;
  Team* team_at(int index);
  const Team* team_at(int index) const;
  int students_count() const;
  int projects_count() const;
  int teams_count() const;
  void removeStudent(int index);
  void removeProject(int index);
  void removeTeam(int index);
  void save(const std::string& path) const;
  void load(const std::string& path);

 private:
  std::vector<std::unique_ptr<Student>> students_;
  std::vector<std::unique_ptr<Project>> projects_;
  std::vector<std::unique_ptr<Team>> teams_;
};

}

#endif
