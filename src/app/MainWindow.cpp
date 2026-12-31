#include "MainWindow.h"
#include "Theme.h"
#include "import/ThreeMfImporter.h"
#include "profiles/BuildVolumeValidator.h"
#include "viewport/ModelViewport.h"

#include <QAction>
#include <QAbstractItemView>
#include <QByteArray>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QMimeData>
#include <QPointer>
#include <QPushButton>
#include <QRunnable>
#include <QSignalBlocker>
#include <QScrollArea>
#include <QStatusBar>
#include <QUuid>
#include <QStringList>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <vtkNew.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>
#include <vtkSTLReader.h>

#include <cmath>
#include <exception>

namespace
{
QLabel *makeLabel(const QString &text, const QString &objectName = {})
{
    auto *result = new QLabel(text);
    if (!objectName.isEmpty())
        result->setObjectName(objectName);
    return result;
}

QPushButton *makeButton(const QString &text, bool primary = false)
{
    auto *result = new QPushButton(text);
    if (primary)
        result->setObjectName("Primary");
    result->setCursor(Qt::PointingHandCursor);
    return result;
}

bool isSupportedModelFile(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix();
    return suffix.compare("stl", Qt::CaseInsensitive) == 0 ||
           suffix.compare("3mf", Qt::CaseInsensitive) == 0;
}

QDoubleSpinBox *makeNumberInput(double minimum, double maximum, double step)
{
    auto *input = new QDoubleSpinBox;
    input->setRange(minimum, maximum);
    input->setDecimals(2);
    input->setSingleStep(step);
    input->setKeyboardTracking(false);
    input->setMinimumWidth(66);
    return input;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    QString profileLoadError;
    const bool profilesLoaded = profileCatalog_.load(&profileLoadError);
    setWindowTitle("Kestrane Slicer");
    resize(1520, 940);
    setMinimumSize(1180, 720);
    setAcceptDrops(true);
    setStyleSheet(QString::fromUtf8(Kestrane::Theme::stylesheet));

    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    layout->addWidget(createSidebar());
    layout->addWidget(createViewport(), 1);
    layout->addWidget(createInspector());

    setCentralWidget(central);

    auto *openAction = new QAction("Open model", this);
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openModelDialog);
    addAction(openAction);

    if (const PrinterProfile *printer = profileCatalog_.selectedPrinter()) {
        modelViewport_->setBuildVolume(printer->bedWidthMm, printer->bedDepthMm);
        if (buildPlateStatusLabel_ != nullptr) {
            buildPlateStatusLabel_->setText(
                QString("REFERENCE PLATE  ·  %1 × %2 MM  ·  MAX Z %3 MM")
                    .arg(printer->bedWidthMm, 0, 'f', 0)
                    .arg(printer->bedDepthMm, 0, 'f', 0)
                    .arg(printer->maxHeightMm, 0, 'f', 0)
            );
        }
    }
    if (!profilesLoaded)
        statusBar()->showMessage(QString("Profile library warning: %1").arg(profileLoadError));
    else
        statusBar()->showMessage("Ready · Drop an STL or 3MF file, or choose Open file");
}

QWidget *MainWindow::createSidebar()
{
    auto *panel = new QFrame;
    panel->setObjectName("Sidebar");
    panel->setFixedWidth(208);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 24, 18, 18);
    layout->setSpacing(12);

    layout->addWidget(makeLabel("KESTRANE", "Brand"));
    layout->addWidget(makeLabel("SLICER  ·  0.5.0", "Muted"));
    layout->addSpacing(24);
    layout->addWidget(makeLabel("WORKSPACE", "Muted"));
    layout->addWidget(makeButton("  Prepare"));
    layout->addWidget(makeButton("  Preview"));
    layout->addWidget(makeButton("  Device"));
    layout->addSpacing(18);
    layout->addWidget(makeLabel("PROJECT", "Muted"));

    auto *openModelButton = makeButton("  Open model");
    connect(openModelButton, &QPushButton::clicked, this, &MainWindow::openModelDialog);
    layout->addWidget(openModelButton);
    layout->addWidget(makeButton("  Recent files"));
    layout->addStretch();
    layout->addWidget(makeButton("Settings"));
    layout->addWidget(makeLabel("Built for precision.", "Muted"));

    return panel;
}

QWidget *MainWindow::createViewport()
{
    auto *container = new QWidget;
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(16);

    auto *top = new QHBoxLayout;
    auto *heading = new QVBoxLayout;
    heading->addWidget(makeLabel("Prepare your models", "SectionTitle"));
    heading->addWidget(makeLabel("Arrange independent objects before configuring a print.", "Muted"));
    top->addLayout(heading);
    top->addStretch();

    auto *openFileButton = makeButton("Open file");
    connect(openFileButton, &QPushButton::clicked, this, &MainWindow::openModelDialog);
    top->addWidget(openFileButton);

    auto *fitButton = makeButton("Fit view");
    connect(fitButton, &QPushButton::clicked, this, [this]() {
        modelViewport_->fitToView();
    });
    top->addWidget(fitButton);

    auto *sliceButton = makeButton("Slice", true);
    sliceButton->setEnabled(false);
    sliceButton->setToolTip("Slicing will be enabled after the slicing engine is integrated.");
    top->addWidget(sliceButton);
    layout->addLayout(top);

    auto *viewportFrame = new QFrame;
    viewportFrame->setObjectName("Viewport");
    auto *viewportLayout = new QVBoxLayout(viewportFrame);
    viewportLayout->setContentsMargins(0, 0, 0, 0);

    modelViewport_ = new ModelViewport(viewportFrame);
    viewportLayout->addWidget(modelViewport_);
    layout->addWidget(viewportFrame, 1);

    auto *status = new QHBoxLayout;
    buildPlateStatusLabel_ = makeLabel("REFERENCE PLATE  ·  220 × 220 MM", "Muted");
    status->addWidget(buildPlateStatusLabel_);
    status->addStretch();
    modelStatusLabel_ = makeLabel("No models loaded", "Muted");
    status->addWidget(modelStatusLabel_);
    layout->addLayout(status);

    return container;
}

