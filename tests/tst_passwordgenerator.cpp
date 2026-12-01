#include "passwordgenerator.h"

#include <QRandomGenerator>
#include <QSet>
#include <QTest>

class TestPasswordGenerator : public QObject
{
    Q_OBJECT

private:
    static bool containsAny(const QString &text, const QString &chars)
    {
        for (const QChar c : chars)
            if (text.contains(c))
                return true;
        return false;
    }

private slots:
    void respectsLength_data()
    {
        QTest::addColumn<int>("length");
        QTest::newRow("min") << PasswordGenerator::MinLength;
        QTest::newRow("typical") << 20;
        QTest::newRow("max") << PasswordGenerator::MaxLength;
    }

    void respectsLength()
    {
        QFETCH(int, length);
        PasswordOptions o;
        o.length = length;
        const GenerationResult r = PasswordGenerator().generate(o);
        QVERIFY(r.ok());
        QCOMPARE(r.password.size(), length);
    }

    void rejectsOutOfRangeLength()
    {
        PasswordOptions o;
        o.length = PasswordGenerator::MinLength - 1;
        QVERIFY(!PasswordGenerator().generate(o).ok());
        o.length = PasswordGenerator::MaxLength + 1;
        QVERIFY(!PasswordGenerator().generate(o).ok());
    }

    void rejectsNoCharacterTypes()
    {
        PasswordOptions o;
        o.uppercase = o.lowercase = o.digits = o.symbols = false;
        const GenerationResult r = PasswordGenerator().generate(o);
        QVERIFY(!r.ok());
        QVERIFY(r.password.isEmpty());
    }

    void onlyUsesEnabledTypes()
    {
        PasswordOptions o;
        o.uppercase = false;
        o.symbols = false;
        o.length = 200;
        const QString p = PasswordGenerator().generate(o).password;
        for (const QChar c : p)
            QVERIFY2(c.isLower() || c.isDigit(), qPrintable(QString(c)));
    }

    void optionsCanBeReEnabled()
    {
        // Regression: toggling a type off and back on must restore it.
        PasswordOptions o;
        o.length = 200;
        o.uppercase = false;
        QVERIFY(!containsAny(PasswordGenerator().generate(o).password, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
        o.uppercase = true;
        QVERIFY(containsAny(PasswordGenerator().generate(o).password, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
    }

    void honoursExcludedCharacters()
    {
        PasswordOptions o;
        o.length = 256;
        o.excluded = QStringLiteral("aeiouAEIOU0!");
        const QString p = PasswordGenerator().generate(o).password;
        QVERIFY(!containsAny(p, o.excluded));
    }

    void avoidsAmbiguousCharacters()
    {
        PasswordOptions o;
        o.length = 256;
        o.avoidAmbiguous = true;
        QVERIFY(!containsAny(PasswordGenerator().generate(o).password, "Il1O0o"));
    }

    void includesEachSelectedType()
    {
        PasswordOptions o;
        o.length = PasswordGenerator::MinLength; // tightest case: one slot per type
        for (int i = 0; i < 500; ++i) {
            const QString p = PasswordGenerator().generate(o).password;
            QVERIFY(containsAny(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
            QVERIFY(containsAny(p, "abcdefghijklmnopqrstuvwxyz"));
            QVERIFY(containsAny(p, "0123456789"));
            QVERIFY(containsAny(p, "!@#$%^&*()-_=+[]{};:,.?/~"));
        }
    }

    void rejectsLengthShorterThanRequiredTypes()
    {
        PasswordOptions o;
        o.length = 3;
        QVERIFY(!PasswordGenerator().generate(o).ok());
    }

    void typeDroppedWhenFullyExcluded()
    {
        PasswordOptions o;
        o.digits = true;
        o.excluded = QStringLiteral("0123456789");
        QCOMPARE(PasswordGenerator::characterSets(o).size(), 3);
        QVERIFY(PasswordGenerator().generate(o).ok());
    }

    void passwordsAreUnique()
    {
        PasswordOptions o;
        QSet<QString> seen;
        for (int i = 0; i < 1000; ++i)
            seen.insert(PasswordGenerator().generate(o).password);
        QCOMPARE(seen.size(), 1000);
    }

    void distributionIsRoughlyUniform()
    {
        // Seeded generator keeps this deterministic.
        QRandomGenerator rng(12345);
        PasswordOptions o;
        o.uppercase = o.symbols = false;
        o.lowercase = false;
        o.requireEachType = false;
        o.length = PasswordGenerator::MaxLength;

        QHash<QChar, int> counts;
        const PasswordGenerator gen(&rng);
        for (int i = 0; i < 400; ++i)
            for (const QChar c : gen.generate(o).password)
                ++counts[c];

        const double expected = 400.0 * PasswordGenerator::MaxLength / 10;
        QCOMPARE(counts.size(), 10);
        for (auto it = counts.cbegin(); it != counts.cend(); ++it)
            QVERIFY2(qAbs(it.value() - expected) < expected * 0.05, qPrintable(QString(it.key())));
    }

    void entropyAndStrength()
    {
        QCOMPARE(PasswordGenerator::entropyBits(64, 10), 60.0);
        QCOMPARE(PasswordGenerator::entropyBits(1, 10), 0.0);
        QCOMPARE(PasswordGenerator::strengthFor(40), Strength::Weak);
        QCOMPARE(PasswordGenerator::strengthFor(60), Strength::Fair);
        QCOMPARE(PasswordGenerator::strengthFor(90), Strength::Strong);
        QCOMPARE(PasswordGenerator::strengthFor(130), Strength::VeryStrong);
    }
};

QTEST_GUILESS_MAIN(TestPasswordGenerator)
#include "tst_passwordgenerator.moc"
