#include "MeshValidation.h"
#include <sstream>
#include <set>

namespace {
    std::string ToString(meshanalysis::ValidationIssueType type) {
        switch (type) {
            case meshanalysis::ValidationIssueType::EdgeTooSmall:      return "EdgeTooSmall";
            case meshanalysis::ValidationIssueType::EdgeTooLarge:      return "EdgeTooLarge";
            case meshanalysis::ValidationIssueType::HighAspectRatio:   return "HighAspectRatio";
            case meshanalysis::ValidationIssueType::DegenerateElement: return "DegenerateElement";
            case meshanalysis::ValidationIssueType::InvalidConnectivity:return "InvalidConnectivity";
            case meshanalysis::ValidationIssueType::BoundaryEdge:      return "BoundaryEdge";
            case meshanalysis::ValidationIssueType::NonManifoldEdge:   return "NonManifoldEdge";
            case meshanalysis::ValidationIssueType::DuplicateNode:     return "DuplicateNode";
            case meshanalysis::ValidationIssueType::IsolatedElement:   return "IsolatedElement";
            default:                                     return "None";
        }
    }

    std::string CellTypeToString(meshcore::CellType type) {
        switch (type) {
            case meshcore::CellType::Line:     return "Line";
            case meshcore::CellType::Triangle: return "Triangle";
            case meshcore::CellType::Quad:     return "Quad";
            case meshcore::CellType::Polygon:  return "Polygon";
            case meshcore::CellType::Tetra:    return "Tetra";
            case meshcore::CellType::Hexa:     return "Hexa";
            default:                 return "Unknown";
        }
    }

