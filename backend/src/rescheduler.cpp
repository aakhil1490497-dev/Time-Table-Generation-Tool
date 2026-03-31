#include "rescheduler.h"

#include <algorithm>
#include <climits>
#include <queue>
#include <unordered_set>
using namespace std;
bool Rescheduler::overlaps(const Assignment &lhs, const Assignment &rhs) const {
    if (lhs.day != rhs.day) {
        return false;
    }
    int lhsEnd = lhs.startSlot + lhs.duration;
    int rhsEnd = rhs.startSlot + rhs.duration;
    return lhs.startSlot < rhsEnd && rhs.startSlot < lhsEnd;
}

bool Rescheduler::isPlacementValid(const Assignment &candidate,
                                   const ProblemData &problem,
                                   const vector<Assignment> &frozen,
                                   const vector<Assignment> &tentative) const {
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    if (candidate.startSlot + candidate.duration > slotsPerDay) {
        return false;
    }
    if (candidate.duration == 2 && candidate.startSlot == slotsPerDay - 1) {
        return false;
    }

    auto roomIt = find_if(problem.classrooms.begin(), problem.classrooms.end(),
                               [&](const Classroom &room) { return room.id == candidate.classroom; });
    if (roomIt == problem.classrooms.end()) {
        return false;
    }
    if ((candidate.type == "Lab" || candidate.duration == 2) && roomIt->type != "lab") {
        return false;
    }
    if (candidate.type == "Lecture" && candidate.duration == 1 && roomIt->type != "normal") {
        return false;
    }

    auto teacherIt = find_if(problem.teachers.begin(), problem.teachers.end(),
                                  [&](const Teacher &teacher) { return teacher.name == candidate.teacher; });
    if (teacherIt == problem.teachers.end()) {
        return false;
    }
    for (int offset = 0; offset < candidate.duration; ++offset) {
        int encoded = encodeSlot(candidate.day, candidate.startSlot + offset, slotsPerDay);
        if (teacherIt->availability.find(encoded) == teacherIt->availability.end()) {
            return false;
        }
    }

    Resolver resolver;
    for (const auto &assignment : frozen) {
        if (assignment.requestId != candidate.requestId && resolver.hasAssignmentConflict(candidate, assignment)) {
            return false;
        }
    }
    for (const auto &assignment : tentative) {
        if (assignment.requestId != candidate.requestId && resolver.hasAssignmentConflict(candidate, assignment)) {
            return false;
        }
    }
    return true;
}

vector<Assignment> Rescheduler::buildAffectedSet(const Assignment &moved,
                                                      const vector<Assignment> &assignments) const {
    Resolver resolver;
    auto graph = resolver.buildDependencyGraph(assignments);
    unordered_set<string> ids{moved.requestId};

    vector<Assignment> directConflicts;
    for (const auto &assignment : assignments) {
        if (assignment.requestId != moved.requestId && resolver.hasAssignmentConflict(moved, assignment)) {
            ids.insert(assignment.requestId);
            directConflicts.push_back(assignment);
        }
    }

    // One-hop expansion gives local search room to repair nearby dependencies without reopening the whole schedule.
    for (const auto &conflict : directConflicts) {
        for (const auto &neighbor : graph[conflict.requestId]) {
            if (neighbor != moved.requestId) {
                ids.insert(neighbor);
            }
        }
    }

    vector<Assignment> affected;
    for (const auto &assignment : assignments) {
        if (ids.find(assignment.requestId) != ids.end()) {
            affected.push_back(assignment);
        }
    }
    return affected;
}

vector<Assignment> Rescheduler::enumerateCandidates(const Assignment &assignment,
                                                         const ProblemData &problem,
                                                         bool fixedPosition) const {
    vector<Assignment> candidates;
    const string requiredRoomType = (assignment.type == "Lab" || assignment.duration == 2) ? "lab" : "normal";
    if (fixedPosition) {
        for (const auto &room : problem.classrooms) {
            if (room.type != requiredRoomType) {
                continue;
            }
            Assignment candidate = assignment;
            candidate.classroom = room.id;
            candidates.push_back(candidate);
        }
        return candidates;
    }

    const int totalDays = static_cast<int>(problem.workingDays.size());
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());

    candidates.push_back(assignment);
    for (int day = 0; day < totalDays; ++day) {
        for (int slot = 0; slot < slotsPerDay; ++slot) {
            if (assignment.duration == 2 && slot == slotsPerDay - 1) {
                continue;
            }
            for (const auto &room : problem.classrooms) {
                if (room.type != requiredRoomType) {
                    continue;
                }
                Assignment candidate = assignment;
                candidate.day = day;
                candidate.startSlot = slot;
                candidate.classroom = room.id;
                candidates.push_back(candidate);
            }
        }
    }
    return candidates;
}

