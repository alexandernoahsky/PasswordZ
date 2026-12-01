#include "passwordgenerator.h"

#include <QRandomGenerator>

#include <cmath>
#include <utility>

namespace {

const QString kUppercase = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
const QString kLowercase = QStringLiteral("abcdefghijklmnopqrstuvwxyz");
const QString kDigits    = QStringLiteral("0123456789");
const QString kSymbols   = QStringLiteral("!@#$%^&*()-_=+[]{};:,.?/~");
const QString kAmbiguous = QStringLiteral("Il1O0o|`'\"");

QString filtered(const QString &set, const PasswordOptions &options)
{
    QString out;
    out.reserve(set.size());
    for (const QChar c : set) {
        if (options.excluded.contains(c))
            continue;
        if (options.avoidAmbiguous && kAmbiguous.contains(c))
            continue;
        out.append(c);
    }
    return out;
}

} // namespace

PasswordGenerator::PasswordGenerator(QRandomGenerator *rng)
    : m_rng(rng ? rng : QRandomGenerator::system())
{
}

QStringList PasswordGenerator::characterSets(const PasswordOptions &options)
{
    QStringList sets;
    const std::pair<bool, const QString *> candidates[] = {
        {options.uppercase, &kUppercase},
        {options.lowercase, &kLowercase},
        {options.digits, &kDigits},
        {options.symbols, &kSymbols},
    };
    for (const auto &[enabled, set] : candidates) {
        if (!enabled)
            continue;
        QString usable = filtered(*set, options);
        if (!usable.isEmpty())
            sets.append(std::move(usable));
    }
    return sets;
}

QChar PasswordGenerator::pick(const QString &set) const
{
    // bounded() is uniform (no modulo bias).
    return set.at(m_rng->bounded(quint32(set.size())));
}

GenerationResult PasswordGenerator::generate(const PasswordOptions &options) const
{
    GenerationResult result;

    if (options.length < MinLength || options.length > MaxLength) {
        result.error = QStringLiteral("Length must be between %1 and %2.").arg(MinLength).arg(MaxLength);
        return result;
    }

    const QStringList sets = characterSets(options);
    if (sets.isEmpty()) {
        result.error = QStringLiteral("Select at least one character type.");
        return result;
    }
    if (options.requireEachType && options.length < sets.size()) {
        result.error = QStringLiteral("Length is too short to include every selected character type.");
        return result;
    }

    const QString pool = sets.join(QString());
    QString password;
    password.reserve(options.length);

    if (options.requireEachType) {
        for (const QString &set : sets)
            password.append(pick(set));
    }
    while (password.size() < options.length)
        password.append(pick(pool));

    // Fisher-Yates shuffle so the guaranteed characters are not at fixed positions.
    for (qsizetype i = password.size() - 1; i > 0; --i) {
        const qsizetype j = m_rng->bounded(quint32(i + 1));
        std::swap(password[i], password[j]);
    }

    result.password = std::move(password);
    result.entropyBits = entropyBits(pool.size(), options.length);
    return result;
}

double PasswordGenerator::entropyBits(qsizetype poolSize, int length)
{
    if (poolSize <= 1 || length <= 0)
        return 0.0;
    return length * std::log2(double(poolSize));
}

Strength PasswordGenerator::strengthFor(double bits)
{
    if (bits < 50)
        return Strength::Weak;
    if (bits < 75)
        return Strength::Fair;
    if (bits < 110)
        return Strength::Strong;
    return Strength::VeryStrong;
}

QString PasswordGenerator::strengthLabel(Strength strength)
{
    switch (strength) {
    case Strength::Weak:       return QStringLiteral("Weak");
    case Strength::Fair:       return QStringLiteral("Fair");
    case Strength::Strong:     return QStringLiteral("Strong");
    case Strength::VeryStrong: return QStringLiteral("Very strong");
    }
    return {};
}
