#include "mainwindow.h"
#include "secureclipboard.h"

#include <QCheckBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
constexpr int kClipboardClearSeconds = 30;
constexpr int kStatusTimeoutMs = 4000;
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_clipboard(new SecureClipboard(this))
{
    buildUi();
    loadSettings();
    regenerate();

    connect(m_clipboard, &SecureClipboard::cleared, this,
            [this] { showMessage(tr("Clipboard cleared.")); });
}

MainWindow::~MainWindow()
{
    saveSettings();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("PasswordZ"));
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setSpacing(12);

    // Output row
    m_output = new QLineEdit(central);
    m_output->setReadOnly(true);
    m_output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_output->setMinimumWidth(380);
    m_output->setAccessibleName(tr("Generated password"));
    // Route every copy through SecureClipboard (history hints + auto-clear).
    m_output->setFocusPolicy(Qt::NoFocus);
    m_output->setContextMenuPolicy(Qt::NoContextMenu);

    m_toggleVisibility = new QPushButton(tr("Hide"), central);
    m_toggleVisibility->setCheckable(true);
    connect(m_toggleVisibility, &QPushButton::toggled, this, [this](bool hidden) {
        m_output->setEchoMode(hidden ? QLineEdit::Password : QLineEdit::Normal);
        m_toggleVisibility->setText(hidden ? tr("Show") : tr("Hide"));
    });

    auto *outputRow = new QHBoxLayout;
    outputRow->addWidget(m_output, 1);
    outputRow->addWidget(m_toggleVisibility);
    root->addLayout(outputRow);

    // Strength
    m_strengthBar = new QProgressBar(central);
    m_strengthBar->setRange(0, 128);
    m_strengthBar->setTextVisible(false);
    m_strengthBar->setMaximumHeight(8);
    m_strengthLabel = new QLabel(central);
    root->addWidget(m_strengthBar);
    root->addWidget(m_strengthLabel);

    // Options
    auto *options = new QGroupBox(tr("Options"), central);
    auto *form = new QFormLayout(options);

    m_length = new QSpinBox(options);
    m_length->setRange(PasswordGenerator::MinLength, PasswordGenerator::MaxLength);
    m_lengthSlider = new QSlider(Qt::Horizontal, options);
    m_lengthSlider->setRange(PasswordGenerator::MinLength, 64);
    connect(m_length, &QSpinBox::valueChanged, m_lengthSlider, &QSlider::setValue);
    connect(m_lengthSlider, &QSlider::valueChanged, m_length, &QSpinBox::setValue);
    auto *lengthRow = new QHBoxLayout;
    lengthRow->addWidget(m_lengthSlider, 1);
    lengthRow->addWidget(m_length);
    form->addRow(tr("Length"), lengthRow);

    m_uppercase = new QCheckBox(tr("Uppercase (A-Z)"), options);
    m_lowercase = new QCheckBox(tr("Lowercase (a-z)"), options);
    m_digits = new QCheckBox(tr("Numbers (0-9)"), options);
    m_symbols = new QCheckBox(tr("Symbols (!@#$...)"), options);
    m_avoidAmbiguous = new QCheckBox(tr("Avoid look-alike characters (I l 1 O 0)"), options);
    m_requireEach = new QCheckBox(tr("Include at least one of each selected type"), options);
    for (QCheckBox *box : {m_uppercase, m_lowercase, m_digits, m_symbols, m_avoidAmbiguous, m_requireEach})
        form->addRow(QString(), box);

    m_excluded = new QLineEdit(options);
    m_excluded->setPlaceholderText(tr("Characters to never use"));
    m_excluded->setMaxLength(128);
    form->addRow(tr("Exclude"), m_excluded);
    root->addWidget(options);

    // Actions
    auto *generate = new QPushButton(tr("Generate"), central);
    generate->setDefault(true);
    m_copy = new QPushButton(tr("Copy"), central);
    auto *actions = new QHBoxLayout;
    actions->addStretch(1);
    actions->addWidget(generate);
    actions->addWidget(m_copy);
    root->addLayout(actions);

    setCentralWidget(central);

    connect(generate, &QPushButton::clicked, this, &MainWindow::regenerate);
    connect(m_copy, &QPushButton::clicked, this, &MainWindow::copyPassword);
    new QShortcut(QKeySequence::Refresh, this, [this] { regenerate(); });
    new QShortcut(QKeySequence::Copy, this, [this] { copyPassword(); });

    // Any option change produces a fresh password immediately.
    connect(m_length, &QSpinBox::valueChanged, this, &MainWindow::regenerate);
    connect(m_excluded, &QLineEdit::textChanged, this, &MainWindow::regenerate);
    for (QCheckBox *box : {m_uppercase, m_lowercase, m_digits, m_symbols, m_avoidAmbiguous, m_requireEach})
        connect(box, &QCheckBox::toggled, this, &MainWindow::regenerate);
}

