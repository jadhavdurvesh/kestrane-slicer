#pragma once

#include <QMainWindow>
#include <QString>

class QDragEnterEvent;
class QDropEvent;
class QLabel;
class ModelViewport;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *createSidebar();
    QWidget *createViewport();
    QWidget *createInspector();

    void openModelDialog();
    bool loadModel(const QString &filePath);

    ModelViewport *modelViewport_{nullptr};
    QLabel *modelNameLabel_{nullptr};
    QLabel *modelStatsLabel_{nullptr};
    QLabel *modelStatusLabel_{nullptr};
};
