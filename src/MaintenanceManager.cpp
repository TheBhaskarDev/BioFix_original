// MaintenanceManager.cpp
// Author: Rajat Rathore

#include <fstream>
#include <sstream>
#include "MaintenanceManager.h"
#include "FileManager.h"
#include "HistoryManager.h"
#include "InputHelper.h"
#include "AuditLog.h"
#include "SafeFile.h"

using namespace std;

const string MAINTENANCE_FILE = "maintenance.txt";

// File line: requestNumber|equipmentId|date|priority|auto-or-manual|manualRank|pinnedSince|description
// (manualRank: 0 = normal order, 1, 2, 3 ... = position chosen by hand;
//  pinnedSince: the day it was pinned, or empty)
// Older files (without these columns, priority or request number) are still read.
// "auto" priorities are taken again from the machine type when loading.
void loadMaintenance(MaintenanceQueue& queue, const EquipmentList& list) {
    ifstream file(MAINTENANCE_FILE);

    if (!file)
        return;

    string line;

    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            continue;

        // Split the line at every '|'.
        string parts[9];
        int count = 0;
        stringstream ss(line);
        while (count < 9 && getline(ss, parts[count], '|'))
            count++;

        string reqStr, idStr, date, description;
        string priorityStr = "", mode = "auto", rankStr = "0", pinnedSince = "";

        if (count == 8) {                    // current format
            reqStr = parts[0]; idStr = parts[1]; date = parts[2];
            priorityStr = parts[3]; mode = parts[4]; rankStr = parts[5];
            pinnedSince = parts[6]; description = parts[7];
        }
        else if (count == 7) {               // older format, no pinned-since date
            reqStr = parts[0]; idStr = parts[1]; date = parts[2];
            priorityStr = parts[3]; mode = parts[4]; rankStr = parts[5]; description = parts[6];
        }
        else if (count == 6) {               // older format, no manual position
            reqStr = parts[0]; idStr = parts[1]; date = parts[2];
            priorityStr = parts[3]; mode = parts[4]; description = parts[5];
        }
        else if (count == 4) {               // older format, no priority
            reqStr = parts[0]; idStr = parts[1]; date = parts[2]; description = parts[3];
        }
        else if (count == 3) {               // old format, no request number
            reqStr = "0"; idStr = parts[0]; date = parts[1]; description = parts[2];
        }
        else {
            cout << "Skipping a damaged line in maintenance.txt.\n";
            continue;
        }

        if (!isNumber(reqStr) || reqStr.size() > 9 || !isNumber(idStr) || idStr.size() > 9) {
            cout << "Skipping a line in maintenance.txt: bad number.\n";
            continue;
        }

        if (!isValidDate(date)) {
            cout << "Skipping a line in maintenance.txt: bad date \"" << date << "\".\n";
            continue;
        }

        int id = stoi(idStr);
        Equipment* e = list.findById(id);

        if (e == nullptr) {
            cout << "Skipping a request in maintenance.txt: equipment " << id << " not found.\n";
            continue;
        }

        MaintenanceRequest request;
        request.requestId = stoi(reqStr);
        if (queue.findRequest(request.requestId) != nullptr)
            request.requestId = 0;          // duplicate number: give it a new one
        request.equipmentId = id;
        request.date = date;
        request.description = description;
        request.manualRank = (isNumber(rankStr) && rankStr.size() <= 6) ? stoi(rankStr) : 0;
        request.pinnedSince = (request.manualRank > 0 && isValidDate(pinnedSince)) ? pinnedSince : "";

        // A hand-set priority is kept; otherwise it comes from the machine type.
        if (mode == "manual" && priorityStr.size() == 1 && isNumber(priorityStr) &&
            isValidPriority(stoi(priorityStr))) {
            request.priority = stoi(priorityStr);
            request.manualPriority = true;
        }
        else {
            request.priority = e->getPriority();     // polymorphic call
            request.manualPriority = false;
        }

        queue.enqueue(request);
    }

    file.close();
}

// Writes the queue in order (first request first), safely.
bool saveMaintenanceQueue(const MaintenanceQueue& queue) {
    ostringstream file;
    int n;
    MaintenanceRequest* list = queue.sortedCopy(n);

    for (int i = 0; i < n; i++) {
        file << list[i].requestId << "|"
             << list[i].equipmentId << "|"
             << list[i].date << "|"
             << list[i].priority << "|"
             << (list[i].manualPriority ? "manual" : "auto") << "|"
             << list[i].manualRank << "|"
             << list[i].pinnedSince << "|"
             << list[i].description << "\n";
    }

    delete[] list;
    return saveTextFile(MAINTENANCE_FILE, file.str());
}

