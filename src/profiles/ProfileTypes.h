#pragma once

#include <QString>

struct PrinterProfile
{
    QString id;
    QString name;
    QString manufacturer{"Generic"};
    double bedWidthMm{220.0};
    double bedDepthMm{220.0};
    double maxHeightMm{250.0};
    double nozzleDiameterMm{0.4};
};

struct FilamentProfile
{
    QString id;
    QString name;
    QString material{"PLA"};
    double diameterMm{1.75};
    int nozzleTemperatureC{205};
    int bedTemperatureC{55};
    int coolingFanPercent{100};
};

struct ProcessProfile
{
    QString id;
    QString name;
    double layerHeightMm{0.2};
    double firstLayerHeightMm{0.24};
    int wallCount{2};
    int infillPercent{15};
    double printSpeedMmPerSecond{50.0};
};
