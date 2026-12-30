#include "ModelViewport.h"
#include "import/ThreeMfImporter.h"

#include <QByteArray>
#include <QLabel>
#include <QStackedLayout>
#include <QVTKOpenGLNativeWidget.h>

#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkCellArray.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkPlaneSource.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPoints.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSTLReader.h>
#include <vtkTransform.h>

#include <cmath>

ModelViewport::ModelViewport(QWidget *parent)
    : QWidget(parent),
      renderWindow_(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New()),
      renderer_(vtkSmartPointer<vtkRenderer>::New()),
      modelData_(vtkSmartPointer<vtkPolyData>::New()),
      modelMapper_(vtkSmartPointer<vtkPolyDataMapper>::New()),
      modelActor_(vtkSmartPointer<vtkActor>::New())
{
    auto *stack = new QStackedLayout(this);
    stack->setContentsMargins(0, 0, 0, 0);
    stack->setStackingMode(QStackedLayout::StackAll);

    vtkWidget_ = new QVTKOpenGLNativeWidget(this);
    vtkWidget_->setFocusPolicy(Qt::StrongFocus);
    vtkWidget_->setRenderWindow(renderWindow_);
    stack->addWidget(vtkWidget_);

    emptyState_ = new QLabel(
        "◇\n\nYour build plate is waiting\n\nDrop an STL file here, or choose Open file.",
        this
    );
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setAttribute(Qt::WA_TransparentForMouseEvents);
    emptyState_->setStyleSheet(
        "QLabel { color: #AAB1BC; background: transparent; font-size: 12pt; }"
    );
    stack->addWidget(emptyState_);

    renderer_->SetBackground(0.045, 0.052, 0.067);
    renderer_->SetBackground2(0.105, 0.12, 0.15);
    renderer_->SetGradientBackground(true);
    renderWindow_->AddRenderer(renderer_);

    createReferenceBuildPlate();

    modelMapper_->ScalarVisibilityOff();
    modelActor_->SetMapper(modelMapper_);
    modelActor_->GetProperty()->SetColor(0.72, 0.78, 0.86);
    modelActor_->GetProperty()->SetAmbient(0.18);
    modelActor_->GetProperty()->SetDiffuse(0.78);
    modelActor_->GetProperty()->SetSpecular(0.28);
    modelActor_->GetProperty()->SetSpecularPower(36.0);
    modelActor_->VisibilityOff();
    renderer_->AddActor(modelActor_);

    auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    if (auto *interactor = vtkWidget_->interactor()) {
        interactor->SetInteractorStyle(style);
        renderWindow_->SetInteractor(interactor);
    }

    resetCamera();
}

void ModelViewport::createReferenceBuildPlate()
{
    // Visual reference only; real dimensions will come from a printer profile.
    vtkNew<vtkPlaneSource> plateSource;
    plateSource->SetOrigin(-110.0, -110.0, -0.8);
    plateSource->SetPoint1(110.0, -110.0, -0.8);
    plateSource->SetPoint2(-110.0, 110.0, -0.8);
    plateSource->SetXResolution(1);
    plateSource->SetYResolution(1);
    plateSource->Update();

    vtkNew<vtkPolyDataMapper> plateMapper;
    plateMapper->SetInputConnection(plateSource->GetOutputPort());

    vtkNew<vtkActor> plateActor;
    plateActor->SetMapper(plateMapper);
    plateActor->GetProperty()->SetColor(0.13, 0.15, 0.18);
    plateActor->GetProperty()->SetAmbient(0.65);
    plateActor->GetProperty()->SetDiffuse(0.35);
    renderer_->AddActor(plateActor);

    vtkNew<vtkPoints> points;
    vtkNew<vtkCellArray> lines;

    const auto addLine = [&points, &lines](double x1, double y1, double x2, double y2) {
        const vtkIdType first = points->InsertNextPoint(x1, y1, -0.45);
        const vtkIdType second = points->InsertNextPoint(x2, y2, -0.45);
        lines->InsertNextCell(2);
        lines->InsertCellPoint(first);
        lines->InsertCellPoint(second);
    };

    for (int coordinate = -100; coordinate <= 100; coordinate += 10) {
        addLine(static_cast<double>(coordinate), -100.0,
                static_cast<double>(coordinate), 100.0);
        addLine(-100.0, static_cast<double>(coordinate),
                100.0, static_cast<double>(coordinate));
    }

    addLine(-110.0, -110.0, 110.0, -110.0);
    addLine(110.0, -110.0, 110.0, 110.0);
    addLine(110.0, 110.0, -110.0, 110.0);
    addLine(-110.0, 110.0, -110.0, -110.0);

    vtkNew<vtkPolyData> gridData;
    gridData->SetPoints(points);
    gridData->SetLines(lines);

    vtkNew<vtkPolyDataMapper> gridMapper;
    gridMapper->SetInputData(gridData);

    vtkNew<vtkActor> gridActor;
    gridActor->SetMapper(gridMapper);
    gridActor->GetProperty()->SetColor(0.27, 0.31, 0.37);
    gridActor->GetProperty()->SetLineWidth(1.0);
    renderer_->AddActor(gridActor);
}

