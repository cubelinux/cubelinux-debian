#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

class UpdateController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString installedVersion READ installedVersion NOTIFY statusChanged)
    Q_PROPERTY(QString availableVersion READ availableVersion NOTIFY statusChanged)
    Q_PROPERTY(QString errorDetails READ errorDetails NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY statusChanged)
    Q_PROPERTY(bool updateStaged READ updateStaged NOTIFY statusChanged)
    Q_PROPERTY(int progressPercent READ progressPercent NOTIFY statusChanged)

public:
    explicit UpdateController(QObject *parent = nullptr);

    QString statusText() const { return m_statusText; }
    QString installedVersion() const { return m_installedVersion; }
    QString availableVersion() const { return m_availableVersion; }
    QString errorDetails() const { return m_errorDetails; }
    bool busy() const { return m_busy; }
    bool updateAvailable() const { return m_updateAvailable; }
    bool updateStaged() const { return m_updateStaged; }
    int progressPercent() const { return m_progressPercent; }

    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void downloadUpdate();
    Q_INVOKABLE void applyAndReboot();

signals:
    void statusChanged();
    void notificationRequested(const QString &title, const QString &body);

private slots:
    void readOutput();
    void operationFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void processError(QProcess::ProcessError error);

private:
    bool startOperation(const QString &operation, const QString &message,
                        bool automatic = false);
    bool hasUnmeteredConnection() const;
    void scheduleCheck(int milliseconds);
    void handleCheckResult();
    void setError(const QString &detail);
    void readProgressLine(const QString &line);

    QProcess m_process;
    QTimer m_autoCheckTimer;
    QTimer m_meteredRetryTimer;
    QString m_operation;
    QString m_statusText = QStringLiteral("Starting updater…");
    QString m_installedVersion;
    QString m_availableVersion;
    QString m_errorDetails;
    QString m_output;
    QString m_errorOutput;
    QString m_progressBuffer;
    bool m_busy = false;
    bool m_updateAvailable = false;
    bool m_updateStaged = false;
    bool m_automaticOperation = false;
    int m_progressPercent = -1;
};
