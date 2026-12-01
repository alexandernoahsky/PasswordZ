#pragma once

#include "passwordgenerator.h"

#include <QMainWindow>

class QCheckBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QSlider;
class QSpinBox;
class SecureClipboard;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void buildUi();
    void loadSettings();
    void saveSettings() const;
    PasswordOptions currentOptions() const;
    void regenerate();
    void copyPassword();
    void updateStrength(const GenerationResult &result);
    void showMessage(const QString &text);

    PasswordGenerator m_generator;
    SecureClipboard *m_clipboard = nullptr;

    QLineEdit *m_output = nullptr;
    QPushButton *m_toggleVisibility = nullptr;
    QProgressBar *m_strengthBar = nullptr;
    QLabel *m_strengthLabel = nullptr;
    QSpinBox *m_length = nullptr;
    QSlider *m_lengthSlider = nullptr;
    QCheckBox *m_uppercase = nullptr;
    QCheckBox *m_lowercase = nullptr;
    QCheckBox *m_digits = nullptr;
    QCheckBox *m_symbols = nullptr;
    QCheckBox *m_avoidAmbiguous = nullptr;
    QCheckBox *m_requireEach = nullptr;
    QLineEdit *m_excluded = nullptr;
    QPushButton *m_copy = nullptr;
};