// ==================== LOGIC ====================

// priority 0 = automatic (from the machine type); 1 to 3 = set by hand.
ActionResult scheduleRequest(EquipmentList& list, MaintenanceQueue& queue,
                             int id, const string& date, string description, int priority) {
    bool saved = true;   // becomes false if a data file could not be written

    description = trim(description);
    Equipment* e = list.findById(id);

    if (e == nullptr)
        return {false, "Equipment not found."};
    if (!isValidDate(date))
        return {false, "Invalid date. Use YYYY-MM-DD, for example 2026-10-21."};
    if (!isValidText(description))
        return {false, "Description must be 1 to 60 characters, without the | character."};
    if (priority != 0 && !isValidPriority(priority))
        return {false, "Priority must be Auto, 1, 2 or 3."};

    MaintenanceRequest request;
    request.equipmentId = id;
    request.date = date;
    request.description = description;

    if (priority == 0) {
        request.priority = e->getPriority();   // each subclass gives its own priority
        request.manualPriority = false;
    }
    else {
        request.priority = priority;
        request.manualPriority = true;
    }

    int number = queue.enqueue(request);
    const MaintenanceRequest* added = queue.findRequest(number);
    bool planned = !queue.isActive(*added);

    // A repair for a later day is only planned: the machine keeps working until then.
    if (!planned)
        e->setStatus(STATUS_MAINTENANCE);

    saved = saveFiles(list) && saved;
    saved = saveMaintenanceQueue(queue) && saved;

    string message = planned
        ? "Maintenance planned for " + date + ". " + e->getName() + " stays " + e->getStatus() +
          " until that day."
        : "Maintenance scheduled successfully.";
    message += "\nPriority: " + priorityLabel(request.priority) +
               (request.manualPriority ? " (set by hand)" : " (from machine type)");
    auditLog(planned ? "Planned repair" : "Scheduled repair",
             "#" + to_string(number) + " for " + to_string(id) + " " + e->getName() + " on " + date + ", " +
             priorityLabel(request.priority) + ": " + description);
    return afterSave(saved, message);
}

// Finishes one request (requestId 0 = the first in the queue) and records it in the history.
ActionResult completeRequest(EquipmentList& list, MaintenanceQueue& queue,
                             RepairHistory& history, int requestId, const string& completedDate) {
    bool saved = true;   // becomes false if a data file could not be written

    MaintenanceRequest request;

    if (requestId == 0) {
        if (!queue.peek(request))
            return {false, "Maintenance queue is empty."};
    }
    else {
        const MaintenanceRequest* found = queue.findRequest(requestId);
        if (found == nullptr)
            return {false, "Maintenance request not found."};
        request = *found;
    }

    if (!isValidDate(completedDate))
        return {false, "Invalid date. Use YYYY-MM-DD, for example 2026-10-21."};
    if (daysBetween(request.date, completedDate) < 0)
        return {false, "Completion date cannot be before the request date (" + request.date + ")."};

    queue.removeRequest(request.requestId);

    RepairRecord record;
    record.equipmentId = request.equipmentId;
    record.requestDate = request.date;
    record.completedDate = completedDate;
    record.downtimeDays = daysBetween(request.date, completedDate);
    record.description = request.description;

    history.push(record);

    // The machine is working again unless another request for it is still waiting.
    Equipment* e = list.findById(request.equipmentId);
    if (e != nullptr && !queue.hasActiveRequestFor(request.equipmentId))
        e->setStatus(STATUS_WORKING);

    saved = saveFiles(list) && saved;
    saved = saveMaintenanceQueue(queue) && saved;
    saved = saveHistory(history) && saved;

    auditLog("Completed repair", "#" + to_string(request.requestId) + " for " + to_string(request.equipmentId) +
             ", completed " + completedDate + ", downtime " + to_string(record.downtimeDays) + " day(s)");
    return afterSave(saved, "Request #" + to_string(request.requestId) + " completed. Downtime: " +
                  to_string(record.downtimeDays) + " day(s).");
}

