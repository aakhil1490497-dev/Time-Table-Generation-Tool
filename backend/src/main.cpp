#include "conflict_detector.h"
#include "json.h"
#include "rescheduler.h"
#include "scheduler.h"

#include <exception>
#include <iostream>
#include <string>
#include <unordered_map>
using namespace std;
namespace {
vector<string> parseStringArray(const JsonValue &value) {
    vector<string> result;
    for (const auto &item : value.asArray()) {
        result.push_back(item.asString());
    }
    return result;
}

ProblemData loadProblem(const JsonValue &root) {
    ProblemData problem;
    problem.workingDays = parseStringArray(root["working_days"]);
    problem.timeSlots = parseStringArray(root["time_slots"]);
    if (root.contains("preferences") && root["preferences"].contains("alternatives")) {
        problem.alternativesRequested = root["preferences"]["alternatives"].asInt();
    }

    for (const auto &roomValue : root["classrooms"].asArray()) {
        Classroom room;
        room.id = roomValue["id"].asString();
        room.type = roomValue["type"].asString();
        problem.classrooms.push_back(room);
    }

    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    for (const auto &teacherValue : root["teachers"].asArray()) {
        Teacher teacher;
        teacher.name = teacherValue["name"].asString();
        for (const auto &slotValue : teacherValue["availability"].asArray()) {
            int day = slotValue["day"].asInt();
            int slot = slotValue["slot"].asInt();
            teacher.availability.insert(encodeSlot(day, slot, slotsPerDay));
        }
        problem.teachers.push_back(teacher);
    }

    for (const auto &sectionValue : root["sections"].asArray()) {
        Section section;
        section.name = sectionValue["name"].asString();
        for (const auto &subjectValue : sectionValue["subjects"].asArray()) {
            Subject subject;
            subject.name = subjectValue["name"].asString();
            subject.type = subjectValue["type"].asString();
            subject.weeklyFrequency = subjectValue["weekly_frequency"].asInt();
            subject.duration = subjectValue.contains("duration")
                                   ? subjectValue["duration"].asInt()
                                   : (subject.type == "Lab" ? 2 : 1);
            subject.priority = subjectValue.contains("priority")
                                   ? subjectValue["priority"].asInt()
                                   : (subject.type == "Lab" ? 10 : 1);
            subject.teacher = subjectValue["teacher"].asString();
            section.subjects.push_back(subject);
        }
        problem.sections.push_back(section);
    }

    if (root.contains("current_timetable")) {
        problem.hasCurrentTimetable = true;
        for (const auto &entry : root["current_timetable"].asArray()) {
            Assignment assignment;
            assignment.requestId = entry["request_id"].asString();
            assignment.section = entry["section"].asString();
            assignment.subject = entry["subject"].asString();
            assignment.type = entry["type"].asString();
            assignment.teacher = entry["teacher"].asString();
            assignment.classroom = entry["classroom"].asString();
            assignment.duration = entry["duration"].asInt();
            assignment.day = entry["day"].asInt();
            assignment.startSlot = entry["start_slot"].asInt();
            problem.currentTimetable.push_back(assignment);
        }
    }

    return problem;
}

MoveRequest loadMoveRequest(const JsonValue &root) {
    MoveRequest request;
    const JsonValue &requestValue = root["request"];
    request.section = requestValue["section"].asString();
    request.fromDay = requestValue["from"]["day"].asInt();
    request.fromSlot = requestValue["from"]["slot"].asInt();
    request.toDay = requestValue["to"]["day"].asInt();
    request.toSlot = requestValue["to"]["slot"].asInt();
    return request;
}

JsonValue assignmentToJson(const Assignment &assignment) {
    JsonValue value = JsonValue::object();
    value["request_id"] = JsonValue(assignment.requestId);
    value["section"] = JsonValue(assignment.section);
    value["subject"] = JsonValue(assignment.subject);
    value["type"] = JsonValue(assignment.type);
    value["teacher"] = JsonValue(assignment.teacher);
    value["classroom"] = JsonValue(assignment.classroom);
    value["duration"] = JsonValue(static_cast<double>(assignment.duration));
    value["day"] = JsonValue(static_cast<double>(assignment.day));
    value["start_slot"] = JsonValue(static_cast<double>(assignment.startSlot));
    return value;
}

JsonValue classroomsToJson(const vector<Classroom> &classrooms) {
    JsonValue output = JsonValue::array();
    for (const auto &room : classrooms) {
        JsonValue entry = JsonValue::object();
        entry["id"] = JsonValue(room.id);
        entry["type"] = JsonValue(room.type);
        output.arrayItems().push_back(entry);
    }
    return output;
}

JsonValue teachersToJson(const vector<Teacher> &teachers, int slotsPerDay) {
    JsonValue output = JsonValue::array();
    for (const auto &teacher : teachers) {
        JsonValue entry = JsonValue::object();
        entry["name"] = JsonValue(teacher.name);
        entry["availability"] = JsonValue::array();
        for (int encoded : teacher.availability) {
            JsonValue slot = JsonValue::object();
            slot["day"] = JsonValue(static_cast<double>(encoded / slotsPerDay));
            slot["slot"] = JsonValue(static_cast<double>(encoded % slotsPerDay));
            entry["availability"].arrayItems().push_back(slot);
        }
        output.arrayItems().push_back(entry);
    }
    return output;
}

JsonValue sectionsToJson(const vector<Section> &sections) {
    JsonValue output = JsonValue::array();
    for (const auto &section : sections) {
        JsonValue sectionValue = JsonValue::object();
        sectionValue["name"] = JsonValue(section.name);
        sectionValue["subjects"] = JsonValue::array();
        for (const auto &subject : section.subjects) {
            JsonValue subjectValue = JsonValue::object();
            subjectValue["name"] = JsonValue(subject.name);
            subjectValue["type"] = JsonValue(subject.type);
            subjectValue["weekly_frequency"] = JsonValue(static_cast<double>(subject.weeklyFrequency));
            subjectValue["teacher"] = JsonValue(subject.teacher);
            subjectValue["duration"] = JsonValue(static_cast<double>(subject.duration));
            subjectValue["priority"] = JsonValue(static_cast<double>(subject.priority));
            sectionValue["subjects"].arrayItems().push_back(subjectValue);
        }
        output.arrayItems().push_back(sectionValue);
    }
    return output;
}

JsonValue graphToJson(const unordered_map<string, vector<string>> &graph) {
    JsonValue root = JsonValue::object();
    for (const auto &entry : graph) {
        JsonValue adjacency = JsonValue::array();
        for (const auto &neighbor : entry.second) {
            adjacency.arrayItems().push_back(JsonValue(neighbor));
        }
        root[entry.first] = adjacency;
    }
    return root;
}

JsonValue scheduleResultToJson(const ProblemData &problem, const ScheduleResult &result) {
    JsonValue output = JsonValue::object();
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    output["success"] = JsonValue(result.success);
    output["message"] = JsonValue(result.message);
    output["runtime_ms"] = JsonValue(static_cast<double>(result.runtimeMs));
    output["explored_states"] = JsonValue(static_cast<double>(result.exploredStates));
    output["complexity"] = JsonValue::object();
    output["complexity"]["time"] =
        JsonValue("Worst-case O(P^N) backtracking with heuristic ordering; practical pruning depends on constraints.");
    output["complexity"]["space"] =
        JsonValue("O(N + D*S*(sections+teachers+rooms)) for recursion stack and occupancy structures.");
    output["working_days"] = JsonValue::array();
    output["time_slots"] = JsonValue::array();
    for (const auto &day : problem.workingDays) {
        output["working_days"].arrayItems().push_back(JsonValue(day));
    }
    for (const auto &slot : problem.timeSlots) {
        output["time_slots"].arrayItems().push_back(JsonValue(slot));
    }
    output["classrooms"] = classroomsToJson(problem.classrooms);
    output["teachers"] = teachersToJson(problem.teachers, slotsPerDay);
    output["sections"] = sectionsToJson(problem.sections);

    JsonValue alternatives = JsonValue::array();
    for (const auto &solution : result.alternatives) {
        JsonValue solutionArray = JsonValue::array();
        for (const auto &assignment : solution) {
            solutionArray.arrayItems().push_back(assignmentToJson(assignment));
        }
        alternatives.arrayItems().push_back(solutionArray);
    }
    output["alternatives"] = alternatives;
    output["current_timetable"] = result.alternatives.empty() ? JsonValue::array() : alternatives[0];
    output["conflict_graph"] = graphToJson(result.conflictGraph);
    return output;
}

JsonValue rescheduleResultToJson(const ProblemData &problem, const RescheduleResult &result) {
    JsonValue output = JsonValue::object();
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    output["success"] = JsonValue(result.success);
    output["message"] = JsonValue(result.message);
    output["runtime_ms"] = JsonValue(static_cast<double>(result.runtimeMs));
    output["explored_states"] = JsonValue(static_cast<double>(result.exploredStates));
    output["total_changes_count"] = JsonValue(static_cast<double>(result.totalChangedSlots));
    output["working_days"] = JsonValue::array();
    output["time_slots"] = JsonValue::array();
    for (const auto &day : problem.workingDays) {
        output["working_days"].arrayItems().push_back(JsonValue(day));
    }
    for (const auto &slot : problem.timeSlots) {
        output["time_slots"].arrayItems().push_back(JsonValue(slot));
    }
    output["classrooms"] = classroomsToJson(problem.classrooms);
    output["teachers"] = teachersToJson(problem.teachers, slotsPerDay);
    output["sections"] = sectionsToJson(problem.sections);

    output["current_timetable"] = JsonValue::array();
    for (const auto &assignment : result.updatedAssignments) {
        output["current_timetable"].arrayItems().push_back(assignmentToJson(assignment));
    }

    output["changes"] = JsonValue::array();
    for (const auto &change : result.changes) {
        JsonValue row = JsonValue::object();
        for (const auto &entry : change) {
            row[entry.first] = JsonValue(entry.second);
        }
        output["changes"].arrayItems().push_back(row);
    }
    output["affected_graph"] = graphToJson(result.affectedGraph);
    return output;
}
} // namespace

int main(int argc, char **argv) {
    if (argc < 3) {
        cerr << "Usage: timetable_backend <input.json> <output.json>\n";
        return 1;
    }

    try {
        JsonValue root = parseJsonFile(argv[1]);
        string action = root.contains("action") ? root["action"].asString() : "generate";
        ProblemData problem = loadProblem(root);

        if (action == "modify") {
            MoveRequest request = loadMoveRequest(root);
            Rescheduler rescheduler;
            RescheduleResult result = rescheduler.modify(problem, request);
            writeJsonFile(argv[2], rescheduleResultToJson(problem, result));
        } else {
            Scheduler scheduler;
            ScheduleResult result = scheduler.generate(problem);
            writeJsonFile(argv[2], scheduleResultToJson(problem, result));
        }
        return 0;
    } catch (const exception &error) {
        JsonValue output = JsonValue::object();
        output["success"] = JsonValue(false);
        output["message"] = JsonValue(string("Backend error: ") + error.what());
        writeJsonFile(argv[2], output);
        return 1;
    }
}
