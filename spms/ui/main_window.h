#ifndef SPMS_UI_MAIN_WINDOW_H_
#define SPMS_UI_MAIN_WINDOW_H_

#include <QColor>
#include <QMainWindow>
#include <QString>
#include <string>
#include <vector>

#include "spms/system.h"

class QCloseEvent;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QVBoxLayout;
class QWidget;

enum class OutputRole { Base, Muted, Ident, Metric, Warning, Error, Success };

struct OutputSpan {
  QString text;
  OutputRole role;
};

class MainWindow : public QMainWindow {
  Q_OBJECT
 public:
  explicit MainWindow(QWidget* parent = nullptr);

 protected:
  void closeEvent(QCloseEvent* event) override;

 private slots:
  void onSend();
  void onSave();
  void onLoad();
  void onModeChanged(int index);

 private:
  void appendOutput(const std::string& text,
                    OutputRole role = OutputRole::Base);
  void appendSpans(const std::vector<OutputSpan>& spans);
  std::vector<OutputSpan> colorizeLine(const std::string& line,
                                       OutputRole role) const;
  QColor colorFor(OutputRole role) const;
  void refreshNameIndex();
  std::string executeCommand(const std::string& command,
                             const std::vector<std::string>& args);
  std::string executeCreationCommand(const std::string& command,
                                     const std::vector<std::string>& args);
  std::string executeUserCommand(const std::string& command,
                                 const std::vector<std::string>& args);
  std::string listSystem() const;
  std::string helpText() const;
  std::string hintFor(const std::string& command) const;
  void refreshCommandButtons();
  void selectCommand(const std::string& command);
  void saveSystem();
  void loadSystem();

  spms::System system_;
  std::string save_path_;
  std::string current_command_;
  bool load_failed_;
  QPlainTextEdit* output_;
  QLineEdit* input_;
  QComboBox* mode_combo_;
  QWidget* command_panel_;
  QVBoxLayout* command_layout_;
  std::vector<std::string> known_names_;
};

#endif
