#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

// Copies secrets to the system clipboard, asks clipboard managers not to
// record them, and clears the clipboard after a timeout.
class SecureClipboard : public QObject
{
    Q_OBJECT

public:
    explicit SecureClipboard(QObject *parent = nullptr);
    ~SecureClipboard() override;

    void copy(const QString &secret, int clearAfterSeconds);
    void clearIfOwned();

signals:
    void cleared();

private:
    QString m_secret;
    QTimer m_timer;
};