void MainWindow::loadSettings()
{
    const QSettings s;
    const PasswordOptions defaults;
    const QSignalBlocker blockers[] = {
        QSignalBlocker(m_length), QSignalBlocker(m_lengthSlider), QSignalBlocker(m_uppercase),
        QSignalBlocker(m_lowercase), QSignalBlocker(m_digits), QSignalBlocker(m_symbols),
        QSignalBlocker(m_avoidAmbiguous), QSignalBlocker(m_requireEach), QSignalBlocker(m_excluded),
    };
    m_length->setValue(s.value("length", defaults.length).toInt());
    m_lengthSlider->setValue(m_length->value());
    m_uppercase->setChecked(s.value("uppercase", defaults.uppercase).toBool());
    m_lowercase->setChecked(s.value("lowercase", defaults.lowercase).toBool());
    m_digits->setChecked(s.value("digits", defaults.digits).toBool());
    m_symbols->setChecked(s.value("symbols", defaults.symbols).toBool());
    m_avoidAmbiguous->setChecked(s.value("avoidAmbiguous", defaults.avoidAmbiguous).toBool());
    m_requireEach->setChecked(s.value("requireEachType", defaults.requireEachType).toBool());
    m_excluded->setText(s.value("excluded").toString());
}

void MainWindow::saveSettings() const
{
    // Only preferences are stored, never passwords.
    QSettings s;
    const PasswordOptions o = currentOptions();
    s.setValue("length", o.length);
    s.setValue("uppercase", o.uppercase);
    s.setValue("lowercase", o.lowercase);
    s.setValue("digits", o.digits);
    s.setValue("symbols", o.symbols);
    s.setValue("avoidAmbiguous", o.avoidAmbiguous);
    s.setValue("requireEachType", o.requireEachType);
    s.setValue("excluded", o.excluded);
}

PasswordOptions MainWindow::currentOptions() const
{
    PasswordOptions o;
    o.length = m_length->value();
    o.uppercase = m_uppercase->isChecked();
    o.lowercase = m_lowercase->isChecked();
    o.digits = m_digits->isChecked();
    o.symbols = m_symbols->isChecked();
    o.avoidAmbiguous = m_avoidAmbiguous->isChecked();
    o.requireEachType = m_requireEach->isChecked();
    o.excluded = m_excluded->text();
    return o;
}

void MainWindow::regenerate()
{
    const GenerationResult result = m_generator.generate(currentOptions());

    if (!result.ok()) {
        m_output->clear();
        m_copy->setEnabled(false);
        m_strengthBar->setValue(0);
        m_strengthLabel->setText(result.error);
        return;
    }

    m_output->setText(result.password);
    m_copy->setEnabled(true);
    updateStrength(result);
}

void MainWindow::copyPassword()
{
    const QString password = m_output->text();
    if (password.isEmpty())
        return;
    m_clipboard->copy(password, kClipboardClearSeconds);
    showMessage(tr("Copied. The clipboard will be cleared in %1 seconds.").arg(kClipboardClearSeconds));
}

void MainWindow::updateStrength(const GenerationResult &result)
{
    const Strength strength = PasswordGenerator::strengthFor(result.entropyBits);
    static const char *const colors[] = {"#c0392b", "#d68910", "#28a745", "#1e7e34"};
    m_strengthBar->setValue(qMin(int(result.entropyBits), m_strengthBar->maximum()));
    m_strengthBar->setStyleSheet(
        QStringLiteral("QProgressBar::chunk { background: %1; }").arg(colors[int(strength)]));
    m_strengthLabel->setText(tr("%1 · about %2 bits of entropy")
                                 .arg(PasswordGenerator::strengthLabel(strength))
                                 .arg(qRound(result.entropyBits)));
}

void MainWindow::showMessage(const QString &text)
{
    statusBar()->showMessage(text, kStatusTimeoutMs);
}
