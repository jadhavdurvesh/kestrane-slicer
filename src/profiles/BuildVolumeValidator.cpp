#include "BuildVolumeValidator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vtkPolyData.h>

namespace
{
struct Vec3
{
    double x;
    double y;
    double z;
};

Vec3 transformPoint(
    const Vec3 &point,
    const Vec3 &pivot,
    const SceneObject &object)
{
    // Scene transform order: scale about mesh centre, X/Y/Z rotation,
    // then apply object position and scene import offset.
    double x = (point.x - pivot.x) * object.transform.scale.x;
    double y = (point.y - pivot.y) * object.transform.scale.y;
    double z = (point.z - pivot.z) * object.transform.scale.z;

    constexpr double pi = 3.14159265358979323846;
    const double rx = object.transform.rotation.x * pi / 180.0;
    const double ry = object.transform.rotation.y * pi / 180.0;
    const double rz = object.transform.rotation.z * pi / 180.0;

    const double y1 = y * std::cos(rx) - z * std::sin(rx);
    const double z1 = y * std::sin(rx) + z * std::cos(rx);
    y = y1;
    z = z1;

    const double x2 = x * std::cos(ry) + z * std::sin(ry);
    const double z2 = -x * std::sin(ry) + z * std::cos(ry);
    x = x2;
    z = z2;

    const double x3 = x * std::cos(rz) - y * std::sin(rz);
    const double y3 = x * std::sin(rz) + y * std::cos(rz);
    x = x3;
    y = y3;

    return {
        (x + pivot.x + object.originOffset.x + object.transform.position.x) * object.unitToMillimetres,
        (y + pivot.y + object.originOffset.y + object.transform.position.y) * object.unitToMillimetres,
        (z + pivot.z + object.originOffset.z + object.transform.position.z) * object.unitToMillimetres
    };
}
}

QVector<BuildVolumeItemResult> BuildVolumeValidator::validate(
    const QVector<SceneObject> &objects,
    const PrinterProfile &printer)
{
    QVector<BuildVolumeItemResult> results;
    results.reserve(objects.size());

    const double halfWidth = printer.bedWidthMm * 0.5;
    const double halfDepth = printer.bedDepthMm * 0.5;

    for (const SceneObject &object : objects) {
        BuildVolumeItemResult result;
        result.objectId = object.id;
        result.objectName = object.name;

        if (!object.visible) {
            result.state = BuildVolumeState::WithinVolume;
            result.message = "Hidden object is not included in the current fit check.";
            results.push_back(result);
            continue;
        }

        if (object.unitToMillimetres <= 0.0 ||
            !std::isfinite(object.unitToMillimetres)) {
            result.state = BuildVolumeState::UnitsRequired;
            result.message = "Choose the STL/model unit before checking this object against the printer.";
            results.push_back(result);
            continue;
        }

        if (!object.mesh || object.mesh->GetNumberOfPoints() == 0) {
            result.state = BuildVolumeState::OutOfBounds;
            result.message = "Object has no mesh geometry.";
            results.push_back(result);
            continue;
        }

        double meshBounds[6]{};
        object.mesh->GetBounds(meshBounds);
        const Vec3 pivot{
            (meshBounds[0] + meshBounds[1]) * 0.5,
            (meshBounds[2] + meshBounds[3]) * 0.5,
            (meshBounds[4] + meshBounds[5]) * 0.5
        };

        for (double &bound : result.boundsMm) {
            bound = 0.0;
        }

        result.boundsMm[0] = result.boundsMm[2] = result.boundsMm[4] =
            std::numeric_limits<double>::max();
        result.boundsMm[1] = result.boundsMm[3] = result.boundsMm[5] =
            std::numeric_limits<double>::lowest();

        for (int corner = 0; corner < 8; ++corner) {
            const Vec3 point{
                (corner & 1) ? meshBounds[1] : meshBounds[0],
                (corner & 2) ? meshBounds[3] : meshBounds[2],
                (corner & 4) ? meshBounds[5] : meshBounds[4]
            };
            const Vec3 world = transformPoint(point, pivot, object);

            result.boundsMm[0] = std::min(result.boundsMm[0], world.x);
            result.boundsMm[1] = std::max(result.boundsMm[1], world.x);
            result.boundsMm[2] = std::min(result.boundsMm[2], world.y);
            result.boundsMm[3] = std::max(result.boundsMm[3], world.y);
            result.boundsMm[4] = std::min(result.boundsMm[4], world.z);
            result.boundsMm[5] = std::max(result.boundsMm[5], world.z);
        }

        const bool within = result.boundsMm[0] >= -halfWidth &&
                            result.boundsMm[1] <= halfWidth &&
                            result.boundsMm[2] >= -halfDepth &&
                            result.boundsMm[3] <= halfDepth &&
                            result.boundsMm[4] >= 0.0 &&
                            result.boundsMm[5] <= printer.maxHeightMm;

        result.state = within ? BuildVolumeState::WithinVolume : BuildVolumeState::OutOfBounds;
        result.message = within
            ? "Inside printer build volume."
            : "Outside the selected printer build volume.";
        results.push_back(result);
    }

    return results;
}
