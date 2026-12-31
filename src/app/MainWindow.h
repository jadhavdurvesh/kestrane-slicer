#pragma once

#include "import/ImportedModel.h"
#include "model/SceneDocument.h"
#include "profiles/ProfileCatalog.h"

#include <QMainWindow>
#include <QString>
#include <QVector>

class QComboBox;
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
    void refreshProfileControls();
    void refreshBuildVolumeStatus(bool showDetails = false);

    ProfileCatalog profileCatalog_;
    ModelViewport *modelViewport_{nullptr};
    QLabel *modelNameLabel_{nullptr};
    QLabel *modelStatsLabel_{nullptr};
    QLabel *modelStatusLabel_{nullptr};
    QLabel *buildPlateStatusLabel_{nullptr};
    QLabel *printerDetailsLabel_{nullptr};
    QLabel *filamentDetailsLabel_{nullptr};
    QLabel *processDetailsLabel_{nullptr};
    QLabel *positionUnitsLabel_{nullptr};
    QLabel *buildVolumeStatusLabel_{nullptr};
    QListWidget *objectList_{nullptr};
    QComboBox *printerProfileCombo_{nullptr};
    QComboBox *filamentProfileCombo_{nullptr};
    QComboBox *processProfileCombo_{nullptr};
    QComboBox *unitCombo_{nullptr};
    QPushButton *visibilityButton_{nullptr};
    QPushButton *duplicateButton_{nullptr};
    QPushButton *renameButton_{nullptr};
    QPushButton *deleteButton_{nullptr};
    QPushButton *buildVolumeCheckButton_{nullptr};
    QPushButton *addPrinterProfileButton_{nullptr};
    QPushButton *addFilamentProfileButton_{nullptr};
    QPushButton *addProcessProfileButton_{nullptr};
    QPushButton *editPrinterProfileButton_{nullptr};
    QPushButton *editFilamentProfileButton_{nullptr};
    QPushButton *editProcessProfileButton_{nullptr};
    QPushButton *deletePrinterProfileButton_{nullptr};
    QPushButton *deleteFilamentProfileButton_{nullptr};
    QPushButton *deleteProcessProfileButton_{nullptr};
    QDoubleSpinBox *positionInputs_[3]{};
    QDoubleSpinBox *rotationInputs_[3]{};
    QDoubleSpinBox *scaleInputs_[3]{};
    bool updatingTransformControls_{false};
    bool updatingProfileControls_{false};
    bool modelImportInProgress_{false};
};
