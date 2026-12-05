#include "updatecontroller.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSet>

namespace {
constexpr auto kHelper = "/usr/libexec/cubelinux-updater-helper";
constexpr int kDailyCheckMs = 24 * 60 * 60 * 1000;
constexpr int kRetryCheckMs = 15 * 60 * 1000;
}

UpdateController::UpdateController(QObject *parent)
    : QObject(parent)
{
    m_process.setProgram(QStringLiteral("/usr/bin/pkexec"));
    connect(&m_process, &QProcess::readyReadStandardOutput,
            this, &UpdateController::readOutput);
    connect(&m_process, &QProcess::readyReadStandardError,
            this, &UpdateController::readOutput);
    connect(&m_process,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, &UpdateController::operationFinished);
    connect(&m_process, &QProcess::errorOccurred,
            this, &UpdateController::processError);
    connect(&m_autoCheckTimer, &QTimer::timeout,
            this, &UpdateController::checkForUpdates);
    m_autoCheckTimer.setSingleShot(true);
    m_meteredRetryTimer.setSingleShot(true);
    m_meteredRetryTimer.setInterval(kRetryCheckMs);
    connect(&m_meteredRetryTimer, &QTimer::timeout, this, [this] {
        if (!m_updateAvailable || m_busy) {
            return;
        }
        if (hasUnmeteredConnection()) {
            startOperation(QStringLiteral("download"),
                           tr("Downloading the update in the background…"), true);
        } else {
            m_meteredRetryTimer.start(kRetryCheckMs);
        }
    });
    QTimer::singleShot(15000, this, &UpdateController::checkForUpdates);
}

void UpdateController::checkForUpdates()
{
    startOperation(QStringLiteral("check"), tr("Checking for updates…"));
}

void UpdateController::downloadUpdate()
{
    if (!m_updateAvailable) {
        return;
    }
    m_meteredRetryTimer.stop();
    startOperation(QStringLiteral("download"), tr("Downloading the update…"));
}

void UpdateController::applyAndReboot()
{
    if (!m_updateStaged) {
        return;
    }
    startOperation(QStringLiteral("apply"), tr("Restarting to install the update…"));
}

bool UpdateController::startOperation(const QString &operation,
                                      const QString &message,
                                      bool automatic)
{
    if (m_process.state() != QProcess::NotRunning) {
        return false;
    }
    m_operation = operation;
    m_automaticOperation = automatic;
    m_output.clear();
    m_errorOutput.clear();
    m_progressBuffer.clear();
    m_errorDetails.clear();
    m_progressPercent = -1;
    m_busy = true;
    m_statusText = message;
    emit statusChanged();
    m_process.setArguments({QString::fromLatin1(kHelper), operation});
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    m_process.setProcessEnvironment(environment);
    m_process.start();
    return true;
}

void UpdateController::readOutput()
{
    const QByteArray standardOutput = m_process.readAllStandardOutput();
    const QByteArray standardError = m_process.readAllStandardError();
    if (m_operation == QStringLiteral("download")) {
        m_progressBuffer += QString::fromUtf8(standardOutput);
        const QStringList lines = m_progressBuffer.split(QLatin1Char('\n'));
        m_progressBuffer = lines.isEmpty() ? QString() : lines.constLast();
        for (qsizetype index = 0; index + 1 < lines.size(); ++index) {
            readProgressLine(lines.at(index));
        }
        m_output += QString::fromUtf8(standardOutput);
    } else {
        m_output += QString::fromUtf8(standardOutput);
    }
    m_errorOutput += QString::fromUtf8(standardError);
}

