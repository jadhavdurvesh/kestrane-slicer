#include "ModelViewport.h"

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
#include <vtkTransform.h>

#include <algorithm>
#include <cmath>
#include <limits>

ModelViewport::ModelViewport(QWidget *parent)
    : QWidget(parent),
      renderWindow_(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New()),
      renderer_(vtkSmartPointer<vtkRenderer>::New())
{
    auto *stack = new QStackedLayout(this);
    stack->setContentsMargins(0, 0, 0, 0);
    stack->setStackingMode(QStackedLayout::StackAll);

    vtkWidget_ = new QVTKOpenGLNativeWidget(this);
    vtkWidget_->setFocusPolicy(Qt::StrongFocus);
    vtkWidget_->setRenderWindow(renderWindow_);
    stack->addWidget(vtkWidget_);

    emptyState_ = new QLabel(
        "◇\n\nYour build plate is waiting\n\nDrop an STL or 3MF file here, or choose Open file.",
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

    auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    if (auto *interactor = vtkWidget_->interactor()) {
        interactor->SetInteractorStyle(style);
        renderWindow_->SetInteractor(interactor);
    }

    resetCamera();
}

void ModelViewport::createReferenceBuildPlate()
{
    if (buildPlateActor_)
        renderer_->RemoveActor(buildPlateActor_);
    if (buildGridActor_)
        renderer_->RemoveActor(buildGridActor_);

    const double halfWidth = buildWidthMm_ * 0.5;
    const double halfDepth = buildDepthMm_ * 0.5;

    vtkNew<vtkPlaneSource> plateSource;
    plateSource->SetOrigin(-halfWidth, -halfDepth, -0.8);
    plateSource->SetPoint1(halfWidth, -halfDepth, -0.8);
    plateSource->SetPoint2(-halfWidth, halfDepth, -0.8);
    plateSource->SetXResolution(1);
    plateSource->SetYResolution(1);
    plateSource->Update();

    vtkNew<vtkPolyDataMapper> plateMapper;
    plateMapper->SetInputConnection(plateSource->GetOutputPort());

    buildPlateActor_ = vtkSmartPointer<vtkActor>::New();
    buildPlateActor_->SetMapper(plateMapper);
    buildPlateActor_->GetProperty()->SetColor(0.13, 0.15, 0.18);
    buildPlateActor_->GetProperty()->SetAmbient(0.65);
    buildPlateActor_->GetProperty()->SetDiffuse(0.35);
    renderer_->AddActor(buildPlateActor_);

    vtkNew<vtkPoints> points;
    vtkNew<vtkCellArray> lines;

    const auto addLine = [&points, &lines](double x1, double y1, double x2, double y2) {
        const vtkIdType first = points->InsertNextPoint(x1, y1, -0.45);
        const vtkIdType second = points->InsertNextPoint(x2, y2, -0.45);
        lines->InsertNextCell(2);
        lines->InsertCellPoint(first);
        lines->InsertCellPoint(second);
    };

    for (double x = std::ceil(-halfWidth / 10.0) * 10.0; x <= halfWidth; x += 10.0)
        addLine(x, -halfDepth, x, halfDepth);

    for (double y = std::ceil(-halfDepth / 10.0) * 10.0; y <= halfDepth; y += 10.0)
        addLine(-halfWidth, y, halfWidth, y);

    addLine(-halfWidth, -halfDepth, halfWidth, -halfDepth);
    addLine(halfWidth, -halfDepth, halfWidth, halfDepth);
    addLine(halfWidth, halfDepth, -halfWidth, halfDepth);
    addLine(-halfWidth, halfDepth, -halfWidth, -halfDepth);

    vtkNew<vtkPolyData> gridData;
    gridData->SetPoints(points);
    gridData->SetLines(lines);

    vtkNew<vtkPolyDataMapper> gridMapper;
    gridMapper->SetInputData(gridData);

    buildGridActor_ = vtkSmartPointer<vtkActor>::New();
    buildGridActor_->SetMapper(gridMapper);
    buildGridActor_->GetProperty()->SetColor(0.27, 0.31, 0.37);
    buildGridActor_->GetProperty()->SetLineWidth(1.0);
    renderer_->AddActor(buildGridActor_);

    if (vtkWidget_ != nullptr && vtkWidget_->isValid())
        renderWindow_->Render();
}

bool ModelViewport::isValidMesh(vtkPolyData *mesh, QString *errorMessage) const
{
    if (mesh == nullptr || mesh->GetNumberOfPoints() == 0 ||
        mesh->GetNumberOfPolys() == 0) {
        if (errorMessage != nullptr)
            *errorMessage = "The imported item does not contain a triangle mesh.";
        return false;
    }

    double bounds[6]{};
    mesh->GetBounds(bounds);
    for (double bound : bounds) {
        if (!std::isfinite(bound)) {
            if (errorMessage != nullptr)
                *errorMessage = "The model contains invalid geometry coordinates.";
            return false;
        }
    }
    return true;
}

bool ModelViewport::addImportedModels(
    const QVector<ImportedModel> &models,
    const QString &dimensionUnit,
    QString *errorMessage)
{
    if (models.isEmpty()) {
        if (errorMessage != nullptr)
            *errorMessage = "The import did not produce any model objects.";
        return false;
    }

    double incomingBounds[6]{
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::lowest(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::lowest(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::lowest()
    };

    for (const ImportedModel &model : models) {
        if (!isValidMesh(model.mesh, errorMessage))
            return false;

        double bounds[6]{};
        model.mesh->GetBounds(bounds);
        incomingBounds[0] = std::min(incomingBounds[0], bounds[0]);
        incomingBounds[1] = std::max(incomingBounds[1], bounds[1]);
        incomingBounds[2] = std::min(incomingBounds[2], bounds[2]);
        incomingBounds[3] = std::max(incomingBounds[3], bounds[3]);
        incomingBounds[4] = std::min(incomingBounds[4], bounds[4]);
        incomingBounds[5] = std::max(incomingBounds[5], bounds[5]);
    }

    SceneVector3 originOffset{};
    bool incomingUnitsComparable = true;
    double incomingUnitScale = models.first().unitToMillimetres;
    if (incomingUnitScale <= 0.0)
        incomingUnitsComparable = false;
    for (const ImportedModel &model : models) {
        if (model.unitToMillimetres <= 0.0 ||
            std::abs(model.unitToMillimetres - incomingUnitScale) > 0.0001) {
            incomingUnitsComparable = false;
            break;
        }
    }

    bool existingUnitsComparable = !scene_.isEmpty();
    for (const SceneObject &object : scene_.objects()) {
        if (object.unitToMillimetres <= 0.0 ||
            std::abs(object.unitToMillimetres - incomingUnitScale) > 0.0001) {
            existingUnitsComparable = false;
            break;
        }
    }

    if (scene_.isEmpty() || !incomingUnitsComparable || !existingUnitsComparable) {
        // Do not mix unresolved or differently scaled model coordinates when
        // arranging imports. Their own geometry is centred; the user can place
        // them after choosing units in the inspector.
        originOffset.x = -(incomingBounds[0] + incomingBounds[1]) * 0.5;
        originOffset.y = -(incomingBounds[2] + incomingBounds[3]) * 0.5;
        originOffset.z = -incomingBounds[4];
    } else {
        double existingBounds[6]{
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::lowest(),
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::lowest(),
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::lowest()
        };

        for (const SceneObject &object : scene_.objects()) {
            auto actor = actors_.value(object.id);
            if (!actor)
                continue;
            double bounds[6]{};
            actor->GetBounds(bounds);
            existingBounds[0] = std::min(existingBounds[0], bounds[0]);
            existingBounds[1] = std::max(existingBounds[1], bounds[1]);
            existingBounds[2] = std::min(existingBounds[2], bounds[2]);
            existingBounds[3] = std::max(existingBounds[3], bounds[3]);
            existingBounds[4] = std::min(existingBounds[4], bounds[4]);
            existingBounds[5] = std::max(existingBounds[5], bounds[5]);
        }

        const double existingCenterY = (existingBounds[2] + existingBounds[3]) * 0.5;
        const double incomingCenterY = (incomingBounds[2] + incomingBounds[3]) * 0.5;
        const double inverseUnitScale = 1.0 / incomingUnitScale;
        originOffset.x = existingBounds[1] * inverseUnitScale + 20.0 * inverseUnitScale - incomingBounds[0];
        originOffset.y = existingCenterY * inverseUnitScale - incomingCenterY;
        originOffset.z = -incomingBounds[4];
    }

    for (const ImportedModel &model : models) {
        const QString objectUnit = model.dimensionUnit.isEmpty() ? dimensionUnit : model.dimensionUnit;
        const QString id = scene_.addObject(
            model.name,
            model.mesh,
            originOffset,
            objectUnit,
            model.unitToMillimetres,
            model.unitChoiceRequired
        );
        const SceneObject *object = scene_.find(id);
        if (object == nullptr) {
            if (errorMessage != nullptr)
                *errorMessage = "Kestrane could not add an imported mesh to the scene.";
            return false;
        }
        createActorForObject(*object);
        selectedObjectId_ = id;
    }

    emptyState_->hide();
    updateSelectionAppearance();
    fitToView();
    return true;
}

void ModelViewport::createActorForObject(const SceneObject &object)
{
    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(object.mesh);
    mapper->ScalarVisibilityOff();

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(0.72, 0.78, 0.86);
    actor->GetProperty()->SetAmbient(0.18);
    actor->GetProperty()->SetDiffuse(0.78);
    actor->GetProperty()->SetSpecular(0.28);
    actor->GetProperty()->SetSpecularPower(36.0);

    renderer_->AddActor(actor);
    actors_.insert(object.id, actor);
    applyObjectTransform(object);
}

void ModelViewport::applyObjectTransform(const SceneObject &object)
{
    auto actor = actors_.value(object.id);
    if (!actor)
        return;

    const double unitScale = object.unitToMillimetres > 0.0
        ? object.unitToMillimetres
        : 1.0;
    double bounds[6]{};
    object.mesh->GetBounds(bounds);
    const double pivotX = (bounds[0] + bounds[1]) * 0.5;
    const double pivotY = (bounds[2] + bounds[3]) * 0.5;
    const double pivotZ = (bounds[4] + bounds[5]) * 0.5;

    vtkNew<vtkTransform> transform;
    transform->PreMultiply();
    // M = unitScale * T(offset + position) * T(pivot) *
    //     Rz * Ry * Rx * Scale * T(-pivot).
    transform->Translate(-pivotX, -pivotY, -pivotZ);
    transform->Scale(
        object.transform.scale.x,
        object.transform.scale.y,
        object.transform.scale.z
    );
    transform->RotateX(object.transform.rotation.x);
    transform->RotateY(object.transform.rotation.y);
    transform->RotateZ(object.transform.rotation.z);
    transform->Translate(pivotX, pivotY, pivotZ);
    transform->Translate(
        object.originOffset.x + object.transform.position.x,
        object.originOffset.y + object.transform.position.y,
        object.originOffset.z + object.transform.position.z
    );
    transform->Scale(unitScale, unitScale, unitScale);

    actor->SetUserTransform(transform);
    actor->SetVisibility(object.visible ? 1 : 0);
    if (vtkWidget_ != nullptr && vtkWidget_->isValid())
        renderWindow_->Render();
}

int ModelViewport::objectCount() const
{
    return scene_.count();
}

const QVector<SceneObject> &ModelViewport::sceneObjects() const
{
    return scene_.objects();
}

const SceneObject *ModelViewport::findObject(const QString &objectId) const
{
    return scene_.find(objectId);
}

QString ModelViewport::selectedObjectId() const
{
    return selectedObjectId_;
}

bool ModelViewport::selectObject(const QString &objectId)
{
    if (scene_.find(objectId) == nullptr)
        return false;

    selectedObjectId_ = objectId;
    updateSelectionAppearance();
    return true;
}

QString ModelViewport::duplicateSelectedObject()
{
    const QString duplicateId = scene_.duplicateObject(selectedObjectId_);
    if (duplicateId.isEmpty())
        return {};

    const SceneObject *object = scene_.find(duplicateId);
    if (object == nullptr)
        return {};

    createActorForObject(*object);
    selectedObjectId_ = duplicateId;
    updateSelectionAppearance();
    fitToView();
    return duplicateId;
}

bool ModelViewport::deleteSelectedObject()
{
    if (selectedObjectId_.isEmpty())
        return false;

    const QString removedId = selectedObjectId_;
    auto actor = actors_.value(removedId);
    if (actor)
        renderer_->RemoveActor(actor);

    actors_.remove(removedId);
    if (!scene_.removeObject(removedId))
        return false;

    selectedObjectId_.clear();
    if (!scene_.isEmpty())
        selectedObjectId_ = scene_.objects().last().id;

    if (scene_.isEmpty())
        emptyState_->show();

    updateSelectionAppearance();
    fitToView();
    return true;
}

bool ModelViewport::renameSelectedObject(const QString &name)
{
    return scene_.renameObject(selectedObjectId_, name);
}

bool ModelViewport::setSelectedObjectVisible(bool visible)
{
    if (!scene_.setVisible(selectedObjectId_, visible))
        return false;

    const SceneObject *object = scene_.find(selectedObjectId_);
    if (object != nullptr)
        applyObjectTransform(*object);

    return true;
}

bool ModelViewport::setSelectedTransform(const SceneTransform &transform)
{
    if (!scene_.setTransform(selectedObjectId_, transform))
        return false;

    const SceneObject *object = scene_.find(selectedObjectId_);
    if (object != nullptr)
        applyObjectTransform(*object);

    return true;
}

bool ModelViewport::setSelectedUnits(
    const QString &unitName,
    double unitToMillimetres)
{
    if (!scene_.setUnits(selectedObjectId_, unitName, unitToMillimetres))
        return false;

    const SceneObject *object = scene_.find(selectedObjectId_);
    if (object != nullptr)
        applyObjectTransform(*object);
    fitToView();
    return true;
}

QString ModelViewport::modelSummary() const
{
    const SceneObject *selected = scene_.find(selectedObjectId_);
    if (selected == nullptr)
        return QString("%1 object(s) in scene").arg(scene_.count());

    double bounds[6]{};
    auto actor = actors_.value(selectedObjectId_);
    if (actor)
        actor->GetBounds(bounds);
    else
        selected->mesh->GetBounds(bounds);

    // Actor bounds are in millimetres. Convert the displayed dimensions back
    // to the selected source unit for STL files that the user explicitly scaled.
    const double displayScale = selected->unitToMillimetres > 0.0
        ? 1.0 / selected->unitToMillimetres
        : 1.0;

    return QString(
        "%1 object(s) in scene\\n%2 vertices\\n%3 triangles\\n"
        "Size: %4 × %5 × %6 %7"
    )
        .arg(scene_.count())
        .arg(selected->mesh->GetNumberOfPoints())
        .arg(selected->mesh->GetNumberOfPolys())
        .arg((bounds[1] - bounds[0]) * displayScale, 0, 'f', 2)
        .arg((bounds[3] - bounds[2]) * displayScale, 0, 'f', 2)
        .arg((bounds[5] - bounds[4]) * displayScale, 0, 'f', 2)
        .arg(selected->dimensionUnit);
}

void ModelViewport::clearModel()
{
    for (auto actor : actors_)
        renderer_->RemoveActor(actor);

    actors_.clear();
    scene_.clear();
    selectedObjectId_.clear();
    emptyState_->show();
    resetCamera();
}

void ModelViewport::fitToView()
{
    resetCamera();
}

void ModelViewport::setBuildVolume(double widthMm, double depthMm)
{
    if (!std::isfinite(widthMm) || !std::isfinite(depthMm) ||
        widthMm <= 0.0 || depthMm <= 0.0 ||
        widthMm > 5000.0 || depthMm > 5000.0) {
        return;
    }

    buildWidthMm_ = widthMm;
    buildDepthMm_ = depthMm;
    createReferenceBuildPlate();
    fitToView();
}

void ModelViewport::updateSelectionAppearance()
{
    for (const SceneObject &object : scene_.objects()) {
        auto actor = actors_.value(object.id);
        if (!actor)
            continue;

        if (object.id == selectedObjectId_) {
            actor->GetProperty()->SetColor(0.86, 0.91, 1.0);
            actor->GetProperty()->SetEdgeVisibility(1);
            actor->GetProperty()->SetEdgeColor(0.38, 0.62, 0.96);
            actor->GetProperty()->SetLineWidth(1.3);
        } else {
            actor->GetProperty()->SetColor(0.72, 0.78, 0.86);
            actor->GetProperty()->SetEdgeVisibility(0);
        }

        actor->SetVisibility(object.visible ? 1 : 0);
    }

    if (vtkWidget_ != nullptr && vtkWidget_->isValid())
        renderWindow_->Render();
}

void ModelViewport::resetCamera()
{
    renderer_->ResetCamera();
    renderer_->ResetCameraClippingRange();

    if (vtkWidget_ != nullptr && vtkWidget_->isValid())
        renderWindow_->Render();
}
