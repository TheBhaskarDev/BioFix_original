// tests/hash_fuzz.cpp
// Random test for the hash table (src/EquipmentHash.h).
//
// Thousands of random adds, removes and lookups are done on the hash table AND
// on std::map (a simple structure that is obviously correct). After every step
// both must agree. Enough machines are added to make the table rehash many times.
// It also checks the load factor stays at or below 0.75.
//
// Run:  make fuzz

#include <iostream>
#include <map>
#include <random>
#include "../src/EquipmentHash.h"
#include "../src/Constants.h"

using namespace std;

int main() {
    const int RUNS = 200, STEPS = 1500;
    long checked = 0;
    int mismatches = 0, firstBad = 0, maxBuckets = 0;

    for (int run = 1; run <= RUNS && mismatches == 0; run++) {
        mt19937 random(run);
        EquipmentHash table;
        map<int, Equipment*> expected;               // the simple, obviously correct copy

        for (int step = 0; step < STEPS; step++) {
            bool wrong = false;
            int op = random() % 10;
            int id = 1 + random() % 20000;

            if (op < 6) {                            // add (if the ID is new)
                if (!expected.count(id)) {
                    Equipment* e = createEquipment(id, "Machine", "ICU", TYPE_IMAGING, STATUS_WORKING);
                    table.insert(e);
                    expected[id] = e;
                }
            }
            else if (op < 9 && !expected.empty()) {  // remove an ID that exists
                auto it = expected.begin();
                advance(it, random() % expected.size());
                table.remove(it->first);
                delete it->second;
                expected.erase(it);
            }
            else {                                   // remove an ID that may not exist
                table.remove(id);
                if (expected.count(id)) { delete expected[id]; expected.erase(id); }
            }

            // ---- compare ----
            if (table.size() != (int)expected.size())
                wrong = true;
            if (4 * table.size() > 3 * table.getBucketCount())       // load factor > 0.75
                wrong = true;
            for (int k = 0; k < 20; k++) {           // random lookups, present or not
                int probe = 1 + random() % 20000;
                Equipment* want = expected.count(probe) ? expected[probe] : nullptr;
                if (table.find(probe) != want)
                    wrong = true;
            }
            if (step % 100 == 0)                     // now and then: every stored machine
                for (auto& kv : expected)
                    if (table.find(kv.first) != kv.second)
                        wrong = true;

            if (table.getBucketCount() > maxBuckets)
                maxBuckets = table.getBucketCount();

            checked++;
            if (wrong) { mismatches++; firstBad = run; break; }
        }

        for (auto& kv : expected)
            delete kv.second;                        // the table only held pointers
    }

    cout << "hash_fuzz: " << checked << " steps checked, mismatches: " << mismatches;
    if (mismatches > 0)
        cout << " (first failing run: " << firstBad << ")";
    cout << ", largest table: " << maxBuckets << " buckets\n";
    return mismatches == 0 ? 0 : 1;
}
