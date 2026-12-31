#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>

struct SlicingProcessRequest
{
    QString executablePath;
    QStringList arguments;
    QString workingDirectory;
    QString expectedOutputFile;
};

struct SlicingProcessResult
{
    bool success{false};
    bool cancelled{false};
    int exitCode{-1};
    QString outputFile;
    QString errorMessage;
};

class SlicingEngineRunner final : public QObject
{
    Q_OBJECT

public:
    explicit SlicingEngineRunner(QObject *parent = nullptr);

    bool start(
        const SlicingProcessRequest &request,
        QString *errorMessage = nullptr
    );

    void cancel();
    bool isRunning() const;

signals:
    void outputLineReceived(const QString &line, bool standardError);
    void processFinished(const SlicingProcessResult &result);

private:
    void readStandardOutput();
    void readStandardError();
    void consumeLines(QByteArray &buffer, bool standardError, bool flush);
    void complete(int exitCode, QProcess::ExitStatus status, const QString &processError = {});

    QProcess process_;
    SlicingProcessRequest request_;
    QByteArray standardOutputBuffer_;
    QByteArray standardErrorBuffer_;
    bool cancellationRequested_{false};
    bool completionEmitted_{false};
};
