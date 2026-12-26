#pragma once
#include <MeshStatistics.h>
#include <MeshTopology.h>
#include <string>
#include <vector>

namespace meshanalysis {

    enum class ValidationIssueType : uint8_t {
        None = 0,
        EdgeTooSmall,
        EdgeTooLarge,
        HighAspectRatio,
        DegenerateElement,
        InvalidConnectivity,
        NonManifoldEdge,
        BoundaryEdge,
        DuplicateNode,
        IsolatedElement
    };
    enum class ValidationSeverity : uint8_t{
        Info,
        Warning,
        Error,
        Critical
    };

    struct ValidationIssue {
        uint32_t cellId = UINT32_MAX;
        ValidationIssueType type = ValidationIssueType::None;
        ValidationSeverity severity = ValidationSeverity::Info;

        uint32_t vertexId0 = UINT32_MAX;
        uint32_t vertexId1 = UINT32_MAX;

        double observedValue = 0.0;
        double thresholdValue = 0.0;

        std::string message;
    };

    struct ValidationReport {
        std::vector<ValidationIssue> issues;

        size_t infoCount = 0;
        size_t errorCount = 0;
        size_t warningCount = 0;
        size_t criticalCount = 0;

        [[nodiscard]] bool IsValid() const {
            return errorCount == 0 && criticalCount == 0;
        }

        void AddIssue(const ValidationIssue& issue) {
            issues.push_back(issue);
            switch (issue.severity) {
                case ValidationSeverity::Info:
                    infoCount++;
                    break;
                case ValidationSeverity::Warning:
                    warningCount++;
                    break;
                case ValidationSeverity::Error:
                    errorCount++;
                    break;
                case ValidationSeverity::Critical:
                    criticalCount++;
                    break;
            }
        }
    };

    class MeshValidation {
        public:
            struct Settings {
                double minEdgeLength = 1e-6;
                double maxEdgeLength = 1e6;
                double maxAspectRatio = 10.0;
                double degenerateAreaTolerance = 1e-12;
                double duplicateNodeTolerance = 1e-9;

                bool checkEdgeLength = true;
                bool checkAspectRatio = true;
                bool checkDegenerate = true;
                bool checkConnectivity = true;
                bool checkBoundaryEdges = true;
                bool checkNonManifoldEdges = true;
                bool checkDuplicateNodes = true;
            };

         ValidationReport Validate(const meshcore::Mesh& mesh, const meshcore::MeshTopology& topology,
             const meshcore::MeshQualitySummary& qualitySummary, const Settings& settings);

    private:
        void CheckConnectivity(
        const meshcore::Mesh& mesh,
        ValidationReport& report) const;

        void CheckCellQuality(
            const meshcore::Mesh& mesh,
            const meshcore::MeshQualitySummary& quality,
            const Settings& settings,
            ValidationReport& report) const;

        void CheckTopologyEdges(
            const meshcore::MeshTopology& topology,
            const Settings& settings,
            ValidationReport& report) const;

        void CheckDuplicateNodes(
            const meshcore::Mesh& mesh,
            const Settings& settings,
            ValidationReport& report) const;

        static size_t MinimumVertexCount(meshcore::CellType type);
    };
}