ActionResult completeNextRequest(EquipmentList& list, MaintenanceQueue& queue,
                                 RepairHistory& history, const string& completedDate) {
    return completeRequest(list, queue, history, 0, completedDate);
}

// Changes the date and description of one waiting request.
// The date takes part in the order, so the request may move.
ActionResult updateRequest(MaintenanceQueue& queue, int requestId,
                           const string& date, string description) {
    bool saved = true;   // becomes false if a data file could not be written

    description = trim(description);
    const MaintenanceRequest* request = queue.findRequest(requestId);

    if (request == nullptr)
        return {false, "Maintenance request not found."};
    if (!isValidDate(date))
        return {false, "Invalid date. Use YYYY-MM-DD, for example 2026-10-21."};
    if (!isValidText(description))
        return {false, "Description must be 1 to 60 characters, without the | character."};

    queue.changeDetails(requestId, date, description);
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Edited request", "#" + to_string(requestId) + ": " + date + ", " + description);
    return afterSave(saved, "Maintenance request #" + to_string(requestId) + " updated.");
}

// Changes one request's priority. 0 = automatic (back to the machine type's priority).
// The request moves to its new place in the queue.
ActionResult setRequestPriority(const EquipmentList& list, MaintenanceQueue& queue,
                                int requestId, int priority) {
    bool saved = true;   // becomes false if a data file could not be written

    const MaintenanceRequest* request = queue.findRequest(requestId);

    if (request == nullptr)
        return {false, "Maintenance request not found."};
    if (priority != 0 && !isValidPriority(priority))
        return {false, "Priority must be Auto, 1, 2 or 3."};

    bool manual = priority != 0;

    if (!manual) {
        Equipment* e = list.findById(request->equipmentId);
        priority = e != nullptr ? e->getPriority() : PRIORITY_NORMAL;   // polymorphic call
    }

    queue.changePriority(requestId, priority, manual);
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Changed priority", "#" + to_string(requestId) + " is now " + priorityLabel(priority) +
             (manual ? " (set by hand)" : " (from machine type)"));
    return afterSave(saved, "Request #" + to_string(requestId) + " is now " + priorityLabel(priority) +
                  (manual ? " (set by hand)." : " (from machine type)."));
}

// Pins a request at a position of the pinned group at the top (1 = done first),
// or moves it inside that group.
// How many urgent (P1) requests this move would newly put behind the request.
// (Moving inside the pinned group only counts the ones it passes now.)
int newUrgentPassed(const MaintenanceQueue& queue, int requestId, int position) {
    const MaintenanceRequest* r = queue.findRequest(requestId);
    if (r == nullptr)
        return 0;

    int now = 0;
    if (r->manualRank > 0) {                  // its current place in the pinned group
        int place = 1;
        for (int i = 0; i < queue.getSize(); i++)
            if (queue.at(i).manualRank > 0 && queue.at(i).manualRank < r->manualRank)
                place++;
        now = queue.urgentPassedBy(requestId, place);
    }
    int after = queue.urgentPassedBy(requestId, position) - now;
    return after > 0 ? after : 0;
}

// Pins a request at a position of the pinned group at the top (1 = done first),
// or moves it inside that group. Putting a non-urgent request ahead of urgent
// ones needs 'confirmed' to be true.
ActionResult moveRequestToPosition(MaintenanceQueue& queue, int requestId, int position, bool confirmed) {
    bool saved = true;   // becomes false if a data file could not be written
    const MaintenanceRequest* r = queue.findRequest(requestId);
    if (r == nullptr)
        return {false, "Maintenance request not found."};

    int highest = queue.maxPosition(requestId);
    if (position < 1 || position > highest)
        return {false, "Position must be between 1 and " + to_string(highest) +
                       " (the pinned requests at the top)."};

    int passed = newUrgentPassed(queue, requestId, position);
    if (passed > 0 && !confirmed)
        return {false, "This puts request #" + to_string(requestId) + " (" + priorityLabel(r->effectivePriority) +
                       ") ahead of " + to_string(passed) + " urgent (P1) request(s). Confirm to continue."};

    queue.moveToPosition(requestId, position);
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Pinned request", "#" + to_string(requestId) + " at position " + to_string(position) +
             (passed > 0 ? ", ahead of " + to_string(passed) + " urgent request(s), confirmed" : ""));
    return afterSave(saved, "Request #" + to_string(requestId) + " is pinned at position " +
                            to_string(position) + ".");
}

