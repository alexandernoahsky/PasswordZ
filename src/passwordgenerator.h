#pragma once

#include <QString>
#include <QStringList>

class QRandomGenerator;

struct PasswordOptions
{
    int length = 20;
    bool uppercase = true;
    bool lowercase = true;
    bool digits = true;
    bool symbols = true;
    bool avoidAmbiguous = false;  // drop look-alikes such as I, l, 1, O, 0
    bool requireEachType = true;  // at least one character from every enabled set
    QString excluded;             // characters the user never wants
};

enum class Strength { Weak, Fair, Strong, VeryStrong };

struct GenerationResult
{
    QString password;
    QString error;      // non-empty when generation failed
    double entropyBits = 0.0;

    bool ok() const { return error.isEmpty(); }
};

class PasswordGenerator
{
public:
    static constexpr int MinLength = 4;
    static constexpr int MaxLength = 256;

    // Uses the operating system's cryptographically secure RNG by default.
    explicit PasswordGenerator(QRandomGenerator *rng = nullptr);

    GenerationResult generate(const PasswordOptions &options) const;

    // Enabled character sets after exclusions; empty sets are dropped.
    static QStringList characterSets(const PasswordOptions &options);

    static double entropyBits(qsizetype poolSize, int length);
    static Strength strengthFor(double entropyBits);
    static QString strengthLabel(Strength strength);

private:
    QChar pick(const QString &set) const;

    QRandomGenerator *m_rng;
};
