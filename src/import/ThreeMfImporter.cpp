#include "ThreeMfImporter.h"

#include "ImportedModel.h"

#include <QFileInfo>

#include <lib3mf_implicit.hpp>

#include <vtkCellArray.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>

#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

namespace
{
struct Transform3x4
{
    // Row-major affine transform: three rows, each with XYZ and translation.
    double values[3][4]{};
};

Transform3x4 identityTransform()
{
    Transform3x4 result{};
    result.values[0][0] = 1.0;
    result.values[1][1] = 1.0;
    result.values[2][2] = 1.0;
    return result;
}

Transform3x4 fromLib3mf(const Lib3MF::sTransform &transform)
{
    Transform3x4 result{};
    // lib3mf stores the 3MF 4x3 transform as four columns of three values.
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 4; ++column)
            result.values[row][column] = transform.m_Fields[column][row];
    }
    return result;
}

Transform3x4 multiply(const Transform3x4 &left, const Transform3x4 &right)
{
    Transform3x4 result{};

    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            for (int k = 0; k < 3; ++k)
                result.values[row][column] += left.values[row][k] * right.values[k][column];
        }

        result.values[row][3] = left.values[row][3];
        for (int k = 0; k < 3; ++k)
            result.values[row][3] += left.values[row][k] * right.values[k][3];
    }

    return result;
}

std::array<double, 3> transformPoint(
    const Transform3x4 &transform,
    double x,
    double y,
    double z,
    double scaleToMillimetres)
{
    std::array<double, 3> result{};
    const double input[3]{x, y, z};

    for (int row = 0; row < 3; ++row) {
        result[row] = transform.values[row][3];
        for (int column = 0; column < 3; ++column)
            result[row] += transform.values[row][column] * input[column];
        result[row] *= scaleToMillimetres;
    }

    return result;
}

double unitScaleToMillimetres(Lib3MF::eModelUnit unit)
{
    switch (unit) {
    case Lib3MF::eModelUnit::MicroMeter: return 0.001;
    case Lib3MF::eModelUnit::MilliMeter: return 1.0;
    case Lib3MF::eModelUnit::CentiMeter: return 10.0;
    case Lib3MF::eModelUnit::Inch: return 25.4;
    case Lib3MF::eModelUnit::Foot: return 304.8;
    case Lib3MF::eModelUnit::Meter: return 1000.0;
    }

    // The 3MF specification's default unit is millimetres.
    return 1.0;
}
}