void UpdateController::readProgressLine(const QString &line)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return;
    }
    const QJsonObject event = document.object();
    const QString task = event.value(QStringLiteral("task")).toString();
    if (task == QStringLiteral("pulling")) {
        const qint64 total = event.value(QStringLiteral("bytesTotal")).toInteger();
        const qint64 downloaded = event.value(QStringLiteral("bytes")).toInteger();
        m_progressPercent = total > 0
                                ? static_cast<int>((downloaded * 100) / total)
                                : -1;
        m_statusText = tr("Downloading the system image…");
        emit statusChanged();
    } else if (task == QStringLiteral("importing") ||
               task == QStringLiteral("staging")) {
        m_progressPercent = -1;
        m_statusText = tr("Preparing the update…");
        emit statusChanged();
    }
}

void UpdateController::operationFinished(int exitCode,
                                         QProcess::ExitStatus exitStatus)
{
    readOutput();
    m_busy = false;
    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
        setError(m_errorOutput.trimmed().isEmpty() ? m_output.trimmed()
                                                   : m_errorOutput.trimmed());
        if (m_operation == QStringLiteral("check")) {
            scheduleCheck(kRetryCheckMs);
        } else if (m_operation == QStringLiteral("download") &&
                   m_automaticOperation) {
            m_meteredRetryTimer.start(6 * 60 * 60 * 1000);
            emit notificationRequested(tr("Could not download the system update"),
                                       tr("Open Updater to review the error and try again."));
        }
        return;
    }

    if (m_operation == QStringLiteral("check")) {
        handleCheckResult();
    } else if (m_operation == QStringLiteral("download")) {
        m_updateAvailable = false;
        m_updateStaged = true;
        m_progressPercent = 100;
        m_meteredRetryTimer.stop();
        m_statusText = tr("Update downloaded. Restart when convenient to install it.");
        if (m_automaticOperation) {
            emit notificationRequested(tr("System update ready"), m_statusText);
        }
    } else if (m_operation == QStringLiteral("apply")) {
        m_statusText = tr("Restarting to install the update…");
    }
    emit statusChanged();
}

void UpdateController::processError(QProcess::ProcessError error)
{
    if (error != QProcess::FailedToStart || !m_busy) {
        return;
    }
    const QString operation = m_operation;
    m_busy = false;
    setError(m_process.errorString());
    if (operation == QStringLiteral("check")) {
        scheduleCheck(kRetryCheckMs);
    } else if (operation == QStringLiteral("download") && m_automaticOperation) {
        m_meteredRetryTimer.start(6 * 60 * 60 * 1000);
        emit notificationRequested(tr("Could not download the system update"),
                                   tr("Open Updater to review the error and try again."));
    }
}

