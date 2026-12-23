#include "main_window.h"

#include "spms/commit.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int parseIntValue(const std::string& value) {
  try {
    std::size_t pos = 0;
    int result = std::stoi(value, &pos);
    if (pos != value.size()) {
      throw std::invalid_argument("trailing characters");
    }
    return result;
  } catch (const std::exception&) {
    throw std::invalid_argument("invalid integer: " + value);
  }
}

void requireArgCount(const std::vector<std::string>& args, int expected,
                     const std::string& command) {
  if (static_cast<int>(args.size()) != expected) {
    throw std::invalid_argument(command + ": expected " +
                                std::to_string(expected) + " arguments, got " +
                                std::to_string(args.size()));
  }
}

void requireSingleLine(const std::string& value, const std::string& field) {
  if (value.find('\n') != std::string::npos ||
      value.find('\r') != std::string::npos) {
    throw std::invalid_argument(field + " must not contain line breaks");
  }
}

bool isCreationCommand(const std::string& command) {
  return command == "addStudent" || command == "addProject" ||
         command == "addTask" || command == "addTeam" ||
         command == "addMember" || command == "removeMember" ||
         command == "setCaptain" || command == "removeStudent" ||
         command == "removeProject" || command == "removeTeam";
}

bool isUserCommand(const std::string& command) {
  return command == "commit" || command == "rate" ||
         command == "teamStats" || command == "studentStats" ||
         command == "history" || command == "list" || command == "help";
}

bool isMutatingCommand(const std::string& command) {
  return isCreationCommand(command) || command == "commit" ||
         command == "rate";
}

int studentIndexOf(const spms::System& system, const spms::Student* student) {
  for (int i = 0; i < system.students_count(); ++i) {
    if (system.student_at(i) == student) {
      return i;
    }
  }
  return -1;
}

int projectIndexOf(const spms::System& system, const spms::Project* project) {
  for (int i = 0; i < system.projects_count(); ++i) {
    if (system.project_at(i) == project) {
      return i;
    }
  }
  return -1;
}

int teamIndexOf(const spms::System& system, const spms::Team* team) {
  for (int i = 0; i < system.teams_count(); ++i) {
    if (system.team_at(i) == team) {
      return i;
    }
  }
  return -1;
}

spms::Student* findStudentById(spms::System& system, const std::string& id) {
  spms::Student* found = nullptr;
  int matches_count = 0;
  for (int i = 0; i < system.students_count(); ++i) {
    spms::Student* student = system.student_at(i);
    if (student->matches(id)) {
      ++matches_count;
      found = student;
    }
  }
  if (matches_count == 0) {
    throw std::invalid_argument("student not found: " + id);
  }
  if (matches_count > 1) {
    throw std::invalid_argument("ambiguous student id: " + id);
  }
  return found;
}

spms::Project* findProjectByTheme(spms::System& system,
                                  const std::string& theme) {
  spms::Project* found = nullptr;
  int matches_count = 0;
  for (int i = 0; i < system.projects_count(); ++i) {
    spms::Project* project = system.project_at(i);
    if (project->theme() == theme) {
      ++matches_count;
      found = project;
    }
  }
  if (matches_count == 0) {
    throw std::invalid_argument("project not found: " + theme);
  }
  if (matches_count > 1) {
    throw std::invalid_argument("ambiguous project theme: " + theme);
  }
  return found;
}

spms::Team* findTeamByName(spms::System& system, const std::string& name) {
  spms::Team* found = nullptr;
  int matches_count = 0;
  for (int i = 0; i < system.teams_count(); ++i) {
    spms::Team* team = system.team_at(i);
    if (team->name() == name) {
      ++matches_count;
      found = team;
    }
  }
  if (matches_count == 0) {
    throw std::invalid_argument("team not found: " + name);
  }
  if (matches_count > 1) {
    throw std::invalid_argument("ambiguous team name: " + name);
  }
  return found;
}

