#include <QCoreApplication>
#include <cstdio>
#include <QFile>
#include <QStringList>
#include <QTextStream>
#include <QThread>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();

    QTextStream output(stdout);
    QTextStream errors(stderr);

    if (args.contains("--sleep")) {
        output << "fake engine started" << Qt::endl;
        QThread::sleep(20);
        return 0;
    }

    if (args.contains("--fail")) {
        errors << "simulated slicing failure" << Qt::endl;
        return 17;
    }

    const int outputIndex = args.indexOf("--output");
    if (outputIndex >= 0 && outputIndex + 1 < args.size()) {
        QFile file(args.at(outputIndex + 1));
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return 23;
        file.write("G1 X10 Y10 E0.5\n");
        file.close();
    }

    output << "fake engine started" << Qt::endl;
    output << "PROGRESS:100" << Qt::endl;
    return 0;
}
