// MaintenanceQueue.h
// Priority queue of maintenance requests, built as an INDEXED BINARY MIN-HEAP.
//
// What comes first (comesBefore):
//   0. requests pinned by hand, in the order staff chose
//   1. effective priority: Urgent, High, Normal (after aging)
//   2. earlier date
//   3. lower request number (the request that arrived first)
//
// Heap in an array: the parent of index i is (i - 1) / 2, its children are
// 2i + 1 and 2i + 2. The first request is always heap[0].
// "Indexed": a second array remembers where each request sits in the heap,
// at position[requestNumber]. Request numbers are small whole numbers (1, 2, 3 ...),
// so they can be used directly as array indexes ("direct addressing", the simplest
// kind of hash table). Finding one request is O(1) instead of O(n).
//
//   enqueue, dequeue, change priority/date: O(log n)   peek, find: O(1)
//   queue in order (heap sort): O(n log n)
//
// Aging: a Normal request that is AGING_DAYS or more days overdue counts as High.
// It never becomes Urgent: that level stays for life-critical work.
// Planned: a request dated after today is "planned"; it is not active yet.
// The code is in MaintenanceQueue.cpp.
// Author: Rajat Rathore

#ifndef BIOFIX_MAINTENANCEQUEUE_H
#define BIOFIX_MAINTENANCEQUEUE_H

#include <string>
#include <vector>
#include "Constants.h"

const int AGING_DAYS = 7;          // days overdue before a Normal request counts as High

struct MaintenanceRequest {
    int requestId = 0;             // unique number of this request (0 = give it a new one)
    int equipmentId = 0;
    std::string date;              // the day the repair is wanted
    std::string description;
    int priority = PRIORITY_NORMAL;           // before aging
    bool manualPriority = false;              // false: from the machine type; true: set by hand
    int effectivePriority = PRIORITY_NORMAL;  // after aging; this decides the order
    int manualRank = 0;            // 0 = normal order; 1, 2, 3 ... = position chosen by hand
    std::string pinnedSince;       // the day it was pinned ("" if not pinned)
};

std::string priorityLabel(int priority);
bool isValidPriority(int priority);
int agedPriority(const MaintenanceRequest& r, const std::string& today);   // "" = no aging

class MaintenanceQueue {
private:
    MaintenanceRequest* heap;                   // the array
    int size;                                   // how many requests are stored
    int capacity;                               // how many fit before the array must grow
    int lastRequestId;                          // highest request number used so far
    std::string today;                          // the day used for aging and "planned"
    std::vector<int> position;                  // position[request number] = index in the heap, or -1

    static bool comesBefore(const MaintenanceRequest& a, const MaintenanceRequest& b);

    // Heap moves that keep 'position' up to date.
    void swapItems(int i, int j);
    void siftUp(int i);
    void siftDown(int i);
    void fix(int i);                            // after one item changed: move it up or down
    void heapify();                             // rebuild the whole heap: O(n)
    void rebuildIndex();
    void remember(int requestId, int index);    // position[requestId] = index (grows the table)
    void grow();
    int indexOf(int requestId) const;           // O(1) with the index
    void removeAt(int i);

    // The same sift-down on any array (used by heap sort on a copy).
    static void siftDownArray(MaintenanceRequest* arr, int n, int i);

public:
    MaintenanceQueue();
    ~MaintenanceQueue();
    MaintenanceQueue(const MaintenanceQueue&) = delete;            // owns its array
    MaintenanceQueue& operator=(const MaintenanceQueue&) = delete;

    void clear();
    void setToday(const std::string& day);      // aging and "planned" depend on it
    const std::string& getToday() const { return today; }

    int enqueue(MaintenanceRequest request);    // returns the request's number
    bool dequeue(MaintenanceRequest& request);
    bool peek(MaintenanceRequest& request) const;

    const MaintenanceRequest* findRequest(int requestId) const;    // read only
    bool removeRequest(int requestId);
    bool changePriority(int requestId, int priority, bool manual);
    bool changeDetails(int requestId, const std::string& date, const std::string& description);

    // ---- manual order ----
    int pinnedCount() const;
    int maxPosition(int requestId) const;       // highest position allowed for this request
    bool moveToPosition(int requestId, int position);
    bool unpin(int requestId);
    void clearManualOrder();
    // How many urgent requests would come AFTER this one if it were moved there.
    int urgentPassedBy(int requestId, int position) const;

    // ---- planned and active requests ----
    bool isActive(const MaintenanceRequest& r) const;   // its day has come
    int countActiveFor(int equipmentId) const;
    bool hasActiveRequestFor(int equipmentId) const { return countActiveFor(equipmentId) > 0; }
    int removeActiveRequestsFor(int equipmentId);

    int removeRequestsFor(int equipmentId);     // all requests of one machine
    int count(int onlyPriority = 0) const;      // 0 = all; otherwise that effective priority
    int countFor(int equipmentId) const;
    bool hasRequestFor(int equipmentId) const { return countFor(equipmentId) > 0; }
    bool isEmpty() const { return size == 0; }

    int getSize() const { return size; }
    const MaintenanceRequest& at(int i) const { return heap[i]; }   // heap order, not sorted

    // New array with every request in queue order (heap sort). Caller must delete[] it.
    MaintenanceRequest* sortedCopy(int& n) const;

    void display() const;
};

#endif
