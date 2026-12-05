#include <QCoreApplication>
#include <QByteArray>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStringList>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {
int runCapture(const QStringList &arguments, QByteArray *output,
               bool writeOutput = true)
{
    QProcess process;
    process.setProgram(QStringLiteral("/usr/bin/bootc"));
    process.setArguments(arguments);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process.setProcessEnvironment(environment);
    process.start();
    if (!process.waitForStarted() || !process.waitForFinished(-1)) {
        std::fprintf(stderr, "%s\n", qPrintable(process.errorString()));
        return 127;
    }
    *output = process.readAllStandardOutput();
    const QByteArray errors = process.readAllStandardError();
    if (!errors.isEmpty()) {
        std::fwrite(errors.constData(), 1, static_cast<size_t>(errors.size()), stderr);
    }
    if (writeOutput) {
        std::fwrite(output->constData(), 1, static_cast<size_t>(output->size()), stdout);
    }
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : 128;
}

int runDownload()
{
    const pid_t child = ::fork();
    if (child < 0) {
        std::fprintf(stderr, "Could not start bootc: %s\n", std::strerror(errno));
        return 127;
    }
    if (child == 0) {
        if (::dup2(STDOUT_FILENO, 3) < 0) {
            _exit(127);
        }
        ::execl("/usr/bin/bootc", "bootc", "upgrade", "--download-only",
                "--progress-fd=3", static_cast<char *>(nullptr));
        _exit(errno == ENOENT ? 127 : 126);
    }
    int status = 0;
    while (::waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            std::fprintf(stderr, "Could not wait for bootc: %s\n", std::strerror(errno));
            return 127;
        }
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 128;
}
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    if (::geteuid() != 0 || argc != 2) {
        std::fprintf(stderr, "This helper accepts one fixed operation and must run through polkit.\n");
        return 2;
    }

    const QByteArray operation(argv[1]);
    if (operation == "check") {
        QByteArray checkOutput;
        const int result = runCapture({QStringLiteral("upgrade"), QStringLiteral("--check")},
                                      &checkOutput);
        if (result != 0) {
            return result;
        }
        QByteArray statusOutput;
        const int statusResult = runCapture(
            {QStringLiteral("status"), QStringLiteral("--format=json")},
            &statusOutput, false);
        if (statusResult == 0) {
            std::fputs("\nCUBELINUX_STATUS_JSON_BEGIN\n", stdout);
            std::fwrite(statusOutput.constData(), 1,
                        static_cast<size_t>(statusOutput.size()), stdout);
        }
        return 0;
    }
    if (operation == "download") {
        return runDownload();
    }
    if (operation == "apply") {
        ::execl("/usr/bin/bootc", "bootc", "upgrade", "--from-downloaded",
                "--apply", static_cast<char *>(nullptr));
        std::fprintf(stderr, "Could not start bootc: %s\n", std::strerror(errno));
        return 127;
    }

    std::fprintf(stderr, "Unknown updater operation.\n");
    return 2;
}
