#include "resolver.h"

bool Resolver::hasAssignmentConflict(const Assignment &lhs, const Assignment &rhs) const {
    if (lhs.day != rhs.day) {
        return false;
    }

    const int lhsEnd = lhs.startSlot + lhs.duration;
    const int rhsEnd = rhs.startSlot + rhs.duration;
    const bool timeOverlap = lhs.startSlot < rhsEnd && rhs.startSlot < lhsEnd;
    if (!timeOverlap) {
        return false;
    }

    return lhs.section == rhs.section || lhs.teacher == rhs.teacher || lhs.classroom == rhs.classroom;
}

std::vector<Assignment> Resolver::conflictingAssignments(const Assignment &candidate,
                                                         const std::vector<Assignment> &assignments) const {
    std::vector<Assignment> conflicts;
    for (const auto &assignment : assignments) {
        if (assignment.requestId != candidate.requestId && hasAssignmentConflict(candidate, assignment)) {
            conflicts.push_back(assignment);
        }
    }
    return conflicts;
}

std::unordered_map<std::string, std::vector<std::string>>
Resolver::buildDependencyGraph(const std::vector<Assignment> &assignments) const {
    std::unordered_map<std::string, std::vector<std::string>> graph;
    for (const auto &assignment : assignments) {
        graph[assignment.requestId];
    }
    for (std::size_t i = 0; i < assignments.size(); ++i) {
        for (std::size_t j = i + 1; j < assignments.size(); ++j) {
            if (hasAssignmentConflict(assignments[i], assignments[j]) ||
                assignments[i].teacher == assignments[j].teacher ||
                assignments[i].classroom == assignments[j].classroom ||
                assignments[i].section == assignments[j].section) {
                graph[assignments[i].requestId].push_back(assignments[j].requestId);
                graph[assignments[j].requestId].push_back(assignments[i].requestId);
            }
        }
    }
    return graph;
}
