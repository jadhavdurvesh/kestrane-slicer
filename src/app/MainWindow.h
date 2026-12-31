#pragma once

#include "import/ImportedModel.h"
#include "model/SceneDocument.h"

#include <QMainWindow>
#include <QString>
#include <QVector>

class QDragEnterEvent;
class QDropEvent;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class ModelViewport;
class QPushButton;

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
    void finishModelLoad(
        const QString &filePath,
        const QVector<ImportedModel> &models,
        const QString &dimensionUnit,
        const QString &errorMessage
    );

    void refreshSceneControls();
    void updateInspectorForSelection();
    void applySelectedTransformFromControls();

    ModelViewport *modelViewport_{nullptr};
    QLabel *modelNameLabel_{nullptr};
    QLabel *modelStatsLabel_{nullptr};
    QLabel *modelStatusLabel_{nullptr};
    QListWidget *objectList_{nullptr};
    QPushButton *visibilityButton_{nullptr};
    QPushButton *duplicateButton_{nullptr};
    QPushButton *renameButton_{nullptr};
    QPushButton *deleteButton_{nullptr};
    QDoubleSpinBox *positionInputs_[3]{};
    QDoubleSpinBox *rotationInputs_[3]{};
    QDoubleSpinBox *scaleInputs_[3]{};
    bool updatingTransformControls_{false};
    bool modelImportInProgress_{false};
};
