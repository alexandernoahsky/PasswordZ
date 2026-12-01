#include "secureclipboard.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>

SecureClipboard::SecureClipboard(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &SecureClipboard::clearIfOwned);
}

SecureClipboard::~SecureClipboard()
{
    clearIfOwned();
}

void SecureClipboard::copy(const QString &secret, int clearAfterSeconds)
{
    auto *mime = new QMimeData;
    mime->setText(secret);
    // Hints that tell clipboard history and sync tools to skip this entry.
    mime->setData(QStringLiteral("x-kde-passwordManagerHint"), QByteArrayLiteral("secret"));
    const QByteArray zeroDword(4, '\0');
    for (const char *format : {"ExcludeClipboardContentFromMonitorProcessing",
                               "CanIncludeInClipboardHistory", "CanUploadToCloudClipboard"}) {
        mime->setData(QStringLiteral("application/x-qt-windows-mime;value=\"%1\"").arg(QLatin1StringView(format)),
                      zeroDword);
    }
    QGuiApplication::clipboard()->setMimeData(mime);

    m_secret = secret;
    m_timer.start(clearAfterSeconds * 1000);
}

void SecureClipboard::clearIfOwned()
{
    m_timer.stop();
    if (m_secret.isEmpty())
        return;

    // Only clear if the user has not copied something else since.
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (clipboard && clipboard->text() == m_secret)
        clipboard->clear();

    m_secret.clear();
    emit cleared();
}
