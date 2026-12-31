#ifdef NDEBUG
#undef NDEBUG
#endif

#include "model/SceneDocument.h"
#include "profiles/BuildVolumeValidator.h"
#include "profiles/ProfileCatalog.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <vtkCellArray.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>

#include <cassert>
#include <cmath>

static vtkSmartPointer<vtkPolyData> makeTestMesh()
{
    vtkNew<vtkPoints> points;
    points->InsertNextPoint(0.0, 0.0, 0.0);
    points->InsertNextPoint(10.0, 0.0, 0.0);
    points->InsertNextPoint(0.0, 10.0, 10.0);

    vtkNew<vtkCellArray> triangles;
    const vtkIdType ids[3]{0, 1, 2};
    triangles->InsertNextCell(3, ids);

    auto mesh = vtkSmartPointer<vtkPolyData>::New();
    mesh->SetPoints(points);
    mesh->SetPolys(triangles);
    return mesh;
}

static void testProfilePersistence(const QString &directory)
{
    const QString path = QDir(directory).filePath("profile-library.json");
    ProfileCatalog catalog(path);
    QString error;

    assert(catalog.load(&error));
    assert(catalog.printers().size() >= 2);
    assert(catalog.filaments().size() >= 3);
    assert(catalog.processes().size() >= 3);
    assert(catalog.selectedPrinter() != nullptr);

    PrinterProfile customPrinter{
        "test-bed-260",
        "Test bed 260",
        "Test",
        260.0,
        240.0,
        300.0,
        0.6
    };
    assert(catalog.upsertPrinter(customPrinter));
    assert(catalog.selectPrinter(customPrinter.id));

    ProfileCatalog reloaded(path);
    assert(reloaded.load(&error));
    assert(reloaded.selectedPrinter() != nullptr);
    assert(reloaded.selectedPrinter()->id == customPrinter.id);
    assert(std::abs(reloaded.selectedPrinter()->bedWidthMm - 260.0) < 1e-9);

    const QString corruptPath = QDir(directory).filePath("corrupt.json");
    QFile corrupt(corruptPath);
    assert(corrupt.open(QIODevice::WriteOnly));
    corrupt.write("{ this is not valid JSON");
    corrupt.close();

    ProfileCatalog safeDefaults(corruptPath);
    assert(!safeDefaults.load(&error));
    // Failed reads do not replace the built-in in-memory profile set.
    assert(safeDefaults.selectedPrinter() != nullptr);
    assert(safeDefaults.selectedPrinter()->id == "generic-fdm-220");
}

static void testBuildVolumeValidation()
{
    SceneDocument document;
    auto mesh = makeTestMesh();

    const QString insideId = document.addObject("Inside", mesh, {}, "mm", 1.0);
    assert(!insideId.isEmpty());

    PrinterProfile printer{
        "unit-test-printer",
        "Unit Test Printer",
        "Test",
        220.0,
        220.0,
        250.0,
        0.4
    };

    auto results = BuildVolumeValidator::validate(document.objects(), printer);
    assert(results.size() == 1);
    assert(results.first().state == BuildVolumeState::WithinVolume);

    SceneTransform outside;
    outside.position.x = 120.0;
    assert(document.setTransform(insideId, outside));
    results = BuildVolumeValidator::validate(document.objects(), printer);
    assert(results.first().state == BuildVolumeState::OutOfBounds);

    const QString unknownId = document.addObject(
        "Unspecified STL",
        mesh,
        {},
        "Unspecified (STL)",
        0.0,
        true
    );
    assert(!unknownId.isEmpty());
    results = BuildVolumeValidator::validate(document.objects(), printer);
    assert(results.size() == 2);
    assert(results.last().state == BuildVolumeState::UnitsRequired);

    assert(document.setUnits(unknownId, "mm", 1.0));
    results = BuildVolumeValidator::validate(document.objects(), printer);
    assert(results.last().state == BuildVolumeState::WithinVolume);

    assert(document.setVisible(unknownId, false));
    results = BuildVolumeValidator::validate(document.objects(), printer);
    assert(results.last().state == BuildVolumeState::WithinVolume);
    assert(results.last().message.startsWith("Hidden object"));
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTemporaryDir temporaryDirectory;
    assert(temporaryDirectory.isValid());

    testProfilePersistence(temporaryDirectory.path());
    testBuildVolumeValidation();

    return 0;
}
