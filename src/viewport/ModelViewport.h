#pragma once

#include <QWidget>
#include <QString>
#include <vtkSmartPointer.h>

class QLabel;
class QVTKOpenGLNativeWidget;
class vtkActor;
class vtkGenericOpenGLRenderWindow;
class vtkPolyData;
class vtkPolyDataMapper;
class vtkRenderer;

class ModelViewport final : public QWidget
{
public:
    explicit ModelViewport(QWidget *parent = nullptr);

    bool loadStlFile(const QString &filePath, QString *errorMessage = nullptr);
    bool load3mfFile(const QString &filePath, QString *errorMessage = nullptr);
    QString modelSummary() const;
    void clearModel();

private:
    void createReferenceBuildPlate();
    void resetCamera();
    bool displayModel(vtkPolyData *data, const QString &dimensionUnit, QString *errorMessage);

    QVTKOpenGLNativeWidget *vtkWidget_{nullptr};
    QLabel *emptyState_{nullptr};

    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow_;
    vtkSmartPointer<vtkRenderer> renderer_;
    vtkSmartPointer<vtkPolyData> modelData_;
    vtkSmartPointer<vtkPolyDataMapper> modelMapper_;
    vtkSmartPointer<vtkActor> modelActor_;

    qlonglong vertexCount_{0};
    qlonglong triangleCount_{0};
    double sizeX_{0.0};
    double sizeY_{0.0};
    double sizeZ_{0.0};
    QString dimensionUnit_{"model units"};
};
