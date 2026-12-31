#ifdef NDEBUG
#undef NDEBUG
#endif

#include "slicing/SlicingEngineRunner.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTimer>

#include <cassert>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    assert(app.arguments().size() >= 2);

    const QString fakeEngine = app.arguments().at(1);
    QTemporaryDir temporaryDirectory;
    assert(temporaryDirectory.isValid());

    SlicingEngineRunner runner;
    QEventLoop eventLoop;
    SlicingProcessResult lastResult;
    QStringList outputLines;
    QStringList errorLines;

    QObject::connect(&runner, &SlicingEngineRunner::outputLineReceived,
        &app, [&](const QString &line, bool standardError) {
            (standardError ? errorLines : outputLines).push_back(line);
        });

    QObject::connect(&runner, &SlicingEngineRunner::processFinished,
        &eventLoop, [&](const SlicingProcessResult &result) {
            lastResult = result;
            eventLoop.quit();
        });

    auto run = [&](const QStringList &arguments, const QString &expectedOutput) {
        SlicingProcessRequest request;
        request.executablePath = fakeEngine;
        request.arguments = arguments;
        request.workingDirectory = temporaryDirectory.path();
        request.expectedOutputFile = expectedOutput;

        QString startError;
        assert(runner.start(request, &startError));
        eventLoop.exec();
        return lastResult;
    };

    const QString outputPath = temporaryDirectory.filePath("slice result.gcode");
    SlicingProcessResult success = run({"--output", outputPath}, outputPath);
    assert(success.success);
    assert(!success.cancelled);
    assert(success.exitCode == 0);
    assert(QFileInfo(outputPath).size() > 0);
    assert(outputLines.contains("PROGRESS:100"));

    SlicingProcessResult failure = run({"--fail"}, {});
    assert(!failure.success);
    assert(!failure.cancelled);
    assert(failure.exitCode == 17);
    assert(errorLines.contains("simulated slicing failure"));

    const QString missingOutput = temporaryDirectory.filePath("missing.gcode");
    SlicingProcessResult missing = run({}, missingOutput);
    assert(!missing.success);
    assert(missing.errorMessage.contains("did not create"));

    QTimer::singleShot(100, &runner, &SlicingEngineRunner::cancel);
    SlicingProcessResult cancelled = run({"--sleep"}, {});
    assert(!cancelled.success);
    assert(cancelled.cancelled);

    return 0;
}
