#pragma once

#include "import/ImportedModel.h"
#include "model/SceneDocument.h"

#include <QHash>
#include <QString>
#include <QWidget>
#include <vtkSmartPointer.h>

class QLabel;
class QVTKOpenGLNativeWidget;
class vtkActor;
class vtkGenericOpenGLRenderWindow;
class vtkRenderer;

class ModelViewport final : public QWidget
{
public:
    explicit ModelViewport(QWidget *parent = nullptr);

    bool addImportedModels(
        const QVector<ImportedModel> &models,
        const QString &dimensionUnit,
        QString *errorMessage = nullptr
    );

    int objectCount() const;
    const QVector<SceneObject> &sceneObjects() const;
    const SceneObject *findObject(const QString &objectId) const;
    QString selectedObjectId() const;

    bool selectObject(const QString &objectId);
    QString duplicateSelectedObject();
    bool deleteSelectedObject();
    bool renameSelectedObject(const QString &name);
    bool setSelectedObjectVisible(bool visible);
    bool setSelectedTransform(const SceneTransform &transform);

    QString modelSummary() const;
    void clearModel();
    void fitToView();

private:
    void createReferenceBuildPlate();
    void createActorForObject(const SceneObject &object);
    void applyObjectTransform(const SceneObject &object);
    void updateSelectionAppearance();
    void resetCamera();
    bool isValidMesh(vtkPolyData *mesh, QString *errorMessage) const;

    QVTKOpenGLNativeWidget *vtkWidget_{nullptr};
    QLabel *emptyState_{nullptr};

    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow_;
    vtkSmartPointer<vtkRenderer> renderer_;
    SceneDocument scene_;
    QHash<QString, vtkSmartPointer<vtkActor>> actors_;
    QString selectedObjectId_;
    QString dimensionUnit_{"model units"};
};