    meshanalysis::ValidationIssue MakeIssue(
    meshanalysis::ValidationIssueType type,
    meshanalysis::ValidationSeverity severity,
    uint32_t cellId,
    double observedValue,
    double thresholdValue,
    const std::string& message)
    {
        meshanalysis::ValidationIssue issue;
        issue.type = type;
        issue.severity = severity;
        issue.cellId = cellId;
        issue.observedValue = observedValue;
        issue.thresholdValue = thresholdValue;
        issue.message = message;
        return issue;
    }
}

    namespace meshanalysis {
    ValidationReport MeshValidation::Validate(const meshcore::Mesh &mesh, const meshcore::MeshTopology &topology,
        const meshcore::MeshQualitySummary &qualitySummary, const Settings &settings) {
        ValidationReport report;
        if (mesh.Empty()) {
            report.AddIssue(MakeIssue(
                ValidationIssueType::InvalidConnectivity,
                ValidationSeverity::Critical,
                UINT32_MAX,
                0.0,
                0.0,
                "Mesh is empty."));
            return report;
        }

        if (settings.checkConnectivity) {
            CheckConnectivity(mesh, report);
        }

        CheckCellQuality(mesh, qualitySummary, settings, report);
        CheckTopologyEdges(topology, settings, report);

        if (settings.checkDuplicateNodes) {
            CheckDuplicateNodes(mesh, settings, report);
        }

        return report;
    }

    void MeshValidation::CheckConnectivity(const meshcore::Mesh &mesh, ValidationReport &report) const {

        for (uint32_t cellId = 0; cellId < static_cast<uint32_t>(mesh.cells.size()); ++cellId) {
            const auto& cell = mesh.cells[cellId];
            const size_t minCount = MinimumVertexCount(cell.type);
            if (cell.indices.size() < minCount) {
                std::ostringstream oss;
                oss << "Cell " << cellId << " of type " << CellTypeToString(cell.type)
                    << " has insufficient vertices: " << cell.indices.size()
                    << ", minimum required: " << minCount << ".";

                report.AddIssue(MakeIssue(
                    ValidationIssueType::InvalidConnectivity,
                    ValidationSeverity::Critical,
                    cellId,
                    static_cast<double>(cell.indices.size()),
                    static_cast<double>(minCount),
                    oss.str()
                ));
                continue;
            }

            std::set<uint32_t> uniqueIndices;
            for (uint32_t vi : cell.indices) {
                if (vi >= mesh.vertices.size()) {
                    std::ostringstream oss;
                    oss << "Cell " << cellId
                        << " references invalid vertex index " << vi
                        << " while vertex count is " << mesh.vertices.size() << ".";

                    report.AddIssue(MakeIssue(
                        ValidationIssueType::InvalidConnectivity,
                        ValidationSeverity::Critical,
                        cellId,
                        static_cast<double>(vi),
                        static_cast<double>(mesh.vertices.size() - 1),
                        oss.str()));
                    continue;
                }
                uniqueIndices.insert(vi);
            }

            if (uniqueIndices.size() != cell.indices.size()) {
                std::ostringstream oss;
                oss << "Cell " << cellId << " contains duplicate vertex indices.";
                report.AddIssue(MakeIssue(
                ValidationIssueType::InvalidConnectivity,
                ValidationSeverity::Error,
                cellId,
                static_cast<double>(cell.indices.size() - uniqueIndices.size()),
                0.0,
                oss.str()));
            }

        }
    }

    void MeshValidation::CheckCellQuality(const meshcore::Mesh &mesh, const meshcore::MeshQualitySummary &quality,
        const Settings &settings, ValidationReport &report) const {

        const size_t count = std::min(mesh.cells.size(), quality.perCell.size());

        for (size_t i = 0; i < count; ++i) {
            const meshcore::Cell& cell = mesh.cells[i];
            const meshcore::CellQualityInfo& q = quality.perCell[i];

            if (settings.checkEdgeLength) {
                if (q.minEdgeLength < settings.minEdgeLength) {
                    std::ostringstream oss;
                    oss << "Cell " << i << " has edge length " << q.minEdgeLength
                        << " below minimum threshold " << settings.minEdgeLength << ".";
                    report.AddIssue(MakeIssue(
                        ValidationIssueType::EdgeTooSmall,
                        ValidationSeverity::Warning,
                        static_cast<uint32_t>(i),
                        q.minEdgeLength,
                        settings.minEdgeLength,
                        oss.str()));
                }
                if (q.minEdgeLength < settings.minEdgeLength) {
                    std::ostringstream oss;
                    oss << "Cell " << i
                        << " has minimum edge length " << q.minEdgeLength
                        << " below allowed threshold " << settings.minEdgeLength << ".";

                    report.AddIssue(MakeIssue(
                        ValidationIssueType::EdgeTooSmall,
                        ValidationSeverity::Error,
                        static_cast<uint32_t>(i),
                        q.minEdgeLength,
                        settings.minEdgeLength,
                        oss.str()));
                }
                if (q.maxEdgeLength > settings.maxEdgeLength) {
                    std::ostringstream oss;
                    oss << "Cell " << i
                        << " has maximum edge length " << q.maxEdgeLength
                        << " above allowed threshold " << settings.maxEdgeLength << ".";

                    report.AddIssue(MakeIssue(
                        ValidationIssueType::EdgeTooLarge,
                        ValidationSeverity::Warning,
                        static_cast<uint32_t>(i),
                        q.maxEdgeLength,
                        settings.maxEdgeLength,
                        oss.str()));
                }
            }

            if (settings.checkAspectRatio) {
                if (q.aspectRatio > settings.maxAspectRatio) {
                    std::ostringstream oss;
                    oss << "Cell " << i
                        << " has aspect ratio " << q.aspectRatio
                        << " above allowed threshold " << settings.maxAspectRatio << ".";

                    report.AddIssue(MakeIssue(
                        ValidationIssueType::HighAspectRatio,
                        ValidationSeverity::Warning,
                        static_cast<uint32_t>(i),
                        q.aspectRatio,
                        settings.maxAspectRatio,
                        oss.str()));
                }
            }

            if (settings.checkDegenerate) {
                bool isSurfaceType =
               (cell.type == meshcore::CellType::Triangle ||
                cell.type == meshcore::CellType::Quad ||
                cell.type == meshcore::CellType::Polygon);

                if (q.degenerate || (isSurfaceType && q.area < settings.degenerateAreaTolerance)) {
                    std::ostringstream oss;
                    oss << "Cell " << i
                        << " is degenerate. Area = " << q.area
                        << ", tolerance = " << settings.degenerateAreaTolerance << ".";

                    report.AddIssue(MakeIssue(
                        ValidationIssueType::DegenerateElement,
                        ValidationSeverity::Critical,
                        static_cast<uint32_t>(i),
                        q.area,
                        settings.degenerateAreaTolerance,
                        oss.str()));
                }
            }
        }
    }

    void MeshValidation::CheckTopologyEdges(const meshcore::MeshTopology &topology, const Settings &settings,
        ValidationReport &report) const {
        for (const auto& kv : topology.edges) {
            const auto& edge = kv.second;
            const size_t incidentCount = edge.incidentCells.size();

            if (settings.checkBoundaryEdges && incidentCount == 1) {
                ValidationIssue issue;
                issue.type = ValidationIssueType::BoundaryEdge;
                issue.severity = ValidationSeverity::Warning;
                issue.cellId = edge.incidentCells.front();
                issue.vertexId0 = edge.key.v0;
                issue.vertexId1 = edge.key.v1;
                issue.observedValue = static_cast<double>(incidentCount);
                issue.thresholdValue = 2.0;

                std::ostringstream oss;
                oss << "Boundary edge detected between vertices " << edge.key.v0 << " and " << edge.key.v1
                    << ", incident on cell count = 1.";
                issue.message = oss.str();
                report.AddIssue(issue);
            }

            if (settings.checkNonManifoldEdges && incidentCount > 2) {
                ValidationIssue issue;
                issue.type = ValidationIssueType::NonManifoldEdge;
                issue.severity = ValidationSeverity::Error;
                issue.cellId = edge.incidentCells.front();
                issue.vertexId0 = edge.key.v0;
                issue.vertexId1 = edge.key.v1;
                issue.observedValue = static_cast<double>(incidentCount);
                issue.thresholdValue = 2.0;

                std::ostringstream oss;
                oss << "Non-manifold edge detected between vertices " << edge.key.v0 << " and " << edge.key.v1
                    << ", incident on cell count = " << incidentCount << ".";
                issue.message = oss.str();
                report.AddIssue(issue);
            }
        }
    }

    void MeshValidation::CheckDuplicateNodes(const meshcore::Mesh &mesh, const Settings &settings,
        ValidationReport &report) const {

        const double tol = settings.duplicateNodeTolerance;
        const double tol2 = tol * tol;

        for (uint32_t i = 0; i < static_cast<uint32_t>(mesh.vertices.size()); ++i) {
            const auto& a = mesh.vertices[i].position;
            for (uint32_t j = i + 1; j < static_cast<uint32_t>(mesh.vertices.size()); ++j) {
                const auto& b = mesh.vertices[j].position;

                const double dx = a.x - b.x;
                const double dy = a.y - b.y;
                const double dz = b.z - a.z;
                const double d2 = dx * dx + dy * dy + dz * dz;
                if (d2 < tol2) {
                    ValidationIssue issue;
                    issue.type = ValidationIssueType::DuplicateNode;
                    issue.severity = ValidationSeverity::Warning;
                    issue.vertexId0 = i;
                    issue.vertexId1 = j;
                    issue.observedValue = std::sqrt(d2);
                    issue.thresholdValue = tol;

                    std::ostringstream oss;
                    oss << "Duplicate/near-duplicate vertices detected: "
                        << i << " and " << j
                        << ", distance = " << issue.observedValue
                        << ", tolerance = " << tol << ".";
                    issue.message = oss.str();
                    report.AddIssue(issue);
                }
            }
        }

    }

    size_t MeshValidation::MinimumVertexCount(meshcore::CellType type) {
        switch (type) {
            case meshcore::CellType::Line:     return 2;
            case meshcore::CellType::Triangle: return 3;
            case meshcore::CellType::Quad:     return 4;
            case meshcore::CellType::Polygon:  return 3; // Minimum for a valid polygon
            case meshcore::CellType::Tetra:    return 4;
            case meshcore::CellType::Hexa:     return 8;
            default:                 return 0;
        }
    }
}
