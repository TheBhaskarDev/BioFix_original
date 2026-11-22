// MaintenanceQueue.cpp
// Author: Rajat Rathore

#include <iomanip>
#include <iostream>
#include <utility>
#include "MaintenanceQueue.h"
#include "InputHelper.h"

using namespace std;

// ---------------- small helpers ----------------

string priorityLabel(int priority) {
    if (priority == PRIORITY_URGENT) return "P1 Urgent";
    if (priority == PRIORITY_HIGH) return "P2 High";
    return "P3 Normal";
}

bool isValidPriority(int priority) {
    return priority >= PRIORITY_URGENT && priority <= PRIORITY_NORMAL;
}

int agedPriority(const MaintenanceRequest& r, const string& today) {
    if (today.empty() || !isValidDate(r.date) || r.priority != PRIORITY_NORMAL)
        return r.priority;                     // only Normal can age

    int overdue = daysBetween(r.date, today);  // days since the request date
    return overdue >= AGING_DAYS ? PRIORITY_HIGH : PRIORITY_NORMAL;   // never Urgent
}

bool MaintenanceQueue::comesBefore(const MaintenanceRequest& a, const MaintenanceRequest& b) {
    bool aPinned = a.manualRank > 0, bPinned = b.manualRank > 0;
    if (aPinned != bPinned)
        return aPinned;                        // pinned requests first
    if (aPinned && a.manualRank != b.manualRank)
        return a.manualRank < b.manualRank;    // in the order chosen by hand

    if (a.effectivePriority != b.effectivePriority)
        return a.effectivePriority < b.effectivePriority;
    if (a.date != b.date)
        return a.date < b.date;                // YYYY-MM-DD compares like text
    return a.requestId < b.requestId;
}

// ---------------- heap moves (they keep the index up to date) ----------------

void MaintenanceQueue::remember(int requestId, int index) {
    if (requestId >= (int)position.size())
        position.resize(requestId * 2 + 16, -1);   // grow like a dynamic array
    position[requestId] = index;
}

void MaintenanceQueue::swapItems(int i, int j) {
    swap(heap[i], heap[j]);
    position[heap[i].requestId] = i;
    position[heap[j].requestId] = j;
}

void MaintenanceQueue::siftUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!comesBefore(heap[i], heap[parent]))
            break;
        swapItems(i, parent);
        i = parent;
    }
}

void MaintenanceQueue::siftDown(int i) {
    while (true) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < size && comesBefore(heap[left], heap[best])) best = left;
        if (right < size && comesBefore(heap[right], heap[best])) best = right;
        if (best == i)
            break;
        swapItems(i, best);
        i = best;
    }
}

void MaintenanceQueue::fix(int i) {
    if (i > 0 && comesBefore(heap[i], heap[(i - 1) / 2]))
        siftUp(i);
    else
        siftDown(i);
}

void MaintenanceQueue::siftDownArray(MaintenanceRequest* arr, int n, int i) {
    while (true) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < n && comesBefore(arr[left], arr[best])) best = left;
        if (right < n && comesBefore(arr[right], arr[best])) best = right;
        if (best == i)
            break;
        swap(arr[i], arr[best]);
        i = best;
    }
}

void MaintenanceQueue::heapify() {
    for (int i = size / 2 - 1; i >= 0; i--)
        siftDownArray(heap, size, i);
    rebuildIndex();
}

void MaintenanceQueue::rebuildIndex() {
    for (int& p : position)
        p = -1;
    for (int i = 0; i < size; i++)
        remember(heap[i].requestId, i);
}

void MaintenanceQueue::grow() {
    capacity *= 2;
    MaintenanceRequest* bigger = new MaintenanceRequest[capacity];
    for (int i = 0; i < size; i++)
        bigger[i] = heap[i];                   // same places, so the index stays right
    delete[] heap;
    heap = bigger;
}

int MaintenanceQueue::indexOf(int requestId) const {
    if (requestId < 0 || requestId >= (int)position.size())
        return -1;
    return position[requestId];
}

void MaintenanceQueue::removeAt(int i) {
    position[heap[i].requestId] = -1;
    size--;
    if (i < size) {
        heap[i] = heap[size];                  // move the last item into the gap
        position[heap[i].requestId] = i;
        fix(i);
    }
}

// ---------------- basic queue ----------------

MaintenanceQueue::MaintenanceQueue() {
    capacity = 16;
    heap = new MaintenanceRequest[capacity];
    size = 0;
    lastRequestId = 0;
}

