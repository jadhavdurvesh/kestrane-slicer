#pragma once

#include <QString>
#include <QVector>
#include <vtkSmartPointer.h>

class vtkPolyData;

struct SceneVector3
{
    double x{0.0};
    double y{0.0};
    double z{0.0};
};

struct SceneTransform
{
    SceneVector3 position{};
    SceneVector3 rotation{};
    SceneVector3 scale{1.0, 1.0, 1.0};
};

struct SceneObject
{
    QString id;
    QString name;
    QString dimensionUnit{"model units"};
    double unitToMillimetres{0.0};
    bool unitChoiceRequired{false};
    vtkSmartPointer<vtkPolyData> mesh;
    SceneVector3 originOffset{};
    SceneTransform transform{};
    bool visible{true};
};

class SceneDocument final
{
public:
    QString addObject(
        const QString &name,
        vtkPolyData *mesh,
        const SceneVector3 &originOffset = {},
        const QString &dimensionUnit = "model units",
        double unitToMillimetres = 0.0,
        bool unitChoiceRequired = false
    );

    QString duplicateObject(const QString &objectId);
    bool removeObject(const QString &objectId);
    bool renameObject(const QString &objectId, const QString &name);
    bool setTransform(const QString &objectId, const SceneTransform &transform);
    bool setVisible(const QString &objectId, bool visible);
    bool setUnits(const QString &objectId, const QString &unitName, double unitToMillimetres);
    void clear();

    int count() const;
    bool isEmpty() const;
    const QVector<SceneObject> &objects() const;
    const SceneObject *find(const QString &objectId) const;

private:
    QVector<SceneObject> objects_;
};
