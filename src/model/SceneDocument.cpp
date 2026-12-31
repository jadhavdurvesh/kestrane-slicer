#include "SceneDocument.h"

#include <QUuid>
#include <vtkPolyData.h>

#include <cmath>

QString SceneDocument::addObject(
    const QString &name,
    vtkPolyData *mesh,
    const SceneVector3 &originOffset,
    const QString &dimensionUnit,
    double unitToMillimetres,
    bool unitChoiceRequired)
{
    if (mesh == nullptr || mesh->GetNumberOfPoints() == 0 ||
        mesh->GetNumberOfPolys() == 0) {
        return {};
    }

    if (!std::isfinite(unitToMillimetres) || unitToMillimetres < 0.0)
        return {};

    SceneObject object;
    object.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    object.name = name.trimmed().isEmpty() ? QString("Object %1").arg(objects_.size() + 1) : name.trimmed();
    object.dimensionUnit = dimensionUnit;
    object.unitToMillimetres = unitToMillimetres;
    object.unitChoiceRequired = unitChoiceRequired;
    object.unitChoiceRequired = unitChoiceRequired;
    object.mesh = mesh;
    object.originOffset = originOffset;
    objects_.push_back(object);
    return object.id;
}

QString SceneDocument::duplicateObject(const QString &objectId)
{
    const SceneObject *source = find(objectId);
    if (source == nullptr)
        return {};

    SceneObject copy = *source;
    copy.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copy.name = source->name + " copy";
    copy.transform.position.x += 10.0;
    objects_.push_back(copy);
    return copy.id;
}

bool SceneDocument::removeObject(const QString &objectId)
{
    for (qsizetype index = 0; index < objects_.size(); ++index) {
        if (objects_[index].id == objectId) {
            objects_.removeAt(index);
            return true;
        }
    }
    return false;
}

bool SceneDocument::renameObject(const QString &objectId, const QString &name)
{
    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty())
        return false;

    for (SceneObject &object : objects_) {
        if (object.id == objectId) {
            object.name = cleanName;
            return true;
        }
    }
    return false;
}

bool SceneDocument::setTransform(const QString &objectId, const SceneTransform &transform)
{
    for (SceneObject &object : objects_) {
        if (object.id == objectId) {
            object.transform = transform;
            return true;
        }
    }
    return false;
}

bool SceneDocument::setVisible(const QString &objectId, bool visible)
{
    for (SceneObject &object : objects_) {
        if (object.id == objectId) {
            object.visible = visible;
            return true;
        }
    }
    return false;
}

bool SceneDocument::setUnits(
    const QString &objectId,
    const QString &unitName,
    double unitToMillimetres,
    bool unitChoiceRequired)
{
    if (unitName.trimmed().isEmpty() ||
        !std::isfinite(unitToMillimetres) ||
        unitToMillimetres < 0.0) {
        return false;
    }

    for (SceneObject &object : objects_) {
        if (object.id == objectId) {
            object.dimensionUnit = unitName;
            object.unitToMillimetres = unitToMillimetres;
            return true;
        }
    }
    return false;
}

void SceneDocument::clear()
{
    objects_.clear();
}

int SceneDocument::count() const
{
    return objects_.size();
}

bool SceneDocument::isEmpty() const
{
    return objects_.isEmpty();
}

const QVector<SceneObject> &SceneDocument::objects() const
{
    return objects_;
}

const SceneObject *SceneDocument::find(const QString &objectId) const
{
    for (const SceneObject &object : objects_) {
        if (object.id == objectId)
            return &object;
    }
    return nullptr;
}
