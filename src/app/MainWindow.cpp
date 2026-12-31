#include "MainWindow.h"
#include "Theme.h"
#include "import/ThreeMfImporter.h"
#include "viewport/ModelViewport.h"

#include <QAction>
#include <QByteArray>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QMetaObject>
#include <QMimeData>
#include <QPointer>
#include <QPushButton>
#include <QRunnable>
#include <QStatusBar>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <vtkNew.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>
#include <vtkSTLReader.h>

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
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kestrane Slicer");
    resize(1440, 900);
    setMinimumSize(1100, 700);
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
    layout->addWidget(makeLabel("SLICER  ·  0.3.0", "Muted"));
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
    heading->addWidget(makeLabel("Prepare your model", "SectionTitle"));
    heading->addWidget(makeLabel("Inspect geometry before configuring a print.", "Muted"));
    top->addLayout(heading);
    top->addStretch();

    auto *openFileButton = makeButton("Open file");
    connect(openFileButton, &QPushButton::clicked, this, &MainWindow::openModelDialog);
    top->addWidget(openFileButton);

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
    status->addWidget(makeLabel("REFERENCE PLATE  ·  220 × 220 UNITS", "Muted"));
    status->addStretch();
    modelStatusLabel_ = makeLabel("No model loaded", "Muted");
    status->addWidget(modelStatusLabel_);
    layout->addLayout(status);

    return container;
}

QWidget *MainWindow::createInspector()
{
    auto *panel = new QFrame;
    panel->setObjectName("Inspector");
    panel->setFixedWidth(270);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 24, 18, 18);
    layout->setSpacing(14);

    layout->addWidget(makeLabel("Print setup", "SectionTitle"));
    layout->addWidget(makeLabel("PRINTER", "Muted"));
    auto *printerButton = makeButton("Select a printer  ▾");
    printerButton->setEnabled(false);
    layout->addWidget(printerButton);

    layout->addWidget(makeLabel("FILAMENT", "Muted"));
    auto *filamentButton = makeButton("Select filament  ▾");
    filamentButton->setEnabled(false);
    layout->addWidget(filamentButton);

    layout->addWidget(makeLabel("PROCESS", "Muted"));
    auto *processButton = makeButton("Standard quality  ▾");
    processButton->setEnabled(false);
    layout->addWidget(processButton);

    layout->addSpacing(8);
    layout->addWidget(makeLabel("MODEL", "SectionTitle"));
    modelNameLabel_ = makeLabel("No model selected");
    modelNameLabel_->setWordWrap(true);
    layout->addWidget(modelNameLabel_);

    modelStatsLabel_ = makeLabel("Import an STL or 3MF mesh to inspect its geometry.");
    modelStatsLabel_->setObjectName("Muted");
    modelStatsLabel_->setWordWrap(true);
    layout->addWidget(modelStatsLabel_);

    layout->addStretch();

    auto *note = makeLabel("STL and 3MF mesh import are available. Slicing and advanced material data are still in development.");
    note->setObjectName("Muted");
    note->setWordWrap(true);
    layout->addWidget(note);

    return panel;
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
    // viewport is updated later on the GUI thread after the mesh is validated.
    QThreadPool::globalInstance()->start(QRunnable::create(
        [guardedWindow, filePath, is3mf]() {
            vtkSmartPointer<vtkPolyData> mesh;
            QString dimensionUnit = is3mf ? "mm" : "model units";
            QString errorMessage;

            try {
                if (is3mf) {
                    mesh = ThreeMfImporter::load(filePath, &errorMessage);
                } else {
                    const QByteArray utf8Path = filePath.toUtf8();
                    vtkNew<vtkSTLReader> reader;
                    reader->SetFileName(utf8Path.constData());
                    reader->MergingOn();
                    reader->Update();

                    mesh = vtkSmartPointer<vtkPolyData>::New();
                    mesh->DeepCopy(reader->GetOutput());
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
                [guardedWindow, filePath, mesh, dimensionUnit, errorMessage]() {
                    if (guardedWindow)
                        guardedWindow->finishModelLoad(filePath, mesh.GetPointer(), dimensionUnit, errorMessage);
                },
                Qt::QueuedConnection
            );
        }
    ));

    return true;
}

void MainWindow::finishModelLoad(
    const QString &filePath,
    vtkPolyData *mesh,
    const QString &dimensionUnit,
    const QString &importError)
{
    modelImportInProgress_ = false;

    QString errorMessage = importError;
    if (mesh == nullptr && errorMessage.isEmpty())
        errorMessage = "The file did not contain a readable triangle mesh.";

    if (mesh == nullptr) {
        QMessageBox::warning(this, "Could not open model", errorMessage);
        statusBar()->showMessage("Model import failed", 5000);
        return;
    }

    if (!modelViewport_->displayImportedModel(mesh, dimensionUnit, &errorMessage)) {
        QMessageBox::warning(this, "Could not open model", errorMessage);
        statusBar()->showMessage("Model import failed", 5000);
        return;
    }

    const QFileInfo fileInfo(filePath);
    modelNameLabel_->setText(fileInfo.fileName());
    modelStatsLabel_->setText(modelViewport_->modelSummary());
    modelStatusLabel_->setText(fileInfo.fileName());
    statusBar()->showMessage(QString("Loaded %1").arg(fileInfo.fileName()), 5000);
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
