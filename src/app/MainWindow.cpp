#include "MainWindow.h"
#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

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
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kestrane Slicer");
    resize(1440, 900);
    setMinimumSize(1100, 700);
    setStyleSheet(QString::fromUtf8(Kestrane::Theme::stylesheet));

    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    layout->addWidget(createSidebar());
    layout->addWidget(createViewport(), 1);
    layout->addWidget(createInspector());

    setCentralWidget(central);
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
    layout->addWidget(makeLabel("SLICER  ·  0.1.0", "Muted"));
    layout->addSpacing(24);
    layout->addWidget(makeLabel("WORKSPACE", "Muted"));
    layout->addWidget(makeButton("  Prepare"));
    layout->addWidget(makeButton("  Preview"));
    layout->addWidget(makeButton("  Device"));
    layout->addSpacing(18);
    layout->addWidget(makeLabel("PROJECT", "Muted"));
    layout->addWidget(makeButton("  Open model"));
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
    heading->addWidget(makeLabel("Import a model to begin a new print.", "Muted"));
    top->addLayout(heading);
    top->addStretch();
    top->addWidget(makeButton("Open file"));
    top->addWidget(makeButton("Slice", true));
    layout->addLayout(top);

    auto *viewport = new QFrame;
    viewport->setObjectName("Viewport");
    auto *viewportLayout = new QVBoxLayout(viewport);
    viewportLayout->setAlignment(Qt::AlignCenter);
    viewportLayout->setSpacing(10);

    auto *symbol = makeLabel("◇");
    symbol->setAlignment(Qt::AlignCenter);
    symbol->setStyleSheet("font-size: 48pt; color: #69717D;");
    viewportLayout->addWidget(symbol);

    auto *emptyTitle = makeLabel("Your build plate is waiting");
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyTitle->setStyleSheet("font-size: 15pt; font-weight: 600;");
    viewportLayout->addWidget(emptyTitle);

    auto *hint = makeLabel("Drop an STL or 3MF file here, or choose Open file.");
    hint->setObjectName("Muted");
    hint->setAlignment(Qt::AlignCenter);
    viewportLayout->addWidget(hint);
    viewportLayout->addWidget(makeButton("Choose a model"), 0, Qt::AlignHCenter);

    layout->addWidget(viewport, 1);

    auto *status = new QHBoxLayout;
    status->addWidget(makeLabel("BUILD PLATE  ·  NOT CONFIGURED", "Muted"));
    status->addStretch();
    status->addWidget(makeLabel("No model loaded", "Muted"));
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
    layout->addWidget(makeButton("Select a printer  ▾"));
    layout->addWidget(makeLabel("FILAMENT", "Muted"));
    layout->addWidget(makeButton("Select filament  ▾"));
    layout->addWidget(makeLabel("PROCESS", "Muted"));
    layout->addWidget(makeButton("Standard quality  ▾"));
    layout->addSpacing(8);
    layout->addWidget(makeLabel("MODEL", "SectionTitle"));
    layout->addWidget(makeLabel("No model selected", "Muted"));
    layout->addStretch();

    auto *note = makeLabel("Slicing is not available yet.\nThis build is the UI foundation.");
    note->setObjectName("Muted");
    note->setWordWrap(true);
    layout->addWidget(note);

    return panel;
}