void Rescheduler::localizedSearch(const ProblemData &problem,
                                  const vector<Assignment> &affected,
                                  const vector<Assignment> &frozen,
                                  size_t index,
                                  vector<Assignment> &current,
                                  const unordered_map<string, Assignment> &original,
                                  int &bestCost,
                                  vector<Assignment> &bestAssignments,
                                  long long &exploredStates) const {
    if (index == affected.size()) {
        int cost = 0;
        for (const auto &assignment : current) {
            const Assignment &before = original.at(assignment.requestId);
            if (assignment.day != before.day || assignment.startSlot != before.startSlot ||
                assignment.classroom != before.classroom) {
                cost += assignment.duration;
            }
        }
        if (cost < bestCost) {
            bestCost = cost;
            bestAssignments = current;
        }
        return;
    }

    ++exploredStates;
    const Assignment &target = affected[index];
    const bool fixed = index == 0;
    vector<Assignment> candidates = enumerateCandidates(target, problem, fixed);

    for (const auto &candidate : candidates) {
        if (!isPlacementValid(candidate, problem, frozen, current)) {
            continue;
        }
        current.push_back(candidate);
        localizedSearch(problem, affected, frozen, index + 1, current, original, bestCost, bestAssignments,
                        exploredStates);
        current.pop_back();
    }
}

RescheduleResult Rescheduler::modify(const ProblemData &problem, const MoveRequest &request) const {
    const long long started = nowMs();
    RescheduleResult result;

    auto movedIt = find_if(problem.currentTimetable.begin(), problem.currentTimetable.end(),
                                [&](const Assignment &assignment) {
                                    return assignment.section == request.section && assignment.day == request.fromDay &&
                                           assignment.startSlot <= request.fromSlot &&
                                           request.fromSlot < assignment.startSlot + assignment.duration;
                                });

    if (movedIt == problem.currentTimetable.end()) {
        result.message = "No scheduled class found at the requested source slot.";
        result.runtimeMs = nowMs() - started;
        return result;
    }

    Assignment moved = *movedIt;
    moved.day = request.toDay;
    moved.startSlot = request.toSlot;

    vector<Assignment> assignments = problem.currentTimetable;
    vector<Assignment> affected = buildAffectedSet(moved, assignments);
    vector<Assignment> frozen;
    unordered_set<string> affectedIds;
    for (const auto &assignment : affected) {
        affectedIds.insert(assignment.requestId);
    }
    for (const auto &assignment : assignments) {
        if (affectedIds.find(assignment.requestId) == affectedIds.end()) {
            frozen.push_back(assignment);
        }
    }

    // Move target is fixed at index 0. Remaining affected assignments are reinserted with minimal disruption.
    vector<Assignment> orderedAffected;
    orderedAffected.push_back(moved);
    for (const auto &assignment : affected) {
        if (assignment.requestId != moved.requestId) {
            orderedAffected.push_back(assignment);
        }
    }

    unordered_map<string, Assignment> original;
    for (const auto &assignment : assignments) {
        original[assignment.requestId] = assignment;
    }

    int bestCost = INT_MAX;
    vector<Assignment> bestAssignments;
    vector<Assignment> current;
    localizedSearch(problem, orderedAffected, frozen, 0, current, original, bestCost, bestAssignments,
                    result.exploredStates);

    if (bestAssignments.empty()) {
        result.message = "Unable to satisfy the requested move with localized rescheduling.";
        result.runtimeMs = nowMs() - started;
        return result;
    }

    result.updatedAssignments = frozen;
    result.updatedAssignments.insert(result.updatedAssignments.end(), bestAssignments.begin(), bestAssignments.end());
    sort(result.updatedAssignments.begin(), result.updatedAssignments.end(),
              [](const Assignment &lhs, const Assignment &rhs) {
                  if (lhs.section != rhs.section) {
                      return lhs.section < rhs.section;
                  }
                  if (lhs.day != rhs.day) {
                      return lhs.day < rhs.day;
                  }
                  return lhs.startSlot < rhs.startSlot;
              });

    for (const auto &assignment : bestAssignments) {
        const Assignment &before = original.at(assignment.requestId);
        if (assignment.day != before.day || assignment.startSlot != before.startSlot ||
            assignment.classroom != before.classroom) {
            unordered_map<string, string> change;
            change["request_id"] = assignment.requestId;
            change["subject"] = assignment.subject;
            change["section"] = assignment.section;
            change["old"] = "(" + to_string(before.day) + "," + to_string(before.startSlot) + ")";
            change["new"] = "(" + to_string(assignment.day) + "," + to_string(assignment.startSlot) + ")";
            result.changes.push_back(change);
            result.totalChangedSlots += assignment.duration;
        }
    }

    Resolver resolver;
    result.affectedGraph = resolver.buildDependencyGraph(orderedAffected);
    result.success = true;
    result.message = "Localized rescheduling completed with minimum discovered slot changes.";
    result.runtimeMs = nowMs() - started;
    return result;
}