bool ModelViewport::loadStlFile(const QString &filePath, QString *errorMessage)
{
    const QByteArray utf8Path = filePath.toUtf8();

    vtkNew<vtkSTLReader> reader;
    reader->SetFileName(utf8Path.constData());
    reader->MergingOn();
    reader->Update();

    return displayModel(reader->GetOutput(), "model units", errorMessage);
}

bool ModelViewport::load3mfFile(const QString &filePath, QString *errorMessage)
{
    auto mesh = ThreeMfImporter::load(filePath, errorMessage);
    if (!mesh)
        return false;

    return displayModel(mesh.GetPointer(), "mm", errorMessage);
}

bool ModelViewport::displayModel(
    vtkPolyData *output,
    const QString &dimensionUnit,
    QString *errorMessage)
{
    if (output == nullptr || output->GetNumberOfPoints() == 0 ||
        output->GetNumberOfPolys() == 0) {
        if (errorMessage != nullptr)
            *errorMessage = "The file did not contain a readable triangle mesh.";
        return false;
    }

    double bounds[6]{};
    output->GetBounds(bounds);
    for (double bound : bounds) {
        if (!std::isfinite(bound)) {
            if (errorMessage != nullptr)
                *errorMessage = "The model contains invalid geometry coordinates.";
            return false;
        }
    }

    modelData_->DeepCopy(output);
    modelMapper_->SetInputData(modelData_);

    const double centerX = (bounds[0] + bounds[1]) * 0.5;
    const double centerY = (bounds[2] + bounds[3]) * 0.5;
    const double bottomZ = bounds[4];

    vtkNew<vtkTransform> placement;
    placement->Translate(-centerX, -centerY, -bottomZ);
    modelActor_->SetUserTransform(placement);
    modelActor_->VisibilityOn();

    vertexCount_ = static_cast<qlonglong>(modelData_->GetNumberOfPoints());
    triangleCount_ = static_cast<qlonglong>(modelData_->GetNumberOfPolys());
    sizeX_ = bounds[1] - bounds[0];
    sizeY_ = bounds[3] - bounds[2];
    sizeZ_ = bounds[5] - bounds[4];
    dimensionUnit_ = dimensionUnit;

    emptyState_->hide();
    resetCamera();
    return true;
}

QString ModelViewport::modelSummary() const
{
    return QString("%1 vertices\n%2 triangles\nBounding box: %3 × %4 × %5 %6")
        .arg(vertexCount_)
        .arg(triangleCount_)
        .arg(sizeX_, 0, 'f', 2)
        .arg(sizeY_, 0, 'f', 2)
        .arg(sizeZ_, 0, 'f', 2)
        .arg(dimensionUnit_);
}

void ModelViewport::clearModel()
{
    modelMapper_->SetInputData(nullptr);
    modelActor_->VisibilityOff();
    vertexCount_ = 0;
    triangleCount_ = 0;
    sizeX_ = 0.0;
    sizeY_ = 0.0;
    sizeZ_ = 0.0;
    emptyState_->show();
    resetCamera();
}

void ModelViewport::resetCamera()
{
    auto *camera = renderer_->GetActiveCamera();
    camera->SetPosition(310.0, -360.0, 300.0);
    camera->SetFocalPoint(0.0, 0.0, 35.0);
    camera->SetViewUp(0.0, 0.0, 1.0);
    camera->SetViewAngle(30.0);
    renderer_->ResetCamera();
    renderer_->ResetCameraClippingRange();

    // Avoid rendering before QOpenGLWidget has created its context.
    if (vtkWidget_ != nullptr && vtkWidget_->isValid())
        renderWindow_->Render();
}
