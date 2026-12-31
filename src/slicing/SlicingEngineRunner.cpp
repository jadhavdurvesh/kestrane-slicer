#include "SlicingEngineRunner.h"

#include <QDir>
#include <QFileInfo>
#include <QTimer>

SlicingEngineRunner::SlicingEngineRunner(QObject *parent)
    : QObject(parent),
      process_()
{
    process_.setProcessChannelMode(QProcess::SeparateChannels);

    connect(&process_, &QProcess::readyReadStandardOutput,
            this, &SlicingEngineRunner::readStandardOutput);
    connect(&process_, &QProcess::readyReadStandardError,
            this, &SlicingEngineRunner::readStandardError);
    connect(&process_,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this](int exitCode, QProcess::ExitStatus status) {
                complete(exitCode, status);
            });
    connect(&process_, &QProcess::errorOccurred,
            this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            complete(-1, QProcess::CrashExit, process_.errorString());
        }
    });
}

bool SlicingEngineRunner::start(
    const SlicingProcessRequest &request,
    QString *errorMessage)
{
    if (isRunning()) {
        if (errorMessage != nullptr)
            *errorMessage = "A slicing process is already running.";
        return false;
    }

    const QFileInfo executable(request.executablePath);
    if (request.executablePath.trimmed().isEmpty() || !executable.exists() || !executable.isFile()) {
        if (errorMessage != nullptr)
            *errorMessage = "The selected slicing engine executable does not exist.";
        return false;
    }

    if (!request.workingDirectory.isEmpty() &&
        !QFileInfo(request.workingDirectory).isDir()) {
        if (errorMessage != nullptr)
            *errorMessage = "The slicing engine working directory does not exist.";
        return false;
    }

    request_ = request;
    request_.executablePath = executable.absoluteFilePath();
    if (!request_.workingDirectory.isEmpty())
        request_.workingDirectory = QFileInfo(request_.workingDirectory).absoluteFilePath();
    if (!request_.expectedOutputFile.isEmpty()) {
        QFileInfo outputInfo(request_.expectedOutputFile);
        if (outputInfo.isRelative()) {
            const QString baseDirectory = request_.workingDirectory.isEmpty()
                ? QDir::currentPath()
                : request_.workingDirectory;
            request_.expectedOutputFile = QDir(baseDirectory).absoluteFilePath(request_.expectedOutputFile);
        }
        if (QFileInfo::exists(request_.expectedOutputFile)) {
            if (errorMessage != nullptr)
                *errorMessage = "The expected output path already exists; choose a fresh job output file.";
            return false;
        }
    }

    standardOutputBuffer_.clear();
    standardErrorBuffer_.clear();
    cancellationRequested_ = false;
    completionEmitted_ = false;

    process_.setProgram(request_.executablePath);
    process_.setArguments(request_.arguments);
    if (!request_.workingDirectory.isEmpty())
        process_.setWorkingDirectory(request_.workingDirectory);

    // QProcess receives an executable and an argument vector directly.
    // No shell is involved, so spaces in paths and arguments remain intact.
    process_.start();
    return true;
}

void SlicingEngineRunner::cancel()
{
    if (!isRunning())
        return;

    cancellationRequested_ = true;
    process_.terminate();

    QTimer::singleShot(2500, this, [this]() {
        if (isRunning())
            process_.kill();
    });
}

bool SlicingEngineRunner::isRunning() const
{
    return process_.state() != QProcess::NotRunning;
}

void SlicingEngineRunner::readStandardOutput()
{
    standardOutputBuffer_ += process_.readAllStandardOutput();
    consumeLines(standardOutputBuffer_, false, false);
}

void SlicingEngineRunner::readStandardError()
{
    standardErrorBuffer_ += process_.readAllStandardError();
    consumeLines(standardErrorBuffer_, true, false);
}

void SlicingEngineRunner::consumeLines(
    QByteArray &buffer,
    bool standardError,
    bool flush)
{
    while (true) {
        const qsizetype newline = buffer.indexOf('\n');
        if (newline < 0) {
            if (!flush || buffer.isEmpty())
                return;
            break;
        }

        QByteArray line = buffer.left(newline);
        buffer.remove(0, newline + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        emit outputLineReceived(QString::fromLocal8Bit(line), standardError);
    }

    QByteArray remainder = buffer;
    buffer.clear();
    if (remainder.endsWith('\r'))
        remainder.chop(1);
    if (!remainder.isEmpty())
        emit outputLineReceived(QString::fromLocal8Bit(remainder), standardError);
}

void SlicingEngineRunner::complete(
    int exitCode,
    QProcess::ExitStatus status,
    const QString &processError)
{
    if (completionEmitted_)
        return;
    completionEmitted_ = true;

    // Drain any bytes that arrived between the last readyRead event and exit.
    standardOutputBuffer_ += process_.readAllStandardOutput();
    standardErrorBuffer_ += process_.readAllStandardError();
    consumeLines(standardOutputBuffer_, false, true);
    consumeLines(standardErrorBuffer_, true, true);

    SlicingProcessResult result;
    result.cancelled = cancellationRequested_;
    result.exitCode = exitCode;
    result.outputFile = request_.expectedOutputFile;

    if (result.cancelled) {
        result.errorMessage = "The slicing process was cancelled.";
    } else if (!processError.isEmpty()) {
        result.errorMessage = processError;
    } else if (status != QProcess::NormalExit) {
        result.errorMessage = "The slicing engine terminated unexpectedly.";
    } else if (exitCode != 0) {
        result.errorMessage = QString("The slicing engine exited with code %1.").arg(exitCode);
    } else if (!request_.expectedOutputFile.isEmpty()) {
        const QFileInfo output(request_.expectedOutputFile);
        if (!output.exists() || !output.isFile() || output.size() <= 0) {
            result.errorMessage = "The slicing engine exited successfully but did not create the expected output file.";
        } else {
            result.success = true;
        }
    } else {
        result.success = true;
    }

    emit processFinished(result);
}