void UpdateController::handleCheckResult()
{
    const QString statusMarker = QStringLiteral("CUBELINUX_STATUS_JSON_BEGIN");
    const qsizetype marker = m_output.indexOf(statusMarker);
    const QString checkOutput = marker < 0 ? m_output : m_output.left(marker);
    const QString statusJson = marker < 0
                                   ? QString()
                                   : m_output.mid(marker + statusMarker.size()).trimmed();

    QJsonParseError parseError;
    const QJsonDocument statusDocument = QJsonDocument::fromJson(statusJson.toUtf8(), &parseError);
    if (parseError.error == QJsonParseError::NoError && statusDocument.isObject()) {
        const QJsonArray deployments = statusDocument.object()
                                           .value(QStringLiteral("deployments"))
                                           .toArray();
        for (const QJsonValue &value : deployments) {
            const QJsonObject deployment = value.toObject();
            const QJsonObject image = deployment.value(QStringLiteral("image")).toObject();
            const QString version = image.value(QStringLiteral("version")).toString();
            if (deployment.value(QStringLiteral("booted")).toBool()) {
                m_installedVersion = version;
            } else if (deployment.value(QStringLiteral("staged")).toBool()) {
                m_availableVersion = version;
            }
        }
    }

    static const QRegularExpression versionExpression(
        QStringLiteral("^\\s*Version:\\s*(.+)$"),
        QRegularExpression::MultilineOption);
    const QRegularExpressionMatch versionMatch = versionExpression.match(checkOutput);
    if (versionMatch.hasMatch()) {
        m_availableVersion = versionMatch.captured(1).trimmed();
    }

    if (checkOutput.contains(QStringLiteral("Update available for:"))) {
        m_updateAvailable = true;
        m_updateStaged = false;
        m_statusText = tr("A system update is available.");
        emit notificationRequested(tr("System update available"), m_statusText);
        QTimer::singleShot(0, this, [this] {
            if (hasUnmeteredConnection()) {
                startOperation(QStringLiteral("download"),
                               tr("Downloading the update in the background…"), true);
            } else {
                m_statusText = tr("Update available. Automatic download is paused until an unmetered connection is available.");
                m_meteredRetryTimer.start(kRetryCheckMs);
                emit statusChanged();
            }
        });
    } else if (checkOutput.contains(QStringLiteral("Staged update present, not changed"))) {
        m_updateAvailable = false;
        m_updateStaged = true;
        m_meteredRetryTimer.stop();
        m_statusText = tr("Your update is ready. Restart to finish installing it.");
    } else if (checkOutput.contains(QStringLiteral("No changes in:")) ||
               checkOutput.contains(QStringLiteral("No update available."))) {
        m_updateAvailable = false;
        m_updateStaged = false;
        m_meteredRetryTimer.stop();
        m_availableVersion.clear();
        m_statusText = tr("You're up to date.");
    } else {
        setError(checkOutput.trimmed().isEmpty()
                     ? tr("The update check returned an unrecognized status.")
                     : checkOutput.trimmed());
        scheduleCheck(kRetryCheckMs);
        return;
    }
    scheduleCheck(kDailyCheckMs);
    emit statusChanged();
}

bool UpdateController::hasUnmeteredConnection() const
{
    QProcess devices;
    devices.setProgram(QStringLiteral("/usr/bin/nmcli"));
    devices.setArguments({QStringLiteral("-t"), QStringLiteral("-f"),
                          QStringLiteral("DEVICE,TYPE,STATE"),
                          QStringLiteral("device"), QStringLiteral("status")});
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    devices.setProcessEnvironment(environment);
    devices.start();
    if (!devices.waitForFinished(5000) || devices.exitCode() != 0) {
        return false;
    }

    QStringList connected;
    const QSet<QString> supportedTypes = {
        QStringLiteral("wifi"), QStringLiteral("ethernet"),
        QStringLiteral("gsm"), QStringLiteral("cdma"),
        QStringLiteral("wimax"), QStringLiteral("bluetooth")
    };
    const QStringList lines = QString::fromUtf8(devices.readAllStandardOutput())
                                  .split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList fields = line.split(QLatin1Char(':'));
        if (fields.size() >= 3 && supportedTypes.contains(fields.at(1).trimmed()) &&
            fields.at(2).trimmed().startsWith(QStringLiteral("connected"))) {
            connected.append(fields.at(0).trimmed());
        }
    }
    if (connected.isEmpty()) {
        return false;
    }

    for (const QString &device : connected) {
        QProcess metering;
        metering.setProgram(QStringLiteral("/usr/bin/nmcli"));
        metering.setArguments({QStringLiteral("-g"), QStringLiteral("GENERAL.METERED"),
                               QStringLiteral("device"), QStringLiteral("show"), device});
        metering.setProcessEnvironment(environment);
        metering.start();
        if (!metering.waitForFinished(5000) || metering.exitCode() != 0) {
            return false;
        }
        const QString value = QString::fromUtf8(metering.readAllStandardOutput())
                                  .trimmed().toLower();
        if (value != QStringLiteral("no") && value != QStringLiteral("guess-no")) {
            return false;
        }
    }
    return true;
}

void UpdateController::scheduleCheck(int milliseconds)
{
    m_autoCheckTimer.start(milliseconds);
}

void UpdateController::setError(const QString &detail)
{
    m_busy = false;
    m_errorDetails = detail.right(2000);
    m_statusText = tr("Couldn't complete the update operation. Try again.");
    emit statusChanged();
}
