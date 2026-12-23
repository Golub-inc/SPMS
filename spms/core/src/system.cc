#include "spms/system.h"

#include <cstdio>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// File format (one value per line):
// SPMS
// 1
// <students_count>
// per student: first_name, last_name, patronymic, age, group, grade
// <projects_count>
// per project: theme, description, curator, start_date, date_of_end
// per project: <tasks_count>
// per task: name, description, <commits_count>
// per commit: author, percent, date
// <teams_count>
// per team: name, project_index, captain_index, members_count
// per team: member_index (one per line)
namespace spms {
namespace {

const std::string FILE_SIGNATURE = "SPMS";
const int FILE_VERSION = 1;

std::string readLine(std::ifstream& input, const std::string& description) {
  std::string line;
  if (!std::getline(input, line)) {
    throw std::runtime_error("unexpected end of save file: " + description);
  }
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
  return line;
}

int parseInt(const std::string& line, const std::string& description) {
  try {
    std::size_t pos = 0;
    int value = std::stoi(line, &pos);
    if (pos != line.size()) {
      throw std::invalid_argument("trailing characters");
    }
    return value;
  } catch (const std::exception&) {
    throw std::runtime_error("invalid integer for " + description + ": " +
                             line);
  }
}

int readCount(std::ifstream& input, const std::string& description) {
  int value = parseInt(readLine(input, description), description);
  if (value < 0) {
    throw std::runtime_error("negative count for " + description);
  }
  return value;
}

int indexOfStudent(const std::vector<std::unique_ptr<Student>>& students,
                   const Student* student) {
  for (int i = 0; i < static_cast<int>(students.size()); ++i) {
    if (students[i].get() == student) {
      return i;
    }
  }
  throw std::logic_error("student not found in system");
}

int indexOfProject(const std::vector<std::unique_ptr<Project>>& projects,
                   const Project* project) {
  for (int i = 0; i < static_cast<int>(projects.size()); ++i) {
    if (projects[i].get() == project) {
      return i;
    }
  }
  throw std::logic_error("project not found in system");
}

bool containsIndex(const std::vector<int>& indices, int value) {
  for (int index : indices) {
    if (index == value) {
      return true;
    }
  }
  return false;
}

bool isMember(const Team& team, const Student* student) {
  for (Student* member : team.members()) {
    if (member == student) {
      return true;
    }
  }
  return false;
}

}

Student* System::addStudent(const std::string& first_name,
                            const std::string& last_name,
                            const std::string& patronymic, int age,
                            const std::string& group) {
  std::unique_ptr<Student> student =
      std::make_unique<Student>(first_name, last_name, patronymic, age, group);
  Student* raw = student.get();
  students_.push_back(std::move(student));
  return raw;
}

Project* System::addProject(const std::string& theme,
                            const std::string& description,
                            const std::string& curator,
                            const std::string& start_date) {
  std::unique_ptr<Project> project =
      std::make_unique<Project>(theme, description, curator, start_date);
  Project* raw = project.get();
  projects_.push_back(std::move(project));
  return raw;
}

Team* System::addTeam(const std::string& name, Project* project,
                      Student* captain) {
  if (project == nullptr) {
    throw std::invalid_argument("project must not be null");
  }
  if (captain == nullptr) {
    throw std::invalid_argument("captain must not be null");
  }
  try {
    indexOfProject(projects_, project);
  } catch (const std::logic_error&) {
    throw std::invalid_argument("project does not belong to system");
  }
  try {
    indexOfStudent(students_, captain);
  } catch (const std::logic_error&) {
    throw std::invalid_argument("captain does not belong to system");
  }
  std::unique_ptr<Team> team = std::make_unique<Team>(name, project, captain);
  Team* raw = team.get();
  teams_.push_back(std::move(team));
  return raw;
}

Student* System::student_at(int index) {
  if (index < 0 || index >= static_cast<int>(students_.size())) {
    throw std::out_of_range("student index out of range");
  }
  return students_[index].get();
}

const Student* System::student_at(int index) const {
  if (index < 0 || index >= static_cast<int>(students_.size())) {
    throw std::out_of_range("student index out of range");
  }
  return students_[index].get();
}

Project* System::project_at(int index) {
  if (index < 0 || index >= static_cast<int>(projects_.size())) {
    throw std::out_of_range("project index out of range");
  }
  return projects_[index].get();
}

const Project* System::project_at(int index) const {
  if (index < 0 || index >= static_cast<int>(projects_.size())) {
    throw std::out_of_range("project index out of range");
  }
  return projects_[index].get();
}

Team* System::team_at(int index) {
  if (index < 0 || index >= static_cast<int>(teams_.size())) {
    throw std::out_of_range("team index out of range");
  }
  return teams_[index].get();
}

const Team* System::team_at(int index) const {
  if (index < 0 || index >= static_cast<int>(teams_.size())) {
    throw std::out_of_range("team index out of range");
  }
  return teams_[index].get();
}

int System::students_count() const {
  return static_cast<int>(students_.size());
}

int System::projects_count() const {
  return static_cast<int>(projects_.size());
}

int System::teams_count() const { return static_cast<int>(teams_.size()); }

void System::removeStudent(int index) {
  // Cascade: clean links, delete captain teams, then erase student.
  Student* student = student_at(index);
  for (int i = teams_count() - 1; i >= 0; --i) {
    if (teams_[i]->captain() != student && isMember(*teams_[i], student)) {
      teams_[i]->removeMember(student);
    }
  }
  for (int i = teams_count() - 1; i >= 0; --i) {
    if (teams_[i]->captain() == student) {
      teams_.erase(teams_.begin() + i);
    }
  }
  students_.erase(students_.begin() + index);
}

void System::removeProject(int index) {
  // Cascade: delete referencing teams, then erase the project.
  Project* project = project_at(index);
  for (int i = teams_count() - 1; i >= 0; --i) {
    if (teams_[i]->project() == project) {
      teams_.erase(teams_.begin() + i);
    }
  }
  projects_.erase(projects_.begin() + index);
}

void System::removeTeam(int index) {
  team_at(index);
  teams_.erase(teams_.begin() + index);
}

void System::save(const std::string& path) const {
  std::string tmp_path = path + ".tmp";
  std::ofstream output(tmp_path);
  if (!output) {
    throw std::runtime_error("cannot open temporary save file: " + tmp_path);
  }
  output << FILE_SIGNATURE << "\n";
  output << FILE_VERSION << "\n";
  output << students_.size() << "\n";
  for (const std::unique_ptr<Student>& student : students_) {
    output << student->first_name() << "\n";
    output << student->last_name() << "\n";
    output << student->patronymic() << "\n";
    output << student->age() << "\n";
    output << student->group() << "\n";
    output << student->grade() << "\n";
  }
  output << projects_.size() << "\n";
  for (const std::unique_ptr<Project>& project : projects_) {
    output << project->theme() << "\n";
    output << project->description() << "\n";
    output << project->curator() << "\n";
    output << project->start_date() << "\n";
    output << project->date_of_end() << "\n";
    output << project->tasks().size() << "\n";
    for (const Task& task : project->tasks()) {
      output << task.name() << "\n";
      output << task.description() << "\n";
      output << task.history().size() << "\n";
      for (const Commit& commit : task.history()) {
        output << commit.author() << "\n";
        output << commit.percent() << "\n";
        output << commit.date() << "\n";
      }
    }
  }
  output << teams_.size() << "\n";
  for (const std::unique_ptr<Team>& team : teams_) {
    output << team->name() << "\n";
    output << indexOfProject(projects_, team->project()) << "\n";
    output << indexOfStudent(students_, team->captain()) << "\n";
    output << team->members().size() << "\n";
    for (Student* member : team->members()) {
      output << indexOfStudent(students_, member) << "\n";
    }
  }
  output.flush();
  if (!output) {
    throw std::runtime_error("failed to write save file: " + tmp_path);
  }
  output.close();
  if (!output) {
    throw std::runtime_error("failed to write save file: " + tmp_path);
  }
  if (std::rename(tmp_path.c_str(), path.c_str()) != 0) {
    std::string backup_path = path + ".bak";
    if (std::rename(path.c_str(), backup_path.c_str()) != 0) {
      throw std::runtime_error("cannot replace save file: " + path +
                               ", new data kept in: " + tmp_path);
    }
    if (std::rename(tmp_path.c_str(), path.c_str()) != 0) {
      std::rename(backup_path.c_str(), path.c_str());
      throw std::runtime_error("cannot replace save file: " + path +
                               ", new data kept in: " + tmp_path);
    }
    std::remove(backup_path.c_str());
  }
}

void System::load(const std::string& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("cannot open save file: " + path);
  }
  try {
    std::vector<std::unique_ptr<Student>> new_students;
    std::vector<std::unique_ptr<Project>> new_projects;
    std::vector<std::unique_ptr<Team>> new_teams;
    std::string signature = readLine(input, "signature");
    if (signature != FILE_SIGNATURE) {
      throw std::runtime_error("invalid save file signature");
    }
    int version = parseInt(readLine(input, "version"), "version");
    if (version != FILE_VERSION) {
      throw std::runtime_error("unsupported save file version: " +
                               std::to_string(version));
    }
    int students_total = readCount(input, "students count");
    for (int i = 0; i < students_total; ++i) {
      std::string first_name = readLine(input, "student first name");
      std::string last_name = readLine(input, "student last name");
      std::string patronymic = readLine(input, "student patronymic");
      int age = parseInt(readLine(input, "student age"), "student age");
      std::string group = readLine(input, "student group");
      int grade = parseInt(readLine(input, "student grade"), "student grade");
      std::unique_ptr<Student> student = std::make_unique<Student>(
          first_name, last_name, patronymic, age, group);
      student->setGrade(grade);
      new_students.push_back(std::move(student));
    }
    int projects_total = readCount(input, "projects count");
    for (int i = 0; i < projects_total; ++i) {
      std::string theme = readLine(input, "project theme");
      std::string description = readLine(input, "project description");
      std::string curator = readLine(input, "project curator");
      std::string start_date = readLine(input, "project start date");
      std::string date_of_end = readLine(input, "project end date");
      std::unique_ptr<Project> project =
          std::make_unique<Project>(theme, description, curator, start_date);
      int tasks_total = readCount(input, "tasks count");
      for (int t = 0; t < tasks_total; ++t) {
        std::string task_name = readLine(input, "task name");
        std::string task_description = readLine(input, "task description");
        project->addTask(task_name, task_description);
        int task_index = static_cast<int>(project->tasks().size()) - 1;
        int commits_total = readCount(input, "commits count");
        for (int c = 0; c < commits_total; ++c) {
          std::string author = readLine(input, "commit author");
          int percent =
              parseInt(readLine(input, "commit percent"), "commit percent");
          std::string date = readLine(input, "commit date");
          project->addCommit(task_index, Commit(author, percent, date));
        }
      }
      if (!date_of_end.empty()) {
        project->endProject(date_of_end);
      }
      new_projects.push_back(std::move(project));
    }
    int teams_total = readCount(input, "teams count");
    for (int i = 0; i < teams_total; ++i) {
      std::string name = readLine(input, "team name");
      int project_index =
          parseInt(readLine(input, "team project index"), "team project index");
      int captain_index =
          parseInt(readLine(input, "team captain index"), "team captain index");
      int members_total = readCount(input, "team members count");
      std::vector<int> member_indices;
      for (int m = 0; m < members_total; ++m) {
        int member_index =
            parseInt(readLine(input, "team member index"), "team member index");
        member_indices.push_back(member_index);
      }
      if (project_index < 0 ||
          project_index >= static_cast<int>(new_projects.size())) {
        throw std::runtime_error("invalid project index in save file");
      }
      if (captain_index < 0 ||
          captain_index >= static_cast<int>(new_students.size())) {
        throw std::runtime_error("invalid captain index in save file");
      }
      for (int member_index : member_indices) {
        if (member_index < 0 ||
            member_index >= static_cast<int>(new_students.size())) {
          throw std::runtime_error("invalid member index in save file");
        }
      }
      if (!containsIndex(member_indices, captain_index)) {
        throw std::runtime_error("captain is not a team member in save file");
      }
      Project* project = new_projects[project_index].get();
      Student* captain = new_students[captain_index].get();
      std::unique_ptr<Team> team =
          std::make_unique<Team>(name, project, captain);
      for (int member_index : member_indices) {
        Student* member = new_students[member_index].get();
        if (member != captain) {
          team->addMember(member);
        }
      }
      new_teams.push_back(std::move(team));
    }
    std::string extra;
    while (std::getline(input, extra)) {
      if (!extra.empty() && extra != "\r") {
        throw std::runtime_error("unexpected data at end of save file");
      }
    }
    students_ = std::move(new_students);
    projects_ = std::move(new_projects);
    teams_ = std::move(new_teams);
  } catch (const std::runtime_error&) {
    throw;
  } catch (const std::exception& e) {
    throw std::runtime_error(std::string("failed to load save file: ") +
                             e.what());
  }
}

}
