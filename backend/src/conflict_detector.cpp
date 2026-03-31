#include "conflict_detector.h"

namespace {
bool overlaps(const Assignment &lhs, const Assignment &rhs) {
    if (lhs.day != rhs.day) {
        return false;
    }
    int lhsEnd = lhs.startSlot + lhs.duration;
    int rhsEnd = rhs.startSlot + rhs.duration;
    return lhs.startSlot < rhsEnd && rhs.startSlot < lhsEnd;
}
} // namespace

std::unordered_map<std::string, std::vector<std::string>>
ConflictDetector::buildAssignmentGraph(const std::vector<Assignment> &assignments) const {
    std::unordered_map<std::string, std::vector<std::string>> graph;
    for (const auto &assignment : assignments) {
        graph[assignment.requestId];
    }

    for (std::size_t i = 0; i < assignments.size(); ++i) {
        for (std::size_t j = i + 1; j < assignments.size(); ++j) {
            const Assignment &lhs = assignments[i];
            const Assignment &rhs = assignments[j];
            bool edge = false;

            if (lhs.teacher == rhs.teacher || lhs.classroom == rhs.classroom || lhs.section == rhs.section) {
                edge = overlaps(lhs, rhs);
            }

            if (edge) {
                graph[lhs.requestId].push_back(rhs.requestId);
                graph[rhs.requestId].push_back(lhs.requestId);
            }
        }
    }
    return graph;
}