QVector<ImportedModel> ThreeMfImporter::loadObjects(
    const QString &filePath,
    QString *errorMessage)
{
    auto fail = [errorMessage](const QString &message) -> QVector<ImportedModel> {
        if (errorMessage != nullptr)
            *errorMessage = message;
        return {};
    };

    try {
        auto wrapper = Lib3MF::CWrapper::loadLibrary();
        auto model = wrapper->CreateModel();

        auto reader = model->QueryReader("3mf");
        reader->ReadFromFile(filePath.toUtf8().toStdString());

        const double unitScale = unitScaleToMillimetres(model->GetUnit());
        QVector<ImportedModel> importedObjects;

        auto buildItems = model->GetBuildItems();
        Lib3MF_uint64 buildItemIndex = 0;

        while (buildItems->MoveNext()) {
            auto buildItem = buildItems->GetCurrent();
            Transform3x4 buildTransform = identityTransform();

            if (buildItem->HasObjectTransform())
                buildTransform = fromLib3mf(buildItem->GetObjectTransform());

            vtkNew<vtkPoints> points;
            points->SetDataTypeToDouble();
            vtkNew<vtkCellArray> triangles;

            std::unordered_set<Lib3MF_uint32> activeResourcePath;

            std::function<bool(
                Lib3MF::PObject,
                const Transform3x4 &,
                int
            )> appendObject;

            appendObject = [&](Lib3MF::PObject object,
                               const Transform3x4 &parentTransform,
                               int depth) -> bool {
                if (!object) {
                    if (errorMessage != nullptr)
                        *errorMessage = "A 3MF build item references a missing object.";
                    return false;
                }

                if (depth > 64) {
                    if (errorMessage != nullptr)
                        *errorMessage = "The 3MF component hierarchy is too deeply nested.";
                    return false;
                }

                const Lib3MF_uint32 resourceId = object->GetResourceID();
                if (!activeResourcePath.insert(resourceId).second) {
                    if (errorMessage != nullptr)
                        *errorMessage = "The 3MF file contains a cyclic component reference.";
                    return false;
                }

                bool success = true;

                if (object->IsMeshObject()) {
                    auto mesh = model->GetMeshObjectByID(resourceId);

                    std::vector<Lib3MF::sPosition> vertices;
                    std::vector<Lib3MF::sTriangle> meshTriangles;
                    mesh->GetVertices(vertices);
                    mesh->GetTriangleIndices(meshTriangles);

                    const vtkIdType firstPoint = points->GetNumberOfPoints();

                    for (const auto &vertex : vertices) {
                        const auto position = transformPoint(
                            parentTransform,
                            vertex.m_Coordinates[0],
                            vertex.m_Coordinates[1],
                            vertex.m_Coordinates[2],
                            unitScale
                        );

                        if (!std::isfinite(position[0]) ||
                            !std::isfinite(position[1]) ||
                            !std::isfinite(position[2])) {
                            if (errorMessage != nullptr)
                                *errorMessage = "The 3MF mesh contains non-finite vertex coordinates.";
                            success = false;
                            break;
                        }

                        points->InsertNextPoint(position.data());
                    }

                    if (success) {
                        const auto vertexCount = static_cast<Lib3MF_uint64>(vertices.size());
                        for (const auto &triangle : meshTriangles) {
                            if (triangle.m_Indices[0] >= vertexCount ||
                                triangle.m_Indices[1] >= vertexCount ||
                                triangle.m_Indices[2] >= vertexCount) {
                                if (errorMessage != nullptr)
                                    *errorMessage = "The 3MF mesh contains an out-of-range triangle index.";
                                success = false;
                                break;
                            }

                            const vtkIdType ids[3]{
                                firstPoint + static_cast<vtkIdType>(triangle.m_Indices[0]),
                                firstPoint + static_cast<vtkIdType>(triangle.m_Indices[1]),
                                firstPoint + static_cast<vtkIdType>(triangle.m_Indices[2])
                            };
                            triangles->InsertNextCell(3, ids);
                        }
                    }
                }
                else if (object->IsComponentsObject()) {
                    auto components = model->GetComponentsObjectByID(resourceId);

                    for (Lib3MF_uint32 index = 0;
                         index < components->GetComponentCount();
                         ++index) {
                        auto component = components->GetComponent(index);
                        Transform3x4 componentTransform = identityTransform();

                        if (component->HasTransform())
                            componentTransform = fromLib3mf(component->GetTransform());

                        const Transform3x4 worldTransform =
                            multiply(parentTransform, componentTransform);

                        if (!appendObject(
                                component->GetObjectResource(),
                                worldTransform,
                                depth + 1)) {
                            success = false;
                            break;
                        }
                    }
                }
                else {
                    if (errorMessage != nullptr)
                        *errorMessage = "This 3MF object type is not yet supported by the Kestrane viewport.";
                    success = false;
                }

                activeResourcePath.erase(resourceId);
                return success;
            };

            if (!appendObject(buildItem->GetObjectResource(), buildTransform, 0))
                return {};

            if (points->GetNumberOfPoints() == 0 || triangles->GetNumberOfCells() == 0) {
                if (errorMessage != nullptr)
                    *errorMessage = QString("3MF build item %1 does not contain a triangle mesh.")
                        .arg(buildItemIndex + 1);
                return {};
            }

            auto mesh = vtkSmartPointer<vtkPolyData>::New();
            mesh->SetPoints(points);
            mesh->SetPolys(triangles);
            mesh->BuildCells();

            ImportedModel imported;
            imported.name = QString("%1 · Object %2").arg(QFileInfo(filePath).completeBaseName()).arg(buildItemIndex + 1);
            imported.dimensionUnit = "mm";
            imported.unitToMillimetres = 1.0;
            imported.mesh = mesh;
            importedObjects.push_back(imported);

            ++buildItemIndex;
        }

        if (importedObjects.isEmpty())
            return fail("The 3MF file contains no printable triangle meshes in its build items.");

        return importedObjects;
    }
    catch (const std::exception &exception) {
        return fail(QString("The 3MF file could not be read: %1")
                        .arg(QString::fromUtf8(exception.what())));
    }
}