QWidget *MainWindow::createInspector()
{
    auto *panel = new QFrame;
    panel->setObjectName("Inspector");
    panel->setFixedWidth(326);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 20, 16, 18);
    layout->setSpacing(10);

    layout->addWidget(makeLabel("PRINT SETUP", "SectionTitle"));
    layout->addWidget(makeLabel("PRINTER", "Muted"));
    printerProfileCombo_ = new QComboBox(panel);
    auto *printerProfileRow = new QHBoxLayout;
    addPrinterProfileButton_ = makeButton("+");
    addPrinterProfileButton_->setToolTip("Add a custom printer profile");
    addPrinterProfileButton_->setFixedWidth(28);
    editPrinterProfileButton_ = makeButton("Edit");
    editPrinterProfileButton_->setToolTip("Edit the selected printer profile");
    editPrinterProfileButton_->setFixedWidth(44);
    deletePrinterProfileButton_ = makeButton("×");
    deletePrinterProfileButton_->setToolTip("Delete the selected printer profile");
    deletePrinterProfileButton_->setFixedWidth(28);
    printerProfileRow->addWidget(printerProfileCombo__, 1);
    printerProfileRow->addWidget(addPrinterProfileButton_);
    printerProfileRow->addWidget(editPrinterProfileButton_);
    printerProfileRow->addWidget(deletePrinterProfileButton_);
    layout->addLayout(printerProfileRow);
    printerDetailsLabel_ = makeLabel("", "Muted");
    printerDetailsLabel_->setWordWrap(true);
    layout->addWidget(printerDetailsLabel_);

    layout->addWidget(makeLabel("FILAMENT", "Muted"));
    filamentProfileCombo_ = new QComboBox(panel);
    auto *filamentProfileRow = new QHBoxLayout;
    addFilamentProfileButton_ = makeButton("+");
    addFilamentProfileButton_->setToolTip("Add a custom filament profile");
    addFilamentProfileButton_->setFixedWidth(28);
    editFilamentProfileButton_ = makeButton("Edit");
    editFilamentProfileButton_->setToolTip("Edit the selected filament profile");
    editFilamentProfileButton_->setFixedWidth(44);
    deleteFilamentProfileButton_ = makeButton("×");
    deleteFilamentProfileButton_->setToolTip("Delete the selected filament profile");
    deleteFilamentProfileButton_->setFixedWidth(28);
    filamentProfileRow->addWidget(filamentProfileCombo__, 1);
    filamentProfileRow->addWidget(addFilamentProfileButton_);
    filamentProfileRow->addWidget(editFilamentProfileButton_);
    filamentProfileRow->addWidget(deleteFilamentProfileButton_);
    layout->addLayout(filamentProfileRow);
    filamentDetailsLabel_ = makeLabel("", "Muted");
    filamentDetailsLabel_->setWordWrap(true);
    layout->addWidget(filamentDetailsLabel_);

    layout->addWidget(makeLabel("PROCESS", "Muted"));
    processProfileCombo_ = new QComboBox(panel);
    auto *processProfileRow = new QHBoxLayout;
    addProcessProfileButton_ = makeButton("+");
    addProcessProfileButton_->setToolTip("Add a custom process profile");
    addProcessProfileButton_->setFixedWidth(28);
    editProcessProfileButton_ = makeButton("Edit");
    editProcessProfileButton_->setToolTip("Edit the selected process profile");
    editProcessProfileButton_->setFixedWidth(44);
    deleteProcessProfileButton_ = makeButton("×");
    deleteProcessProfileButton_->setToolTip("Delete the selected process profile");
    deleteProcessProfileButton_->setFixedWidth(28);
    processProfileRow->addWidget(processProfileCombo__, 1);
    processProfileRow->addWidget(addProcessProfileButton_);
    processProfileRow->addWidget(editProcessProfileButton_);
    processProfileRow->addWidget(deleteProcessProfileButton_);
    layout->addLayout(processProfileRow);
    processDetailsLabel_ = makeLabel("", "Muted");
    processDetailsLabel_->setWordWrap(true);
    layout->addWidget(processDetailsLabel_);

    buildVolumeCheckButton_ = makeButton("Check build volume");
    layout->addWidget(buildVolumeCheckButton_);
    buildVolumeStatusLabel_ = makeLabel("No models to check", "Muted");
    buildVolumeStatusLabel_->setWordWrap(true);
    layout->addWidget(buildVolumeStatusLabel_);

    auto *separator = new QFrame;
    separator->setFrameShape(QFrame::HLine);
    separator->setObjectName("InspectorSeparator");
    layout->addWidget(separator);

    layout->addWidget(makeLabel("OBJECTS", "Muted"));
    objectList_ = new QListWidget(panel);
    objectList_->setMinimumHeight(130);
    objectList_->setMaximumHeight(190);
    objectList_->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(objectList_);

    auto *objectActionsTop = new QHBoxLayout;
    duplicateButton_ = makeButton("Duplicate");
    renameButton_ = makeButton("Rename");
    objectActionsTop->addWidget(duplicateButton_);
    objectActionsTop->addWidget(renameButton_);
    layout->addLayout(objectActionsTop);

    auto *objectActionsBottom = new QHBoxLayout;
    visibilityButton_ = makeButton("Hide");
    deleteButton_ = makeButton("Delete");
    objectActionsBottom->addWidget(visibilityButton_);
    objectActionsBottom->addWidget(deleteButton_);
    layout->addLayout(objectActionsBottom);

    auto *transformSeparator = new QFrame;
    transformSeparator->setFrameShape(QFrame::HLine);
    transformSeparator->setObjectName("InspectorSeparator");
    layout->addWidget(transformSeparator);

    layout->addWidget(makeLabel("TRANSFORM", "Muted"));

    const QStringList axisNames{"X", "Y", "Z"};
    auto addAxisInputs = [&](const QString &label, QDoubleSpinBox **inputs,
                             double minimum, double maximum, double step,
                             double initialValue) {
        auto *axisLabel = makeLabel(label, "Muted");
        if (label.startsWith("POSITION"))
            positionUnitsLabel_ = axisLabel;
        layout->addWidget(axisLabel);
        auto *row = new QHBoxLayout;
        row->setSpacing(6);
        for (int axis = 0; axis < 3; ++axis) {
            row->addWidget(makeLabel(axisNames[axis], "Muted"));
            inputs[axis] = makeNumberInput(minimum, maximum, step);
            inputs[axis]->setValue(initialValue);
            row->addWidget(inputs[axis], 1);
        }
        layout->addLayout(row);
    };

    addAxisInputs("POSITION  ·  imported units", positionInputs_, -100000.0, 100000.0, 1.0, 0.0);
    addAxisInputs("ROTATION  ·  degrees", rotationInputs_, -36000.0, 36000.0, 5.0, 0.0);
    addAxisInputs("SCALE", scaleInputs_, 0.001, 1000.0, 0.1, 1.0);

    layout->addWidget(makeLabel("MODEL UNITS", "Muted"));
    unitCombo_ = new QComboBox(panel);
    unitCombo_->addItem("Unspecified — choose units", 0.0);
    unitCombo_->addItem("Millimetres (mm)", 1.0);
    unitCombo_->addItem("Centimetres (cm)", 10.0);
    unitCombo_->addItem("Inches (in)", 25.4);
    unitCombo_->addItem("Metres (m)", 1000.0);
    layout->addWidget(unitCombo_);

    layout->addWidget(makeLabel("MODEL DETAILS", "Muted"));
    modelNameLabel_ = makeLabel("No model selected");
    modelNameLabel_->setWordWrap(true);
    layout->addWidget(modelNameLabel_);

    modelStatsLabel_ = makeLabel("Import an STL or 3MF mesh to begin.");
    modelStatsLabel_->setObjectName("Muted");
    modelStatsLabel_->setWordWrap(true);
    layout->addWidget(modelStatsLabel_);

    layout->addStretch();

    auto *note = makeLabel("3MF build items are separate objects. Transforms affect each instance without rewriting its mesh. Slicing is not yet enabled.");
    note->setObjectName("Muted");
    note->setWordWrap(true);
    layout->addWidget(note);

    connect(objectList_, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem *current, QListWidgetItem *) {
        if (current == nullptr)
            return;
        const QString objectId = current->data(Qt::UserRole).toString();
        modelViewport_->selectObject(objectId);
        updateInspectorForSelection();
    });

    connect(duplicateButton_, &QPushButton::clicked, this, [this]() {
        if (modelViewport_->duplicateSelectedObject().isEmpty())
            return;
        refreshSceneControls();
    });

    connect(renameButton_, &QPushButton::clicked, this, [this]() {
        const SceneObject *object = modelViewport_->findObject(modelViewport_->selectedObjectId());
        if (object == nullptr)
            return;
        bool accepted = false;
        const QString name = QInputDialog::getText(
            this, "Rename object", "Object name:",
            QLineEdit::Normal, object->name, &accepted
        );
        if (accepted && modelViewport_->renameSelectedObject(name))
            refreshSceneControls();
    });

    connect(visibilityButton_, &QPushButton::clicked, this, [this]() {
        const SceneObject *object = modelViewport_->findObject(modelViewport_->selectedObjectId());
        if (object == nullptr)
            return;
        modelViewport_->setSelectedObjectVisible(!object->visible);
        refreshSceneControls();
    });

    connect(deleteButton_, &QPushButton::clicked, this, [this]() {
        if (modelViewport_->deleteSelectedObject())
            refreshSceneControls();
    });

    auto connectTransformInputs = [this](QDoubleSpinBox **inputs) {
        for (int axis = 0; axis < 3; ++axis) {
            connect(inputs[axis], &QDoubleSpinBox::valueChanged,
                    this, [this](double) {
                if (!updatingTransformControls_)
                    applySelectedTransformFromControls();
            });
        }
    };
    connectTransformInputs(positionInputs_);
    connectTransformInputs(rotationInputs_);
    connectTransformInputs(scaleInputs_);

    connect(printerProfileCombo_, &QComboBox::currentTextChanged, this, [this]() {
        if (updatingProfileControls_)
            return;
        if (!profileCatalog_.selectPrinter(printerProfileCombo_->currentData().toString())) {
            statusBar()->showMessage("Could not save selected printer profile.", 5000);
            return;
        }
        if (const PrinterProfile *profile = profileCatalog_.selectedPrinter()) {
            modelViewport_->setBuildVolume(profile->bedWidthMm, profile->bedDepthMm);
            if (buildPlateStatusLabel_ != nullptr) {
                buildPlateStatusLabel_->setText(
                    QString("REFERENCE PLATE  ·  %1 × %2 MM  ·  MAX Z %3 MM")
                        .arg(profile->bedWidthMm, 0, 'f', 0)
                        .arg(profile->bedDepthMm, 0, 'f', 0)
                        .arg(profile->maxHeightMm, 0, 'f', 0)
                );
            }
            printerDetailsLabel_->setText(
                QString("%1 × %2 × %3 mm · %4 mm nozzle")
                    .arg(profile->bedWidthMm, 0, 'f', 0)
                    .arg(profile->bedDepthMm, 0, 'f', 0)
                    .arg(profile->maxHeightMm, 0, 'f', 0)
                    .arg(profile->nozzleDiameterMm, 0, 'f', 1)
            );
        }
        refreshBuildVolumeStatus();
    });

    connect(filamentProfileCombo_, &QComboBox::currentTextChanged, this, [this]() {
        if (updatingProfileControls_)
            return;
        if (!profileCatalog_.selectFilament(filamentProfileCombo_->currentData().toString())) {
            statusBar()->showMessage("Could not save selected filament profile.", 5000);
            return;
        }
        refreshProfileControls();
    });

    connect(processProfileCombo_, &QComboBox::currentTextChanged, this, [this]() {
        if (updatingProfileControls_)
            return;
        if (!profileCatalog_.selectProcess(processProfileCombo_->currentData().toString())) {
            statusBar()->showMessage("Could not save selected process profile.", 5000);
            return;
        }
        refreshProfileControls();
    });

    connect(unitCombo_, &QComboBox::currentTextChanged, this, [this]() {
        if (updatingTransformControls_)
            return;
        const QString objectId = modelViewport_->selectedObjectId();
        if (objectId.isEmpty())
            return;
        const double factor = unitCombo_->currentData().toDouble();
        const QString unitName = factor == 0.0
            ? "Unspecified (STL)"
            : (factor == 1.0 ? "mm" : factor == 10.0 ? "cm" : factor == 25.4 ? "in" : "m");
        if (modelViewport_->setSelectedUnits(unitName, factor)) {
            updateInspectorForSelection();
            refreshBuildVolumeStatus();
        }
    });

    connect(buildVolumeCheckButton_, &QPushButton::clicked, this, [this]() {
        refreshBuildVolumeStatus(true);
    });

    connect(addPrinterProfileButton_, &QPushButton::clicked, this, [this]() {
        bool accepted = false;
        const QString name = QInputDialog::getText(
            this, "New printer profile", "Profile name:",
            QLineEdit::Normal, "Custom FDM printer", &accepted
        );
        if (!accepted || name.trimmed().isEmpty())
            return;

        const double width = QInputDialog::getDouble(
            this, "Build volume", "Bed width (mm):", 220.0, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        const double depth = QInputDialog::getDouble(
            this, "Build volume", "Bed depth (mm):", 220.0, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        const double height = QInputDialog::getDouble(
            this, "Build volume", "Maximum height (mm):", 250.0, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        const double nozzle = QInputDialog::getDouble(
            this, "Nozzle", "Nozzle diameter (mm):", 0.4, 0.1, 5.0, 2, &accepted
        );
        if (!accepted) return;

        PrinterProfile profile;
        profile.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        profile.name = name.trimmed();
        profile.manufacturer = "Custom";
        profile.bedWidthMm = width;
        profile.bedDepthMm = depth;
        profile.maxHeightMm = height;
        profile.nozzleDiameterMm = nozzle;
        if (!profileCatalog_.upsertPrinter(profile) || !profileCatalog_.selectPrinter(profile.id)) {
            QMessageBox::warning(this, "Profile not saved", "Kestrane could not save the custom printer profile.");
            return;
        }
        refreshProfileControls();
        modelViewport_->setBuildVolume(width, depth);
        refreshBuildVolumeStatus();
    });

    connect(addFilamentProfileButton_, &QPushButton::clicked, this, [this]() {
        bool accepted = false;
        const QString name = QInputDialog::getText(
            this, "New filament profile", "Profile name:",
            QLineEdit::Normal, "Custom filament", &accepted
        );
        if (!accepted || name.trimmed().isEmpty())
            return;
        const QString material = QInputDialog::getText(
            this, "Filament type", "Material:",
            QLineEdit::Normal, "PLA", &accepted
        );
        if (!accepted || material.trimmed().isEmpty())
            return;
        const double diameter = QInputDialog::getDouble(
            this, "Filament diameter", "Diameter (mm):", 1.75, 0.5, 5.0, 2, &accepted
        );
        if (!accepted) return;
        const int nozzleTemp = QInputDialog::getInt(
            this, "Nozzle temperature", "Nozzle temperature (°C):", 205, 0, 500, 1, &accepted
        );
        if (!accepted) return;
        const int bedTemp = QInputDialog::getInt(
            this, "Bed temperature", "Bed temperature (°C):", 55, 0, 200, 1, &accepted
        );
        if (!accepted) return;
        const int fan = QInputDialog::getInt(
            this, "Cooling fan", "Fan percentage:", 100, 0, 100, 1, &accepted
        );
        if (!accepted) return;

        FilamentProfile profile;
        profile.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        profile.name = name.trimmed();
        profile.material = material.trimmed();
        profile.diameterMm = diameter;
        profile.nozzleTemperatureC = nozzleTemp;
        profile.bedTemperatureC = bedTemp;
        profile.coolingFanPercent = fan;
        if (!profileCatalog_.upsertFilament(profile) || !profileCatalog_.selectFilament(profile.id)) {
            QMessageBox::warning(this, "Profile not saved", "Kestrane could not save the custom filament profile.");
            return;
        }
        refreshProfileControls();
    });

    connect(addProcessProfileButton_, &QPushButton::clicked, this, [this]() {
        bool accepted = false;
        const QString name = QInputDialog::getText(
            this, "New process profile", "Profile name:",
            QLineEdit::Normal, "Custom print process", &accepted
        );
        if (!accepted || name.trimmed().isEmpty())
            return;
        const double layer = QInputDialog::getDouble(
            this, "Layer height", "Layer height (mm):", 0.2, 0.02, 2.0, 2, &accepted
        );
        if (!accepted) return;
        const double firstLayer = QInputDialog::getDouble(
            this, "First layer", "First layer height (mm):", layer, 0.02, 2.0, 2, &accepted
        );
        if (!accepted) return;
        const int walls = QInputDialog::getInt(
            this, "Wall count", "Wall count:", 2, 1, 20, 1, &accepted
        );
        if (!accepted) return;
        const int infill = QInputDialog::getInt(
            this, "Infill", "Infill percentage:", 15, 0, 100, 1, &accepted
        );
        if (!accepted) return;
        const double speed = QInputDialog::getDouble(
            this, "Print speed", "Print speed (mm/s):", 50.0, 1.0, 1000.0, 0, &accepted
        );
        if (!accepted) return;

        ProcessProfile profile;
        profile.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        profile.name = name.trimmed();
        profile.layerHeightMm = layer;
        profile.firstLayerHeightMm = firstLayer;
        profile.wallCount = walls;
        profile.infillPercent = infill;
        profile.printSpeedMmPerSecond = speed;
        if (!profileCatalog_.upsertProcess(profile) || !profileCatalog_.selectProcess(profile.id)) {
            QMessageBox::warning(this, "Profile not saved", "Kestrane could not save the custom process profile.");
            return;
        }
        refreshProfileControls();
    });

    connect(editPrinterProfileButton_, &QPushButton::clicked, this, [this]() {
        const PrinterProfile *selected = profileCatalog_.selectedPrinter();
        if (selected == nullptr) return;
        PrinterProfile edited = *selected;
        bool accepted = false;

        const QString name = QInputDialog::getText(
            this, "Edit printer profile", "Profile name:",
            QLineEdit::Normal, edited.name, &accepted
        );
        if (!accepted || name.trimmed().isEmpty()) return;
        edited.name = name.trimmed();

        edited.bedWidthMm = QInputDialog::getDouble(
            this, "Edit printer profile", "Bed width (mm):",
            edited.bedWidthMm, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        edited.bedDepthMm = QInputDialog::getDouble(
            this, "Edit printer profile", "Bed depth (mm):",
            edited.bedDepthMm, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        edited.maxHeightMm = QInputDialog::getDouble(
            this, "Edit printer profile", "Maximum height (mm):",
            edited.maxHeightMm, 10.0, 5000.0, 1, &accepted
        );
        if (!accepted) return;
        edited.nozzleDiameterMm = QInputDialog::getDouble(
            this, "Edit printer profile", "Nozzle diameter (mm):",
            edited.nozzleDiameterMm, 0.1, 5.0, 2, &accepted
        );
        if (!accepted) return;

        if (!profileCatalog_.upsertPrinter(edited)) {
            QMessageBox::warning(this, "Profile not saved", "The printer profile failed validation or could not be saved.");
            return;
        }
        refreshProfileControls();
        if (const PrinterProfile *profile = profileCatalog_.selectedPrinter()) {
            modelViewport_->setBuildVolume(profile->bedWidthMm, profile->bedDepthMm);
            refreshBuildVolumeStatus();
        }
    });

    connect(editFilamentProfileButton_, &QPushButton::clicked, this, [this]() {
        const FilamentProfile *selected = profileCatalog_.selectedFilament();
        if (selected == nullptr) return;
        FilamentProfile edited = *selected;
        bool accepted = false;

        const QString name = QInputDialog::getText(
            this, "Edit filament profile", "Profile name:",
            QLineEdit::Normal, edited.name, &accepted
        );
        if (!accepted || name.trimmed().isEmpty()) return;
        edited.name = name.trimmed();

        const QString material = QInputDialog::getText(
            this, "Edit filament profile", "Material:",
            QLineEdit::Normal, edited.material, &accepted
        );
        if (!accepted || material.trimmed().isEmpty()) return;
        edited.material = material.trimmed();

        edited.diameterMm = QInputDialog::getDouble(
            this, "Edit filament profile", "Diameter (mm):",
            edited.diameterMm, 0.5, 5.0, 2, &accepted
        );
        if (!accepted) return;
        edited.nozzleTemperatureC = QInputDialog::getInt(
            this, "Edit filament profile", "Nozzle temperature (°C):",
            edited.nozzleTemperatureC, 0, 500, 1, &accepted
        );
        if (!accepted) return;
        edited.bedTemperatureC = QInputDialog::getInt(
            this, "Edit filament profile", "Bed temperature (°C):",
            edited.bedTemperatureC, 0, 200, 1, &accepted
        );
        if (!accepted) return;
        edited.coolingFanPercent = QInputDialog::getInt(
            this, "Edit filament profile", "Fan percentage:",
            edited.coolingFanPercent, 0, 100, 1, &accepted
        );
        if (!accepted) return;

        if (!profileCatalog_.upsertFilament(edited)) {
            QMessageBox::warning(this, "Profile not saved", "The filament profile failed validation or could not be saved.");
            return;
        }
        refreshProfileControls();
    });

    connect(editProcessProfileButton_, &QPushButton::clicked, this, [this]() {
        const ProcessProfile *selected = profileCatalog_.selectedProcess();
        if (selected == nullptr) return;
        ProcessProfile edited = *selected;
        bool accepted = false;

        const QString name = QInputDialog::getText(
            this, "Edit process profile", "Profile name:",
            QLineEdit::Normal, edited.name, &accepted
        );
        if (!accepted || name.trimmed().isEmpty()) return;
        edited.name = name.trimmed();

        edited.layerHeightMm = QInputDialog::getDouble(
            this, "Edit process profile", "Layer height (mm):",
            edited.layerHeightMm, 0.02, 2.0, 2, &accepted
        );
        if (!accepted) return;
        edited.firstLayerHeightMm = QInputDialog::getDouble(
            this, "Edit process profile", "First layer height (mm):",
            edited.firstLayerHeightMm, 0.02, 2.0, 2, &accepted
        );
        if (!accepted) return;
        edited.wallCount = QInputDialog::getInt(
            this, "Edit process profile", "Wall count:",
            edited.wallCount, 1, 20, 1, &accepted
        );
        if (!accepted) return;
        edited.infillPercent = QInputDialog::getInt(
            this, "Edit process profile", "Infill percentage:",
            edited.infillPercent, 0, 100, 1, &accepted
        );
        if (!accepted) return;
        edited.printSpeedMmPerSecond = QInputDialog::getDouble(
            this, "Edit process profile", "Print speed (mm/s):",
            edited.printSpeedMmPerSecond, 1.0, 1000.0, 0, &accepted
        );
        if (!accepted) return;

        if (!profileCatalog_.upsertProcess(edited)) {
            QMessageBox::warning(this, "Profile not saved", "The process profile failed validation or could not be saved.");
            return;
        }
        refreshProfileControls();
    });

    connect(deletePrinterProfileButton_, &QPushButton::clicked, this, [this]() {
        const PrinterProfile *selected = profileCatalog_.selectedPrinter();
        if (selected == nullptr) return;
        if (QMessageBox::question(this, "Delete printer profile",
                QString("Delete '%1'?").arg(selected->name)) != QMessageBox::Yes)
            return;
        if (!profileCatalog_.removePrinter(selected->id)) {
            QMessageBox::information(this, "Cannot delete profile",
                "At least one printer profile must remain, or the library could not be saved.");
            return;
        }
        refreshProfileControls();
        if (const PrinterProfile *profile = profileCatalog_.selectedPrinter()) {
            modelViewport_->setBuildVolume(profile->bedWidthMm, profile->bedDepthMm);
            refreshBuildVolumeStatus();
        }
    });

    connect(deleteFilamentProfileButton_, &QPushButton::clicked, this, [this]() {
        const FilamentProfile *selected = profileCatalog_.selectedFilament();
        if (selected == nullptr) return;
        if (QMessageBox::question(this, "Delete filament profile",
                QString("Delete '%1'?").arg(selected->name)) != QMessageBox::Yes)
            return;
        if (!profileCatalog_.removeFilament(selected->id)) {
            QMessageBox::information(this, "Cannot delete profile",
                "At least one filament profile must remain, or the library could not be saved.");
            return;
        }
        refreshProfileControls();
    });

    connect(deleteProcessProfileButton_, &QPushButton::clicked, this, [this]() {
        const ProcessProfile *selected = profileCatalog_.selectedProcess();
        if (selected == nullptr) return;
        if (QMessageBox::question(this, "Delete process profile",
                QString("Delete '%1'?").arg(selected->name)) != QMessageBox::Yes)
            return;
        if (!profileCatalog_.removeProcess(selected->id)) {
            QMessageBox::information(this, "Cannot delete profile",
                "At least one process profile must remain, or the library could not be saved.");
            return;
        }
        refreshProfileControls();
    });

    refreshProfileControls();
    refreshSceneControls();

    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setWidget(panel);
    scrollArea->setFixedWidth(342);
    return scrollArea;
}

void MainWindow::openModelDialog()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Open 3D model",
        QString(),
        "3D models (*.stl *.3mf)"
    );

    if (!path.isEmpty())
        loadModel(path);
}

bool MainWindow::loadModel(const QString &filePath)
{
    if (!isSupportedModelFile(filePath)) {
        QMessageBox::information(this, "Unsupported file", "Supported formats are STL and 3MF.");
        return false;
    }

    if (modelImportInProgress_) {
        statusBar()->showMessage("A model import is already in progress", 4000);
        return false;
    }

    modelImportInProgress_ = true;
    const QFileInfo fileInfo(filePath);
    statusBar()->showMessage(QString("Importing %1…").arg(fileInfo.fileName()));

    const bool is3mf = fileInfo.suffix().compare("3mf", Qt::CaseInsensitive) == 0;
    QPointer<MainWindow> guardedWindow(this);

    // File parsing and mesh construction run away from the GUI thread. The
    // scene is modified only on the GUI thread after the complete import succeeds.
    QThreadPool::globalInstance()->start(QRunnable::create(
        [guardedWindow, filePath, is3mf]() {
            QVector<ImportedModel> models;
            const QString dimensionUnit = is3mf ? "mm" : "model units";
            QString errorMessage;

            try {
                if (is3mf) {
                    models = ThreeMfImporter::loadObjects(filePath, &errorMessage);
                } else {
                    const QByteArray utf8Path = filePath.toUtf8();
                    vtkNew<vtkSTLReader> reader;
                    reader->SetFileName(utf8Path.constData());
                    reader->MergingOn();
                    reader->Update();

                    auto mesh = vtkSmartPointer<vtkPolyData>::New();
                    mesh->DeepCopy(reader->GetOutput());

                    ImportedModel imported;
                    imported.name = QFileInfo(filePath).completeBaseName();
                    imported.dimensionUnit = "Unspecified (STL)";
                    imported.unitToMillimetres = 0.0;
                    imported.unitChoiceRequired = true;
                    imported.mesh = mesh;
                    models.push_back(imported);
                }
            } catch (const std::exception &exception) {
                errorMessage = QString("The model could not be imported: %1")
                    .arg(QString::fromUtf8(exception.what()));
            } catch (...) {
                errorMessage = "The model could not be imported because an unknown error occurred.";
            }

            if (!guardedWindow)
                return;

            QMetaObject::invokeMethod(
                guardedWindow.data(),
                [guardedWindow, filePath, models, dimensionUnit, errorMessage]() {
                    if (guardedWindow)
                        guardedWindow->finishModelLoad(filePath, models, dimensionUnit, errorMessage);
                },
                Qt::QueuedConnection
            );
        }
    ));

    return true;
}

void MainWindow::finishModelLoad(
    const QString &filePath,
    const QVector<ImportedModel> &models,
    const QString &dimensionUnit,
    const QString &importError)
{
    modelImportInProgress_ = false;

    if (models.isEmpty()) {
        const QString message = importError.isEmpty()
            ? "The file did not contain a readable triangle mesh."
            : importError;
        QMessageBox::warning(this, "Could not open model", message);
        statusBar()->showMessage("Model import failed", 5000);
        return;
    }

    QString errorMessage;
    if (!modelViewport_->addImportedModels(models, dimensionUnit, &errorMessage)) {
        QMessageBox::warning(this, "Could not open model", errorMessage);
        statusBar()->showMessage("Model import failed", 5000);
        return;
    }

    const QFileInfo fileInfo(filePath);
    refreshSceneControls();
    modelStatusLabel_->setText(QString("%1 object(s)").arg(modelViewport_->objectCount()));
    statusBar()->showMessage(
        QString("Imported %1 · %2 object(s)")
            .arg(fileInfo.fileName())
            .arg(models.size()),
        6000
    );
}

void MainWindow::refreshSceneControls()
{
    const QSignalBlocker blocker(objectList_);
    objectList_->clear();

    const QString selectedId = modelViewport_->selectedObjectId();
    int selectedRow = -1;
    int row = 0;

    for (const SceneObject &object : modelViewport_->sceneObjects()) {
        auto *item = new QListWidgetItem(
            object.visible ? object.name : object.name + "  ·  Hidden",
            objectList_
        );
        item->setData(Qt::UserRole, object.id);
        if (object.id == selectedId)
            selectedRow = row;
        ++row;
    }

    if (selectedRow >= 0)
        objectList_->setCurrentRow(selectedRow);

    updateInspectorForSelection();
    modelStatusLabel_->setText(
        modelViewport_->objectCount() == 0
            ? "No models loaded"
            : QString("%1 object(s)").arg(modelViewport_->objectCount())
    );
    refreshBuildVolumeStatus();
}

void MainWindow::updateInspectorForSelection()
{
    const SceneObject *object = modelViewport_->findObject(modelViewport_->selectedObjectId());
    const bool hasSelection = object != nullptr;

    duplicateButton_->setEnabled(hasSelection);
    renameButton_->setEnabled(hasSelection);
    visibilityButton_->setEnabled(hasSelection);
    deleteButton_->setEnabled(hasSelection);

    updatingTransformControls_ = true;
    if (object != nullptr) {
        modelNameLabel_->setText(object->name);
        modelStatsLabel_->setText(modelViewport_->modelSummary());
        visibilityButton_->setText(object->visible ? "Hide" : "Show");

        {
            const QSignalBlocker unitBlock(unitCombo_);
            int unitIndex = 0;
            if (std::abs(object->unitToMillimetres - 1.0) < 0.0001) unitIndex = 1;
            else if (std::abs(object->unitToMillimetres - 10.0) < 0.0001) unitIndex = 2;
            else if (std::abs(object->unitToMillimetres - 25.4) < 0.0001) unitIndex = 3;
            else if (std::abs(object->unitToMillimetres - 1000.0) < 0.0001) unitIndex = 4;
            unitCombo_->setCurrentIndex(unitIndex);
        }
        unitCombo_->setEnabled(object->unitChoiceRequired);
        positionUnitsLabel_->setText(
            object->unitToMillimetres > 0.0
                ? QString("POSITION  ·  %1").arg(object->dimensionUnit)
                : "POSITION  ·  choose model units"
        );

        const double positionValues[3]{
            object->transform.position.x,
            object->transform.position.y,
            object->transform.position.z
        };
        const double rotationValues[3]{
            object->transform.rotation.x,
            object->transform.rotation.y,
            object->transform.rotation.z
        };
        const double scaleValues[3]{
            object->transform.scale.x,
            object->transform.scale.y,
            object->transform.scale.z
        };

        for (int axis = 0; axis < 3; ++axis) {
            const QSignalBlocker pBlock(positionInputs_[axis]);
            const QSignalBlocker rBlock(rotationInputs_[axis]);
            const QSignalBlocker sBlock(scaleInputs_[axis]);
            positionInputs_[axis]->setValue(positionValues[axis]);
            rotationInputs_[axis]->setValue(rotationValues[axis]);
            scaleInputs_[axis]->setValue(scaleValues[axis]);
            positionInputs_[axis]->setEnabled(true);
            rotationInputs_[axis]->setEnabled(true);
            scaleInputs_[axis]->setEnabled(true);
        }
    } else {
        modelNameLabel_->setText("No model selected");
        modelStatsLabel_->setText("Import an STL or 3MF mesh to begin.");
        const QSignalBlocker unitBlock(unitCombo_);
        unitCombo_->setCurrentIndex(0);
        unitCombo_->setEnabled(false);
        positionUnitsLabel_->setText("POSITION  ·  model units");
        for (int axis = 0; axis < 3; ++axis) {
            positionInputs_[axis]->setEnabled(false);
            rotationInputs_[axis]->setEnabled(false);
            scaleInputs_[axis]->setEnabled(false);
        }
    }
    updatingTransformControls_ = false;
}

void MainWindow::applySelectedTransformFromControls()
{
    if (modelViewport_->selectedObjectId().isEmpty())
        return;

    SceneTransform transform;
    transform.position = {
        positionInputs_[0]->value(),
        positionInputs_[1]->value(),
        positionInputs_[2]->value()
    };
    transform.rotation = {
        rotationInputs_[0]->value(),
        rotationInputs_[1]->value(),
        rotationInputs_[2]->value()
    };
    transform.scale = {
        scaleInputs_[0]->value(),
        scaleInputs_[1]->value(),
        scaleInputs_[2]->value()
    };

    if (modelViewport_->setSelectedTransform(transform)) {
        modelStatsLabel_->setText(modelViewport_->modelSummary());
        refreshBuildVolumeStatus();
    }
}

void MainWindow::refreshProfileControls()
{
    updatingProfileControls_ = true;
    const QSignalBlocker printerBlock(printerProfileCombo_);
    const QSignalBlocker filamentBlock(filamentProfileCombo_);
    const QSignalBlocker processBlock(processProfileCombo_);

    printerProfileCombo_->clear();
    for (const PrinterProfile &profile : profileCatalog_.printers())
        printerProfileCombo_->addItem(profile.name, profile.id);
    if (const PrinterProfile *selected = profileCatalog_.selectedPrinter())
        printerProfileCombo_->setCurrentIndex(printerProfileCombo_->findData(selected->id));

    filamentProfileCombo_->clear();
    for (const FilamentProfile &profile : profileCatalog_.filaments())
        filamentProfileCombo_->addItem(profile.name, profile.id);
    if (const FilamentProfile *selected = profileCatalog_.selectedFilament())
        filamentProfileCombo_->setCurrentIndex(filamentProfileCombo_->findData(selected->id));

    processProfileCombo_->clear();
    for (const ProcessProfile &profile : profileCatalog_.processes())
        processProfileCombo_->addItem(profile.name, profile.id);
    if (const ProcessProfile *selected = profileCatalog_.selectedProcess())
        processProfileCombo_->setCurrentIndex(processProfileCombo_->findData(selected->id));

    if (const PrinterProfile *profile = profileCatalog_.selectedPrinter()) {
        printerDetailsLabel_->setText(
            QString("%1 × %2 × %3 mm · %4 mm nozzle")
                .arg(profile->bedWidthMm, 0, 'f', 0)
                .arg(profile->bedDepthMm, 0, 'f', 0)
                .arg(profile->maxHeightMm, 0, 'f', 0)
                .arg(profile->nozzleDiameterMm, 0, 'f', 1)
        );
        if (buildPlateStatusLabel_ != nullptr) {
            buildPlateStatusLabel_->setText(
                QString("REFERENCE PLATE  ·  %1 × %2 MM  ·  MAX Z %3 MM")
                    .arg(profile->bedWidthMm, 0, 'f', 0)
                    .arg(profile->bedDepthMm, 0, 'f', 0)
                    .arg(profile->maxHeightMm, 0, 'f', 0)
            );
        }
        if (buildPlateStatusLabel_ != nullptr) {
            buildPlateStatusLabel_->setText(
                QString("REFERENCE PLATE  ·  %1 × %2 MM  ·  MAX Z %3 MM")
                    .arg(profile->bedWidthMm, 0, 'f', 0)
                    .arg(profile->bedDepthMm, 0, 'f', 0)
                    .arg(profile->maxHeightMm, 0, 'f', 0)
            );
        }
    }

    if (const FilamentProfile *profile = profileCatalog_.selectedFilament()) {
        filamentDetailsLabel_->setText(
            QString("%1 · %2 mm · nozzle %3 °C · bed %4 °C · fan %5%")
                .arg(profile->material)
                .arg(profile->diameterMm, 0, 'f', 2)
                .arg(profile->nozzleTemperatureC)
                .arg(profile->bedTemperatureC)
                .arg(profile->coolingFanPercent)
        );
    }

    if (const ProcessProfile *profile = profileCatalog_.selectedProcess()) {
        processDetailsLabel_->setText(
            QString("Layer %1 mm · %2 walls · %3% infill · %4 mm/s")
                .arg(profile->layerHeightMm, 0, 'f', 2)
                .arg(profile->wallCount)
                .arg(profile->infillPercent)
                .arg(profile->printSpeedMmPerSecond, 0, 'f', 0)
        );
    }

    updatingProfileControls_ = false;
}

void MainWindow::refreshBuildVolumeStatus(bool showDetails)
{
    const PrinterProfile *printer = profileCatalog_.selectedPrinter();
    if (printer == nullptr) {
        buildVolumeStatusLabel_->setText("Select a printer profile to check the build volume.");
        return;
    }

    if (modelViewport_->sceneObjects().isEmpty()) {
        buildVolumeStatusLabel_->setText("No models to check.");
        return;
    }

    const auto results = BuildVolumeValidator::validate(
        modelViewport_->sceneObjects(),
        *printer
    );

    int outsideCount = 0;
    int unitsRequiredCount = 0;
    int checkedCount = 0;
    QStringList details;

    for (const BuildVolumeItemResult &result : results) {
        if (result.message.startsWith("Hidden object"))
            continue;

        if (result.state == BuildVolumeState::WithinVolume)
            ++checkedCount;
        else if (result.state == BuildVolumeState::OutOfBounds)
            ++outsideCount;
        else
            ++unitsRequiredCount;

        details.push_back(QString("%1: %2").arg(result.objectName, result.message));
    }

    const QString summary = (outsideCount > 0 || unitsRequiredCount > 0)
        ? QString("Fit check: %1 outside · %2 need units").arg(outsideCount).arg(unitsRequiredCount)
        : QString("Fit check: %1 object(s) inside volume").arg(checkedCount);

    buildVolumeStatusLabel_->setText(summary);
    buildVolumeStatusLabel_->setToolTip(details.join("\n"));

    if (showDetails) {
        QMessageBox::information(
            this,
            "Build volume check",
            QString("%1\n\nPrinter: %2\nBuild volume: %3 × %4 × %5 mm\n\n%6")
                .arg(summary)
                .arg(printer->name)
                .arg(printer->bedWidthMm, 0, 'f', 0)
                .arg(printer->bedDepthMm, 0, 'f', 0)
                .arg(printer->maxHeightMm, 0, 'f', 0)
                .arg(details.join("\n"))
        );
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        event->ignore();
        return;
    }

    const auto urls = event->mimeData()->urls();
    if (urls.size() == 1 && urls.first().isLocalFile() &&
        isSupportedModelFile(urls.first().toLocalFile())) {
        event->acceptProposedAction();
        return;
    }

    event->ignore();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const auto urls = event->mimeData()->urls();
    if (urls.size() == 1 && urls.first().isLocalFile() &&
        isSupportedModelFile(urls.first().toLocalFile()) &&
        loadModel(urls.first().toLocalFile())) {
        event->acceptProposedAction();
        return;
    }

    event->ignore();
}