MaintenanceQueue::~MaintenanceQueue() {
    delete[] heap;
}

void MaintenanceQueue::clear() {
    size = 0;
    for (int& p : position)
        p = -1;
}

void MaintenanceQueue::setToday(const string& day) {
    if (day == today)
        return;
    today = day;
    for (int i = 0; i < size; i++)
        heap[i].effectivePriority = agedPriority(heap[i], today);
    heapify();
}

int MaintenanceQueue::enqueue(MaintenanceRequest request) {
    if (request.requestId <= 0 || indexOf(request.requestId) >= 0)
        request.requestId = ++lastRequestId;   // new (or duplicate) number
    else if (request.requestId > lastRequestId)
        lastRequestId = request.requestId;

    request.effectivePriority = agedPriority(request, today);

    if (size == capacity)
        grow();

    heap[size] = request;
    remember(request.requestId, size);
    size++;
    siftUp(size - 1);
    return request.requestId;
}

bool MaintenanceQueue::dequeue(MaintenanceRequest& request) {
    if (size == 0)
        return false;
    request = heap[0];
    removeAt(0);
    return true;
}

bool MaintenanceQueue::peek(MaintenanceRequest& request) const {
    if (size == 0)
        return false;
    request = heap[0];
    return true;
}

const MaintenanceRequest* MaintenanceQueue::findRequest(int requestId) const {
    int i = indexOf(requestId);
    return i < 0 ? nullptr : &heap[i];
}

bool MaintenanceQueue::removeRequest(int requestId) {
    int i = indexOf(requestId);
    if (i < 0)
        return false;
    removeAt(i);
    return true;
}

bool MaintenanceQueue::changePriority(int requestId, int priority, bool manual) {
    int i = indexOf(requestId);
    if (i < 0)
        return false;
    heap[i].priority = priority;
    heap[i].manualPriority = manual;
    heap[i].effectivePriority = agedPriority(heap[i], today);
    fix(i);
    return true;
}

bool MaintenanceQueue::changeDetails(int requestId, const string& date, const string& description) {
    int i = indexOf(requestId);
    if (i < 0)
        return false;
    heap[i].date = date;
    heap[i].description = description;
    heap[i].effectivePriority = agedPriority(heap[i], today);
    fix(i);
    return true;
}

// ---------------- manual order ----------------

int MaintenanceQueue::pinnedCount() const {
    int c = 0;
    for (int i = 0; i < size; i++)
        if (heap[i].manualRank > 0)
            c++;
    return c;
}

int MaintenanceQueue::maxPosition(int requestId) const {
    int i = indexOf(requestId);
    if (i < 0)
        return 0;
    return pinnedCount() + (heap[i].manualRank > 0 ? 0 : 1);
}

bool MaintenanceQueue::moveToPosition(int requestId, int pos) {
    int target = indexOf(requestId);
    if (target < 0 || pos < 1 || pos > maxPosition(requestId))
        return false;

    if (heap[target].manualRank == 0)
        heap[target].pinnedSince = today;      // newly pinned: remember the day

    // 1. the pinned requests in their current order, without the one we move
    int n;
    MaintenanceRequest* order = sortedCopy(n);
    int* pinned = new int[n + 1];
    int k = 0;
    for (int i = 0; i < n; i++)
        if (order[i].manualRank > 0 && order[i].requestId != requestId)
            pinned[k++] = order[i].requestId;
    delete[] order;

    // 2. put it in at the chosen position
    for (int i = k; i > pos - 1; i--)
        pinned[i] = pinned[i - 1];
    pinned[pos - 1] = requestId;
    k++;

    // 3. number the pinned group 1, 2, 3 ... (everything else stays 0)
    for (int i = 0; i < size; i++)
        heap[i].manualRank = 0;
    for (int j = 0; j < k; j++)
        heap[indexOf(pinned[j])].manualRank = j + 1;

    delete[] pinned;
    heapify();
    return true;
}

bool MaintenanceQueue::unpin(int requestId) {
    int i = indexOf(requestId);
    if (i < 0 || heap[i].manualRank == 0)
        return false;
    heap[i].manualRank = 0;
    heap[i].pinnedSince = "";
    fix(i);
    return true;
}

void MaintenanceQueue::clearManualOrder() {
    for (int i = 0; i < size; i++) {
        heap[i].manualRank = 0;
        heap[i].pinnedSince = "";
    }
    heapify();
}

