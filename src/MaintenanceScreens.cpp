// MaintenanceScreens.cpp
// The command-line screens for maintenance (menus 9, 11, 14 to 18).
// They only ask questions and print results; every rule is in the logic
// functions of MaintenanceManager.cpp, which the website uses too.
// Author: Rajat Rathore

#include <iostream>
#include "MaintenanceScreens.h"
#include "MaintenanceManager.h"
#include "InputHelper.h"

using namespace std;

void scheduleMaintenance(EquipmentList& list, MaintenanceQueue& queue) {
    int id = readInt("\nEnter equipment ID: ");
    if (inputEnded())
        return;

    if (list.findById(id) == nullptr) {
        cout << "Equipment not found.\n";
        return;
    }

    string date = readDate("Enter maintenance date (YYYY-MM-DD): ");
    if (date.empty()) return;

    string description = readText("Enter maintenance description: ");
    if (description.empty()) return;

    ActionResult result = scheduleRequest(list, queue, id, date, description);
    cout << "\n" << result.message << "\n";
}

void processNextRequest(EquipmentList& list, MaintenanceQueue& queue,
                        RepairHistory& history) {
    MaintenanceRequest request;

    if (!queue.peek(request)) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    cout << "\nNext maintenance request (first in the queue):\n";
    cout << "Request: #" << request.requestId << endl;
    cout << "Equipment ID: " << request.equipmentId << endl;
    cout << "Priority: " << priorityLabel(request.effectivePriority)
         << (request.effectivePriority != request.priority ? " (aged from " + priorityLabel(request.priority) + ")"
             : request.manualPriority ? " (set by hand)" : "") << endl;
    cout << "Date: " << request.date << endl;
    cout << "Description: " << request.description << endl;

    // Ask until the completion date is accepted.
    while (true) {
        string completed = readDate("Enter completion date (YYYY-MM-DD): ");
        if (completed.empty())          // input ended: nothing was removed
            return;

        ActionResult result = completeNextRequest(list, queue, history, completed);

        if (result.ok) {
            cout << "\n" << result.message << "\n";
            return;
        }

        cout << result.message << "\n";
    }
}

// Menu option 14: change the date or description of one request.
void editMaintenanceRequest(MaintenanceQueue& queue) {
    if (queue.isEmpty()) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    queue.display();

    int number = readInt("\nEnter request number to edit (the number after #): ");
    if (inputEnded())
        return;

    const MaintenanceRequest* request = queue.findRequest(number);
    if (request == nullptr) {
        cout << "Maintenance request not found.\n";
        return;
    }

    cout << "Current: " << request->date << ", " << request->description << "\n";

    string date = readDate("Enter new date (YYYY-MM-DD): ");
    if (date.empty()) return;

    string description = readText("Enter new description: ");
    if (description.empty()) return;

    ActionResult result = updateRequest(queue, number, date, description);
    cout << "\n" << result.message << "\n";
}

// Menu option 15: remove one request without repairing.
void cancelMaintenanceRequest(EquipmentList& list, MaintenanceQueue& queue) {
    if (queue.isEmpty()) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    queue.display();

    int number = readInt("\nEnter request number to cancel (the number after #): ");
    if (inputEnded())
        return;

    ActionResult result = cancelRequest(list, queue, number);
    cout << "\n" << result.message << "\n";
}

// Menu option 16: change the priority of one request.
void changeRequestPriority(const EquipmentList& list, MaintenanceQueue& queue) {
    if (queue.isEmpty()) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    queue.display();

    int number = readInt("\nEnter request number (the number after #): ");
    if (inputEnded())
        return;

    const MaintenanceRequest* request = queue.findRequest(number);
    if (request == nullptr) {
        cout << "Maintenance request not found.\n";
        return;
    }

    Equipment* e = list.findById(request->equipmentId);
    int automatic = e != nullptr ? e->getPriority() : PRIORITY_NORMAL;

    int priority;
    while (true) {
        cout << "\nSelect Priority:\n";
        cout << "0. Auto, from machine type (" << priorityLabel(automatic) << ")\n";
        cout << "1. P1 Urgent\n";
        cout << "2. P2 High\n";
        cout << "3. P3 Normal\n";

        priority = readInt("Enter choice: ");
        if (inputEnded())
            return;
        if (priority >= 0 && priority <= 3)
            break;

        cout << "Invalid choice. Try again.\n";
    }

    ActionResult result = setRequestPriority(list, queue, number, priority);
    cout << "\n" << result.message << "\n";
}

// Menu option 17: complete any request, not only the first one
// (for example when the first one is waiting for a spare part).
void completeSpecificRequest(EquipmentList& list, MaintenanceQueue& queue,
                             RepairHistory& history) {
    if (queue.isEmpty()) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    queue.display();

    int number = readInt("\nEnter request number to complete (the number after #): ");
    if (inputEnded())
        return;

    const MaintenanceRequest* request = queue.findRequest(number);
    if (request == nullptr) {
        cout << "Maintenance request not found.\n";
        return;
    }

    cout << "Request #" << number << ": equipment " << request->equipmentId << ", "
         << request->date << ", " << request->description << "\n";

    while (true) {
        string completed = readDate("Enter completion date (YYYY-MM-DD): ");
        if (completed.empty())
            return;

        ActionResult result = completeRequest(list, queue, history, number, completed);

        if (result.ok) {
            cout << "\n" << result.message << "\n";
            return;
        }

        cout << result.message << "\n";
    }
}

// Menu option 18: put a request at the position you want.
void changeRequestPosition(MaintenanceQueue& queue) {
    if (queue.isEmpty()) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    queue.display();

    int number = readInt("\nEnter request number to move (or 0 to reset the whole order): ");
    if (inputEnded())
        return;

    if (number == 0) {
        cout << "\n" << resetManualOrder(queue).message << "\n";
        return;
    }

    const MaintenanceRequest* request = queue.findRequest(number);
    if (request == nullptr) {
        cout << "Maintenance request not found.\n";
        return;
    }

    int highest = queue.maxPosition(number);
    cout << "Pinned requests stay at the top in the order you choose.\n";
    int position = readInt("Position among the pinned requests (1 to " + to_string(highest) +
                           "), or 0 to put it back in the normal order: ");
    if (inputEnded())
        return;

    if (position == 0) {
        cout << "\n" << unpinRequest(queue, number).message << "\n";
        return;
    }

    // Putting a request ahead of urgent ones needs a confirmation.
    bool confirmed = false;
    bool validPosition = position >= 1 && position <= queue.maxPosition(number);
    int passed = validPosition ? newUrgentPassed(queue, number, position) : 0;
    if (passed > 0) {
        cout << "Careful: this puts request #" << number << " (" << priorityLabel(request->effectivePriority)
             << ") ahead of " << passed << " urgent (P1) request(s).\n";
        if (readInt("Type 1 to continue or 0 to stop: ") != 1) {
            cout << "\nNothing was changed.\n";
            return;
        }
        confirmed = true;
    }

    ActionResult result = moveRequestToPosition(queue, number, position, confirmed);
    cout << "\n" << result.message << "\n";
}
