#pragma once

#include "models.h"
#include "resolver.h"
#include "scheduler.h"

#include <optional>
#include <unordered_map>
#include <vector>

class Rescheduler {
public:
    RescheduleResult modify(const ProblemData &problem, const MoveRequest &request) const;

private:
    struct CandidatePlacement {
        Assignment assignment;
        int cost = 0;
    };

    bool overlaps(const Assignment &lhs, const Assignment &rhs) const;
    bool isPlacementValid(const Assignment &candidate,
                          const ProblemData &problem,
                          const std::vector<Assignment> &frozen,
                          const std::vector<Assignment> &tentative) const;
    std::vector<Assignment> buildAffectedSet(const Assignment &moved,
                                             const std::vector<Assignment> &assignments) const;
    std::vector<Assignment> enumerateCandidates(const Assignment &assignment,
                                                const ProblemData &problem,
                                                bool fixedPosition) const;
    void localizedSearch(const ProblemData &problem,
                         const std::vector<Assignment> &affected,
                         const std::vector<Assignment> &frozen,
                         std::size_t index,
                         std::vector<Assignment> &current,
                         const std::unordered_map<std::string, Assignment> &original,
                         int &bestCost,
                         std::vector<Assignment> &bestAssignments,
                         long long &exploredStates) const;
};