int findTaskIndex(const spms::Project* project, const std::string& task_name) {
  int found = -1;
  int matches_count = 0;
  for (int i = 0; i < static_cast<int>(project->tasks().size()); ++i) {
    if (project->tasks()[i].name() == task_name) {
      ++matches_count;
      found = i;
    }
  }
  if (matches_count == 0) {
    throw std::invalid_argument("task not found: " + task_name);
  }
  if (matches_count > 1) {
    throw std::invalid_argument("ambiguous task name: " + task_name);
  }
  return found;
}

spms::Student* findMemberById(spms::Team* team, const std::string& id) {
  spms::Student* found = nullptr;
  int matches_count = 0;
  for (spms::Student* member : team->members()) {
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
  return found;
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      save_path_((QCoreApplication::applicationDirPath() + "/spms_save.txt")
                     .toStdString()),
      current_command_("addStudent"),
      load_failed_(false),
      output_(nullptr),
      input_(nullptr),
      mode_combo_(nullptr),
      command_panel_(nullptr),
      command_layout_(nullptr) {
  setWindowTitle("SPMS");
  resize(1100, 650);
  QWidget* central = new QWidget(this);
  setCentralWidget(central);
  QVBoxLayout* main_layout = new QVBoxLayout(central);
  QHBoxLayout* top_layout = new QHBoxLayout();
  mode_combo_ = new QComboBox(central);
  mode_combo_->addItem("Creation");
  mode_combo_->addItem("User");
  QPushButton* save_button = new QPushButton("Save", central);
  QPushButton* load_button = new QPushButton("Load", central);
  top_layout->addWidget(mode_combo_);
  top_layout->addWidget(save_button);
  top_layout->addWidget(load_button);
  top_layout->addStretch(1);
  main_layout->addLayout(top_layout);
  QHBoxLayout* middle_layout = new QHBoxLayout();
  command_panel_ = new QWidget(central);
  command_layout_ = new QVBoxLayout(command_panel_);
  middle_layout->addWidget(command_panel_);
  output_ = new QPlainTextEdit(central);
  output_->setReadOnly(true);
  QFont output_font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
  output_font.setPointSize(10);
  output_->setFont(output_font);
  output_->setLineWrapMode(QPlainTextEdit::NoWrap);
  output_->setMaximumBlockCount(5000);
  middle_layout->addWidget(output_, 1);
  main_layout->addLayout(middle_layout, 1);
  QHBoxLayout* bottom_layout = new QHBoxLayout();
  input_ = new QLineEdit(central);
  QPushButton* send_button = new QPushButton("Send", central);
  bottom_layout->addWidget(input_, 1);
  bottom_layout->addWidget(send_button);
  main_layout->addLayout(bottom_layout);
  setStyleSheet(
      "QMainWindow { background-color: #2b2b2b; color: #ffffff; }"
      "QWidget { background-color: #2b2b2b; color: #ffffff; }"
      "QPlainTextEdit { background-color: #2b2b2b; color: #ffffff; "
      "selection-background-color: #4FC3F7; selection-color: #1b1b1b; }"
      "QLineEdit { background-color: #2b2b2b; color: #ffffff; }"
      "QComboBox { background-color: #2b2b2b; color: #ffffff; }"
      "QComboBox QAbstractItemView { background-color: #2b2b2b; color: "
      "#ffffff; }"
      "QPushButton { background-color: #2b2b2b; color: #ffffff; "
      "border: 1px solid #ffffff; padding: 4px; }"
      "QPushButton:hover { background-color: #ffffff; color: #2b2b2b; }"
      "QScrollBar:vertical { background: #232323; width: 10px; margin: 0; }"
      "QScrollBar::handle:vertical { background: #6E6E6E; min-height: 24px; "
      "border-radius: 4px; }"
      "QScrollBar::handle:vertical:hover { background: #4FC3F7; }"
      "QScrollBar:horizontal { background: #232323; height: 10px; margin: 0; }"
      "QScrollBar::handle:horizontal { background: #6E6E6E; min-width: 24px; "
      "border-radius: 4px; }"
      "QScrollBar::handle:horizontal:hover { background: #4FC3F7; }"
      "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
      "QScrollBar::add-page, QScrollBar::sub-page { background: #232323; }");
  connect(mode_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &MainWindow::onModeChanged);
  connect(save_button, &QPushButton::clicked, this, &MainWindow::onSave);
  connect(load_button, &QPushButton::clicked, this, &MainWindow::onLoad);
  connect(send_button, &QPushButton::clicked, this, &MainWindow::onSend);
  connect(input_, &QLineEdit::returnPressed, this, &MainWindow::onSend);
  refreshCommandButtons();
  appendOutput("Save file: " + save_path_, OutputRole::Muted);
  if (!QFile::exists(QString::fromStdString(save_path_))) {
    appendOutput("No save file, starting empty", OutputRole::Muted);
  } else {
    try {
      system_.load(save_path_);
      appendOutput("Loaded: " + save_path_, OutputRole::Success);
    } catch (const std::exception& e) {
      load_failed_ = true;
      appendOutput(std::string("No save loaded: ") + e.what(),
                   OutputRole::Error);
    }
  }
  refreshNameIndex();
  appendOutput(listSystem());
}

void MainWindow::closeEvent(QCloseEvent* event) {
  if (load_failed_) {
    std::cerr << "ERROR: save on close skipped because loading failed\n";
    appendOutput("Save skipped: loading failed, existing save file kept.",
                 OutputRole::Muted);
  } else {
    try {
      system_.save(save_path_);
    } catch (const std::exception& e) {
      std::cerr << "ERROR: " << e.what() << "\n";
      appendOutput(std::string("ERROR: ") + e.what(), OutputRole::Error);
      event->ignore();
      return;
    }
  }
  QMainWindow::closeEvent(event);
}

void MainWindow::appendOutput(const std::string& text, OutputRole role) {
  std::string trimmed = text;
  while (!trimmed.empty() && trimmed.back() == '\n') {
    trimmed.pop_back();
  }
  if (trimmed.empty()) {
    return;
  }
  std::size_t start = 0;
  while (start <= trimmed.size()) {
    std::size_t end = trimmed.find('\n', start);
    if (end == std::string::npos) {
      end = trimmed.size();
    }
    appendSpans(colorizeLine(trimmed.substr(start, end - start), role));
    if (end == trimmed.size()) {
      break;
    }
    start = end + 1;
  }
  output_->ensureCursorVisible();
}

void MainWindow::appendSpans(const std::vector<OutputSpan>& spans) {
  QTextCursor cursor = output_->textCursor();
  cursor.movePosition(QTextCursor::End);
  bool first_line = output_->document()->blockCount() == 1 &&
                    output_->document()->firstBlock().text().isEmpty();
  if (!first_line) {
    cursor.insertBlock();
  }
  for (const OutputSpan& span : spans) {
    QTextCharFormat format;
    format.setForeground(colorFor(span.role));
    cursor.insertText(span.text, format);
  }
  output_->setTextCursor(cursor);
}

QColor MainWindow::colorFor(OutputRole role) const {
  switch (role) {
    case OutputRole::Base:
      return QColor("#FFFFFF");
    case OutputRole::Muted:
      return QColor("#9E9E9E");
    case OutputRole::Ident:
      return QColor("#4FC3F7");
    case OutputRole::Metric:
      return QColor("#FFD54F");
    case OutputRole::Warning:
      return QColor("#FFA726");
    case OutputRole::Error:
      return QColor("#FF8A80");
    case OutputRole::Success:
      return QColor("#81C784");
  }
  return QColor("#FFFFFF");
}

std::vector<OutputSpan> MainWindow::colorizeLine(const std::string& line,
                                                 OutputRole role) const {
  if (role == OutputRole::Muted || role == OutputRole::Warning ||
      role == OutputRole::Error) {
    return {{QString::fromStdString(line), role}};
  }
  auto tokenize = [this](const std::string& text,
                         OutputRole fallback) -> std::vector<OutputSpan> {
    std::vector<OutputSpan> spans;
    auto pushSpan = [&spans](const std::string& part, OutputRole part_role) {
      if (part.empty()) {
        return;
      }
      if (!spans.empty() && spans.back().role == part_role) {
        spans.back().text += QString::fromStdString(part);
      } else {
        spans.push_back({QString::fromStdString(part), part_role});
      }
    };
    auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
    std::size_t i = 0;
    while (i < text.size()) {
      if (i == 0) {
        bool header_done = false;
        const std::string headers[] = {"Students", "Projects", "Teams",
                                       "Team:", "Project:", "History for"};
        for (const std::string& header : headers) {
          if (text.compare(0, header.size(), header) == 0) {
            pushSpan(header, OutputRole::Ident);
            i += header.size();
            header_done = true;
            break;
          }
        }
        if (header_done) {
          continue;
        }
      }
      if (i + 10 <= text.size() && isDigit(text[i]) && isDigit(text[i + 1]) &&
          isDigit(text[i + 2]) && isDigit(text[i + 3]) && text[i + 4] == '-' &&
          isDigit(text[i + 5]) && isDigit(text[i + 6]) && text[i + 7] == '-' &&
          isDigit(text[i + 8]) && isDigit(text[i + 9])) {
        pushSpan(text.substr(i, 10), OutputRole::Muted);
        i += 10;
        continue;
      }
      if (text.compare(i, 6, "(none)") == 0) {
        pushSpan("(none)", OutputRole::Muted);
        i += 6;
        continue;
      }
      if (text[i] == '[') {
        std::size_t j = i + 1;
        while (j < text.size() && isDigit(text[j])) {
          ++j;
        }
        if (j > i + 1 && j < text.size() && text[j] == ']') {
          pushSpan(text.substr(i, j - i + 1), OutputRole::Ident);
          i = j + 1;
          continue;
        }
      }
      bool name_done = false;
      for (const std::string& name : known_names_) {
        if (!name.empty() && i + name.size() <= text.size() &&
            text.compare(i, name.size(), name) == 0) {
          pushSpan(name, OutputRole::Ident);
          i += name.size();
          name_done = true;
          break;
        }
      }
      if (name_done) {
        continue;
      }
      if (isDigit(text[i]) ||
          (text[i] == '+' && i + 1 < text.size() && isDigit(text[i + 1]))) {
        std::size_t j = i;
        if (text[j] == '+') {
          ++j;
        }
        while (j < text.size() && isDigit(text[j])) {
          ++j;
        }
        auto precededBy =
            [&text, i](const std::string& prefix) {
              return i >= prefix.size() &&
                     text.compare(i - prefix.size(), prefix.size(), prefix) ==
                         0;
            };
        bool line_start_ref = i == 0 && j + 1 < text.size() &&
                              text[j] == ':' && text[j + 1] == ' ';
        bool ident_ref = precededBy("project ") || precededBy("team ") ||
                         precededBy("task ") || precededBy("student ");
        bool metric = (j < text.size() && text[j] == '%') ||
                      precededBy("grade ") || precededBy("age ") ||
                      precededBy("percent: ") || precededBy("Commits: ") ||
                      precededBy("Members: ") ||
                      (i > 0 && text[i - 1] == '(');
        OutputRole number_role = fallback;
        if (line_start_ref || ident_ref) {
          number_role = OutputRole::Ident;
        } else if (metric) {
          number_role = OutputRole::Metric;
        }
        pushSpan(text.substr(i, j - i), number_role);
        i = j;
        continue;
      }
      pushSpan(std::string(1, text[i]), fallback);
      ++i;
    }
    return spans;
  };
  if (role == OutputRole::Success) {
    std::size_t split = line.find_first_of("[:");
    if (split == std::string::npos) {
      return {{QString::fromStdString(line), OutputRole::Success}};
    }
    std::vector<OutputSpan> spans;
    if (split > 0) {
      spans.push_back({QString::fromStdString(line.substr(0, split)),
                       OutputRole::Success});
    }
    std::vector<OutputSpan> rest =
        tokenize(line.substr(split), OutputRole::Muted);
    spans.insert(spans.end(), rest.begin(), rest.end());
    return spans;
  }
  return tokenize(line, OutputRole::Base);
}

void MainWindow::refreshNameIndex() {
  known_names_.clear();
  auto addName = [this](const std::string& name) {
    if (name.empty()) {
      return;
    }
    for (const std::string& existing : known_names_) {
      if (existing == name) {
        return;
      }
    }
    known_names_.push_back(name);
  };
  for (int i = 0; i < system_.students_count(); ++i) {
    addName(system_.student_at(i)->full_name());
  }
  for (int i = 0; i < system_.projects_count(); ++i) {
    const spms::Project* project = system_.project_at(i);
    addName(project->theme());
    for (const spms::Task& task : project->tasks()) {
      addName(task.name());
    }
  }
  for (int i = 0; i < system_.teams_count(); ++i) {
    addName(system_.team_at(i)->name());
  }
  std::sort(known_names_.begin(), known_names_.end(),
            [](const std::string& left, const std::string& right) {
              return left.size() > right.size();
            });
}

void MainWindow::onSend() {
  std::string text = input_->text().trimmed().toStdString();
  std::vector<std::string> args;
  if (!text.empty()) {
    QStringList parts = QString::fromStdString(text).split('|');
    for (const QString& part : parts) {
      args.push_back(part.trimmed().toStdString());
    }
  }
  std::ostringstream echo;
  echo << "> " << current_command_;
  for (const std::string& arg : args) {
    echo << " " << arg;
  }
  appendOutput(echo.str(), OutputRole::Muted);
  try {
    std::string result = executeCommand(current_command_, args);
    OutputRole role = OutputRole::Base;
    if (current_command_.compare(0, 6, "remove") == 0) {
      role = OutputRole::Warning;
    } else if (isMutatingCommand(current_command_)) {
      role = OutputRole::Success;
    }
    if (isMutatingCommand(current_command_)) {
      refreshNameIndex();
    }
    appendOutput(result, role);
    if (isMutatingCommand(current_command_)) {
      appendOutput("indices changed - run list", OutputRole::Muted);
    }
  } catch (const std::exception& e) {
    appendOutput(std::string("ERROR: ") + e.what(), OutputRole::Error);
  }
  input_->clear();
  input_->setFocus();
}

void MainWindow::onSave() { saveSystem(); }

void MainWindow::onLoad() { loadSystem(); }

void MainWindow::onModeChanged(int) { refreshCommandButtons(); }

void MainWindow::saveSystem() {
  try {
    system_.save(save_path_);
    load_failed_ = false;
    appendOutput("Saved: " + save_path_, OutputRole::Success);
  } catch (const std::exception& e) {
    appendOutput(std::string("ERROR: ") + e.what(), OutputRole::Error);
  }
}

void MainWindow::loadSystem() {
  try {
    system_.load(save_path_);
    load_failed_ = false;
    refreshNameIndex();
    appendOutput("Loaded: " + save_path_, OutputRole::Success);
    appendOutput(listSystem());
  } catch (const std::exception& e) {
    if (QFile::exists(QString::fromStdString(save_path_))) {
      load_failed_ = true;
    }
    appendOutput(std::string("ERROR: ") + e.what(), OutputRole::Error);
  }
}

void MainWindow::refreshCommandButtons() {
  while (command_layout_->count() > 0) {
    QLayoutItem* item = command_layout_->takeAt(0);
    QWidget* widget = item->widget();
    if (widget != nullptr) {
      delete widget;
    }
    delete item;
  }
  std::vector<std::string> commands;
  if (mode_combo_->currentText() == "User") {
    commands = {"commit",  "rate", "teamStats", "studentStats",
                "history", "list", "help"};
  } else {
    commands = {"addStudent",    "addProject",   "addTask",    "addTeam",
                "addMember",     "removeMember", "setCaptain", "removeStudent",
                "removeProject", "removeTeam"};
  }
  for (const std::string& command : commands) {
    QPushButton* button =
        new QPushButton(QString::fromStdString(command), command_panel_);
    connect(button, &QPushButton::clicked, this,
            [this, command]() { selectCommand(command); });
    command_layout_->addWidget(button);
  }
  command_layout_->addStretch(1);
  if (!commands.empty()) {
    selectCommand(commands.front());
  }
}

void MainWindow::selectCommand(const std::string& command) {
  current_command_ = command;
  input_->setPlaceholderText(QString::fromStdString(hintFor(command)));
  input_->setFocus();
}

std::string MainWindow::hintFor(const std::string& command) const {
  if (command == "addStudent") {
    return "first|last|patronymic|age|group";
  }
  if (command == "addProject") {
    return "theme|description|curator";
  }
  if (command == "addTask") {
    return "project theme|task name|description";
  }
  if (command == "addTeam") {
    return "name|project theme|captain id";
  }
  if (command == "addMember" || command == "removeMember" ||
      command == "setCaptain") {
    return "team name|student id";
  }
  if (command == "removeStudent") {
    return "student id";
  }
  if (command == "removeProject") {
    return "project theme";
  }
  if (command == "removeTeam") {
    return "team name";
  }
  if (command == "commit") {
    return "project theme|task name|student id|percent";
  }
  if (command == "rate") {
    return "team name|id|grade";
  }
  if (command == "teamStats") {
    return "team name";
  }
  if (command == "studentStats" || command == "history") {
    return "team name|student id";
  }
  return "(no arguments)";
}

std::string MainWindow::helpText() const {
  std::ostringstream out;
  out << "Creation:\n";
  out << "addStudent first|last|patronymic|age|group\n";
  out << "addProject theme|description|curator\n";
  out << "addTask project theme|task name|description\n";
  out << "addTeam name|project theme|captain id\n";
  out << "addMember team name|student id\n";
  out << "removeMember team name|student id\n";
  out << "setCaptain team name|student id\n";
  out << "removeStudent student id\n";
  out << "removeProject project theme\n";
  out << "removeTeam team name\n";
  out << "User:\n";
  out << "commit project theme|task name|student id|percent\n";
  out << "rate team name|id|grade\n";
  out << "teamStats team name\n";
  out << "studentStats team name|student id\n";
  out << "history team name|student id\n";
  out << "list\n";
  out << "help\n";
  out << "Address students by id, teams by name, projects and tasks by\n";
  out << "name. Use | as the separator.";
  return out.str();
}

std::string MainWindow::listSystem() const {
  std::ostringstream out;
  out << "Students (" << system_.students_count() << "):\n";
  if (system_.students_count() == 0) {
    out << "(none)\n";
  }
  for (int i = 0; i < system_.students_count(); ++i) {
    out << i << ": " << *system_.student_at(i) << "\n";
  }
  out << "Projects (" << system_.projects_count() << "):\n";
  if (system_.projects_count() == 0) {
    out << "(none)\n";
  }
  for (int i = 0; i < system_.projects_count(); ++i) {
    const spms::Project* project = system_.project_at(i);
    out << i << ": " << project->theme() << " | " << project->curator() << " | "
        << project->start_date() << " | end: "
        << (project->date_of_end().empty() ? std::string("-")
                                           : project->date_of_end())
        << " | " << project->calculatePercent() << "%\n";
    out << "  Description: " << project->description() << "\n";
    for (int t = 0; t < static_cast<int>(project->tasks().size()); ++t) {
      const spms::Task& task = project->tasks()[t];
      out << "  " << t << ": " << task.name() << " | "
          << task.completion_percent() << "% | " << task.description() << "\n";
      for (const spms::Commit& commit : task.history()) {
        out << "    " << commit << "\n";
      }
    }
  }
  out << "Teams (" << system_.teams_count() << "):\n";
  if (system_.teams_count() == 0) {
    out << "(none)";
  }
  for (int i = 0; i < system_.teams_count(); ++i) {
    const spms::Team* team = system_.team_at(i);
    out << i << ": " << team->name() << " | project "
        << projectIndexOf(system_, team->project())
        << " | captain: " << team->captain()->full_name() << " | members:";
    for (spms::Student* member : team->members()) {
      out << " " << studentIndexOf(system_, member) << " ("
          << member->full_name() << ")";
    }
    out << "\n";
  }
  return out.str();
}

std::string MainWindow::executeCommand(const std::string& command,
                                       const std::vector<std::string>& args) {
  if (isCreationCommand(command)) {
    return executeCreationCommand(command, args);
  }
  if (isUserCommand(command)) {
    return executeUserCommand(command, args);
  }
  throw std::invalid_argument("unknown command: " + command);
}

std::string MainWindow::executeCreationCommand(
    const std::string& command, const std::vector<std::string>& args) {
  std::ostringstream out;
  if (command == "addStudent") {
    requireArgCount(args, 5, command);
    requireSingleLine(args[0], "first name");
    requireSingleLine(args[1], "last name");
    requireSingleLine(args[2], "patronymic");
    requireSingleLine(args[4], "group");
    int age = parseIntValue(args[3]);
    spms::Student* student =
        system_.addStudent(args[0], args[1], args[2], age, args[4]);
    out << "Student added [" << system_.students_count() - 1
        << "]: " << *student;
    return out.str();
  }
  if (command == "addProject") {
    requireArgCount(args, 3, command);
    requireSingleLine(args[0], "theme");
    requireSingleLine(args[1], "description");
    requireSingleLine(args[2], "curator");
    spms::Project* project =
        system_.addProject(args[0], args[1], args[2], spms::currentDate());
    out << "Project added [" << system_.projects_count() - 1
        << "]: " << project->theme() << " | " << project->curator() << " | "
        << project->start_date();
    return out.str();
  }
  if (command == "addTask") {
    requireArgCount(args, 3, command);
    requireSingleLine(args[1], "task name");
    requireSingleLine(args[2], "description");
    spms::Project* project = findProjectByTheme(system_, args[0]);
    project->addTask(args[1], args[2]);
    out << "Task added [" << project->tasks().size() - 1 << "] to project "
        << args[0] << ": " << args[1];
    return out.str();
  }
  if (command == "addTeam") {
    requireArgCount(args, 3, command);
    requireSingleLine(args[0], "team name");
    spms::Team* team = system_.addTeam(
        args[0], findProjectByTheme(system_, args[1]),
        findStudentById(system_, args[2]));
    out << "Team added [" << system_.teams_count() - 1 << "]: " << team->name()
        << " | project " << args[1] << " | captain "
        << team->captain()->full_name();
    return out.str();
  }
  if (command == "addMember") {
    requireArgCount(args, 2, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    spms::Student* student = findStudentById(system_, args[1]);
    team->addMember(student);
    out << "Member added to team " << args[0] << ": " << *student;
    return out.str();
  }
  if (command == "removeMember") {
    requireArgCount(args, 2, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    spms::Student* student = findMemberById(team, args[1]);
    team->removeMember(student);
    out << "Member removed from team " << args[0] << ": " << *student;
    return out.str();
  }
  if (command == "setCaptain") {
    requireArgCount(args, 2, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    spms::Student* student = findMemberById(team, args[1]);
    team->changeCaptain(student);
    out << "Captain of team " << args[0]
        << " changed: " << student->full_name();
    return out.str();
  }
  if (command == "removeStudent") {
    requireArgCount(args, 1, command);
    spms::Student* student = findStudentById(system_, args[0]);
    int student_index = studentIndexOf(system_, student);
    int teams_before = system_.teams_count();
    system_.removeStudent(student_index);
    out << "Student removed [" << student_index << "] | teams removed: "
        << teams_before - system_.teams_count();
    return out.str();
  }
  if (command == "removeProject") {
    requireArgCount(args, 1, command);
    spms::Project* project = findProjectByTheme(system_, args[0]);
    int project_index = projectIndexOf(system_, project);
    int teams_before = system_.teams_count();
    system_.removeProject(project_index);
    out << "Project removed [" << project_index << "] | teams removed: "
        << teams_before - system_.teams_count();
    return out.str();
  }
  if (command == "removeTeam") {
    requireArgCount(args, 1, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    int team_index = teamIndexOf(system_, team);
    int teams_before = system_.teams_count();
    system_.removeTeam(team_index);
    out << "Team removed [" << team_index << "] | teams removed: "
        << teams_before - system_.teams_count();
    return out.str();
  }
  return std::string();
}

std::string MainWindow::executeUserCommand(
    const std::string& command, const std::vector<std::string>& args) {
  std::ostringstream out;
  if (command == "commit") {
    requireArgCount(args, 4, command);
    requireSingleLine(args[1], "task name");
    int percent = parseIntValue(args[3]);
    spms::Project* project = findProjectByTheme(system_, args[0]);
    int task_index = findTaskIndex(project, args[1]);
    spms::Student* student = findStudentById(system_, args[2]);
    project->commit(task_index, student->full_name(), percent);
    out << "Commit added to task " << args[1] << " of project " << args[0]
        << ": +" << percent << "% (now "
        << project->tasks()[task_index].completion_percent() << "%)";
    if (project->tasks()[task_index].completion_percent() == 100) {
      out << "\nTask completed: " << args[1] << " 100%";
    }
    return out.str();
  }
  if (command == "rate") {
    requireArgCount(args, 3, command);
    requireSingleLine(args[1], "id");
    int grade = parseIntValue(args[2]);
    spms::Team* team = findTeamByName(system_, args[0]);
    team->rateMember(grade, args[1]);
    out << "Rated in team " << args[0] << ": ";
    for (spms::Student* member : team->members()) {
      if (member->matches(args[1])) {
        out << *member;
      }
    }
    return out.str();
  }
  if (command == "teamStats") {
    requireArgCount(args, 1, command);
    out << findTeamByName(system_, args[0])->teamStatistic();
    return out.str();
  }
  if (command == "studentStats") {
    requireArgCount(args, 2, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    spms::Student* student = findMemberById(team, args[1]);
    out << team->studentStatistic(*student);
    return out.str();
  }
  if (command == "history") {
    requireArgCount(args, 2, command);
    spms::Team* team = findTeamByName(system_, args[0]);
    spms::Student* student = findMemberById(team, args[1]);
    std::vector<spms::Commit> history = team->getCommitHistory(*student);
    if (history.empty()) {
      out << "No commits for " << student->full_name();
      return out.str();
    }
    out << "History for " << student->full_name() << ":\n";
    for (std::size_t i = 0; i < history.size(); ++i) {
      out << history[i];
      if (i + 1 < history.size()) {
        out << "\n";
      }
    }
    return out.str();
  }
  if (command == "list") {
    requireArgCount(args, 0, command);
    return listSystem();
  }
  if (command == "help") {
    requireArgCount(args, 0, command);
    return helpText();
  }
  return std::string();
}