int MaintenanceQueue::urgentPassedBy(int requestId, int pos) const {
    int i = indexOf(requestId);
    if (i < 0 || heap[i].effectivePriority == PRIORITY_URGENT)
        return 0;                              // an urgent request passes nobody it shouldn't

    // Every urgent request that is not pinned ahead of the new position.
    int n;
    MaintenanceRequest* order = sortedCopy(n);
    int pinnedAhead = 0, passed = 0;
    for (int j = 0; j < n; j++) {
        const MaintenanceRequest& r = order[j];
        if (r.requestId == requestId)
            continue;
        bool aheadOfIt = r.manualRank > 0 && pinnedAhead < pos - 1;
        if (r.manualRank > 0 && pinnedAhead < pos - 1)
            pinnedAhead++;
        if (!aheadOfIt && r.effectivePriority == PRIORITY_URGENT)
            passed++;
    }
    delete[] order;
    return passed;
}

// ---------------- planned and active ----------------

bool MaintenanceQueue::isActive(const MaintenanceRequest& r) const {
    return today.empty() || !isValidDate(r.date) || daysBetween(r.date, today) >= 0;
}

int MaintenanceQueue::countActiveFor(int equipmentId) const {
    int c = 0;
    for (int i = 0; i < size; i++)
        if (heap[i].equipmentId == equipmentId && isActive(heap[i]))
            c++;
    return c;
}

int MaintenanceQueue::removeActiveRequestsFor(int equipmentId) {
    int kept = 0;
    for (int i = 0; i < size; i++)
        if (!(heap[i].equipmentId == equipmentId && isActive(heap[i])))
            heap[kept++] = heap[i];
    int removed = size - kept;
    size = kept;
    heapify();
    return removed;
}

// ---------------- whole-queue questions ----------------

// Keep the others, then rebuild once. (Removing one by one in a loop is unsafe:
// the item moved into the gap can climb past the loop's position.)
int MaintenanceQueue::removeRequestsFor(int equipmentId) {
    int kept = 0;
    for (int i = 0; i < size; i++)
        if (heap[i].equipmentId != equipmentId)
            heap[kept++] = heap[i];
    int removed = size - kept;
    size = kept;
    heapify();
    return removed;
}

int MaintenanceQueue::count(int onlyPriority) const {
    if (onlyPriority == 0)
        return size;
    int c = 0;
    for (int i = 0; i < size; i++)
        if (heap[i].effectivePriority == onlyPriority)
            c++;
    return c;
}

int MaintenanceQueue::countFor(int equipmentId) const {
    int c = 0;
    for (int i = 0; i < size; i++)
        if (heap[i].equipmentId == equipmentId)
            c++;
    return c;
}

// Heap sort: copy the heap, then take the first item out again and again.
MaintenanceRequest* MaintenanceQueue::sortedCopy(int& n) const {
    n = size;
    MaintenanceRequest* work = new MaintenanceRequest[size > 0 ? size : 1];
    MaintenanceRequest* sorted = new MaintenanceRequest[size > 0 ? size : 1];

    for (int i = 0; i < size; i++)
        work[i] = heap[i];                     // the copy is already a valid heap

    int left = size;
    for (int k = 0; k < size; k++) {
        sorted[k] = work[0];
        left--;
        work[0] = work[left];
        siftDownArray(work, left, 0);
    }

    delete[] work;
    return sorted;
}

void MaintenanceQueue::display() const {
    if (size == 0) {
        cout << "\nMaintenance queue is empty.\n";
        return;
    }

    int n;
    MaintenanceRequest* list = sortedCopy(n);

    cout << "\n" << left << setw(6) << "Req" << setw(6) << "ID" << setw(40) << "Priority"
         << setw(12) << "Date" << "Description\n";
    cout << string(88, '-') << "\n";

    for (int i = 0; i < n; i++) {
        const MaintenanceRequest& r = list[i];
        string label = priorityLabel(r.effectivePriority);
        if (r.manualRank > 0)
            label += r.pinnedSince.empty() ? " (pinned)" : " (pinned since " + r.pinnedSince + ")";
        else if (r.effectivePriority != r.priority)
            label += " (aged)";
        else if (r.manualPriority)
            label += " (manual)";
        if (!isActive(r))
            label += " (planned)";

        cout << left << setw(6) << ("#" + to_string(r.requestId)) << setw(6) << r.equipmentId
             << setw(40) << label << setw(12) << r.date << r.description << "\n";
    }

    delete[] list;
}