// Puts one request back into the normal priority order.
ActionResult unpinRequest(MaintenanceQueue& queue, int requestId) {
    bool saved = true;   // becomes false if a data file could not be written

    const MaintenanceRequest* request = queue.findRequest(requestId);

    if (request == nullptr)
        return {false, "Maintenance request not found."};
    if (request->manualRank == 0)
        return {false, "Request #" + to_string(requestId) + " is already in the normal order."};

    queue.unpin(requestId);
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Unpinned request", "#" + to_string(requestId));
    return afterSave(saved, "Request #" + to_string(requestId) + " is back in the normal priority order.");
}

// Puts every request back into the normal priority order.
ActionResult resetManualOrder(MaintenanceQueue& queue) {
    bool saved = true;   // becomes false if a data file could not be written

    int pinned = queue.pinnedCount();
    if (pinned == 0)
        return {false, "No request has an order set by hand."};

    queue.clearManualOrder();
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Reset order", to_string(pinned) + " request(s) unpinned");
    return afterSave(saved, "Order reset: " + to_string(pinned) + " request(s) are back in the normal priority order.");
}

// Removes one waiting request without repairing anything.
// If the machine has no other waiting request, it is Working again.
ActionResult cancelRequest(EquipmentList& list, MaintenanceQueue& queue, int requestId) {
    bool saved = true;   // becomes false if a data file could not be written

    const MaintenanceRequest* request = queue.findRequest(requestId);

    if (request == nullptr)
        return {false, "Maintenance request not found."};

    int equipmentId = request->equipmentId;
    queue.removeRequest(requestId);

    string message = "Maintenance request #" + to_string(requestId) + " cancelled.";

    Equipment* e = list.findById(equipmentId);
    if (e != nullptr && !queue.hasActiveRequestFor(equipmentId) && e->getStatus() == STATUS_MAINTENANCE) {
        e->setStatus(STATUS_WORKING);
        message += "\n" + e->getName() + " is Working again.";
    }

    saved = saveFiles(list) && saved;
    saved = saveMaintenanceQueue(queue) && saved;

    auditLog("Cancelled request", "#" + to_string(requestId) + " for " + to_string(equipmentId));
    return afterSave(saved, message);
}

// Earlier date first; same date: lower priority number (more urgent) first;
// then the older request (lower request number) first.
static bool earlierThan(const MaintenanceRequest& a, const MaintenanceRequest& b) {
    if (a.date != b.date) return a.date < b.date;     // YYYY-MM-DD sorts like text
    if (a.effectivePriority != b.effectivePriority) return a.effectivePriority < b.effectivePriority;
    return a.requestId < b.requestId;
}

int dueRequests(const MaintenanceQueue& queue, const string& today, int withinDays,
                MaintenanceRequest*& due) {
    int n = queue.count();
    due = new MaintenanceRequest[n > 0 ? n : 1];
    int used = 0;

    // 1. Keep only requests that are overdue, today, or coming soon.
    for (int i = 0; i < queue.getSize(); i++)
        if (daysBetween(today, queue.at(i).date) <= withinDays)
            due[used++] = queue.at(i);

    // 2. Insertion sort by date.
    for (int i = 1; i < used; i++) {
        MaintenanceRequest key = due[i];
        int j = i - 1;

        while (j >= 0 && earlierThan(key, due[j])) {
            due[j + 1] = due[j];
            j--;
        }

        due[j + 1] = key;
    }

    return used;
}

// Planned repairs whose day has come: their machines become "Under Maintenance".
// Called before every menu choice and every web request. Returns how many changed.
int activateDueRequests(EquipmentList& list, MaintenanceQueue& queue) {
    int changed = 0;
    string source = getAuditSource();
    setAuditSource("System");                 // nobody clicked anything: the day came

    for (int i = 0; i < queue.getSize(); i++) {
        const MaintenanceRequest& r = queue.at(i);
        Equipment* e = list.findById(r.equipmentId);

        if (e != nullptr && queue.isActive(r) && e->getStatus() != STATUS_MAINTENANCE) {
            e->setStatus(STATUS_MAINTENANCE);
            changed++;
            auditLog("Planned repair started", to_string(e->getId()) + " " + e->getName() +
                     " is now Under Maintenance (request #" + to_string(r.requestId) + ")");
        }
    }

    setAuditSource(source);
    if (changed > 0)
        saveFiles(list);
    return changed;
}
