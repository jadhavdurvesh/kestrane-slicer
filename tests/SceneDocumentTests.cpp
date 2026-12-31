#ifdef NDEBUG
#undef NDEBUG
#endif

#include "model/SceneDocument.h"

#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkPolyData.h>

#include <cassert>
#include <cmath>

static vtkSmartPointer<vtkPolyData> makeTriangle()
{
    vtkNew<vtkPoints> points;
    points->InsertNextPoint(0.0, 0.0, 0.0);
    points->InsertNextPoint(1.0, 0.0, 0.0);
    points->InsertNextPoint(0.0, 1.0, 0.0);

    vtkNew<vtkCellArray> triangles;
    const vtkIdType ids[3]{0, 1, 2};
    triangles->InsertNextCell(3, ids);

    auto mesh = vtkSmartPointer<vtkPolyData>::New();
    mesh->SetPoints(points);
    mesh->SetPolys(triangles);
    return mesh;
}

int main()
{
    SceneDocument document;
    const auto mesh = makeTriangle();

    assert(document.isEmpty());
    assert(document.addObject("Invalid", nullptr).isEmpty());

    const SceneVector3 origin{12.0, -5.0, 0.0};
    const QString originalId = document.addObject("Bracket", mesh, origin, "mm", 1.0);
    assert(!originalId.isEmpty());
    assert(document.count() == 1);

    const SceneObject *original = document.find(originalId);
    assert(original != nullptr);
    assert(original->name == "Bracket");
    assert(original->dimensionUnit == "mm");
    assert(std::abs(original->unitToMillimetres - 1.0) < 1e-9);
    assert(!original->unitChoiceRequired);
    assert(original->mesh.GetPointer() == mesh.GetPointer());
    assert(std::abs(original->originOffset.x - 12.0) < 1e-9);

    SceneTransform transform;
    transform.position = {3.0, 4.0, 5.0};
    transform.rotation = {0.0, 0.0, 45.0};
    transform.scale = {2.0, 2.0, 2.0};
    assert(document.setTransform(originalId, transform));

    const QString copyId = document.duplicateObject(originalId);
    assert(!copyId.isEmpty());
    assert(document.count() == 2);

    const SceneObject *copy = document.find(copyId);
    assert(copy != nullptr);
    assert(copy->id != originalId);
    assert(copy->mesh.GetPointer() == mesh.GetPointer());
    assert(std::abs(copy->transform.position.x - 13.0) < 1e-9);
    assert(std::abs(copy->transform.rotation.z - 45.0) < 1e-9);
    assert(std::abs(copy->transform.scale.x - 2.0) < 1e-9);
    assert(std::abs(document.find(originalId)->transform.position.x - 3.0) < 1e-9);

    assert(document.renameObject(copyId, "Bracket duplicate"));
    assert(document.find(copyId)->name == "Bracket duplicate");
    assert(!document.renameObject(copyId, "   "));

    assert(document.setVisible(copyId, false));
    assert(!document.find(copyId)->visible);
    assert(document.find(originalId)->visible);
    assert(document.find(copyId)->dimensionUnit == "mm");

    assert(!document.removeObject("missing"));
    assert(document.removeObject(copyId));
    assert(document.count() == 1);
    assert(document.removeObject(originalId));
    assert(document.isEmpty());

    document.clear();
    return 0;
}
