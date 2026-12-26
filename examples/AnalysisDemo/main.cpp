#include <iostream>
#include "Mesh.h"
#include "MeshTopologyBuilder.h"
#include "MeshQualityCalculator.h"
#include "MeshValidation.h"
#include "MeshStatisticsCalculator.h"

int main() {
    using namespace meshcore;
    using namespace meshanalysis;

    Mesh mesh;

    mesh.vertices = {
            {{0.0, 0.0, 0.0}},
            {{1.0, 0.0, 0.0}},
            {{1.0, 1.0, 0.0}},
            {{0.0, 1.0, 0.0}},
            {{0.0, 0.0, 0.0}} // duplicate node
    };

    Cell quad;
    quad.type = CellType::Quad;
    quad.indices = {0, 1, 2, 3};

    Cell badTri;
    badTri.type = CellType::Triangle;
    badTri.indices = {0, 4, 1}; // degenerate-ish if duplicate point used

    mesh.cells.push_back(quad);
    mesh.cells.push_back(badTri);

    MeshTopologyBuilder topoBuilder;
    MeshTopology topology = topoBuilder.Build(mesh);

    MeshQualityCalculator qualityCalc;
    MeshQualitySummary quality = qualityCalc.Compute(mesh);

    MeshValidation validator;
    MeshValidation::Settings settings;
    settings.minEdgeLength = 1e-4;
    settings.maxEdgeLength = 100.0;
    settings.maxAspectRatio = 5.0;
    settings.degenerateAreaTolerance = 1e-10;
    settings.checkDuplicateNodes = true;

    ValidationReport report = validator.Validate(mesh, topology, quality, settings);

    std::cout << "Valid: " << (report.IsValid() ? "YES" : "NO") << "\n";
    std::cout << "Warnings: " << report.warningCount << "\n";
    std::cout << "Errors: " << report.errorCount << "\n";
    std::cout << "Critical: " << report.criticalCount << "\n\n";

    for (const auto& issue : report.issues) {
        std::cout << "- " << issue.message << "\n";
    }

    MeshStatisticsCalculator calculator;
    MeshStatistics statistics = calculator.Compute(mesh, &topology);

    std::cout << "Computed: " << statistics.minEdgeLength << "\n";
    std::cout << "Computed: " << statistics.maxEdgeLength << "\n";
    std::cout << "Vertex Count: " << statistics.vertexCount << "\n";
    std::cout << "Cell Count: " << statistics.cellCount << "\n";


    return 0;
}