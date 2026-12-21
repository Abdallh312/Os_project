/*
 * CET212 - Operating System 1 (Fall 2026)
 * Elsewedy University of Technology - Polytechnic of Egypt
 * Project 7: Disk Scheduling Algorithms Simulation
 *
 * Implements:
 *   1. Core Disk Scheduling Algorithms: FCFS, SSTF, SCAN, C-SCAN
 *   2. Performance Metrics: Total Head Movement, Total Seek Time,
 *      Average Seek Time, Rotational Latency, and Total Access Time
 *   3. Extensions:
 *      - ASCII Disk Head Movement Visualization
 *      - Real-Time Priority I/O Scheduling
 *      - HDD vs. SSD Scheduling Comparison
 *
 * Compile: g++ -std=c++17 -O2 -Wall -Wextra disk_scheduler.cpp -o disk_scheduler.exe
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Direction for elevator algorithms (SCAN / C-SCAN)
enum class Direction { UP, DOWN };

// Request priority for the Real-Time Priority extension
struct DiskRequest {
    int track;
    bool highPriority; // true = Real-Time / High Priority, false = Normal
};

// Stores the complete simulation result of one algorithm
struct SimulationResult {
    string algorithmName;
    vector<int> sequence;      // Head path starting with initialHead
    int totalHeadMovement;     // Total cylinders/tracks traversed
    int returnJumpDistance;    // Non-zero only for C-SCAN boundary wrap (e.g., 199 -> 0)
    double avgHeadMovement;    // Average cylinders per request
    double totalSeekTimeMs;    // totalHeadMovement * seekTimePerTrackMs
    double avgSeekTimeMs;      // totalSeekTimeMs / numRequests
    double avgRotationalMs;    // 0.5 * (60000 / rpm) per request
    double totalAccessTimeMs;  // totalSeekTimeMs + (numRequests * avgRotationalMs)
};

// Helper: safe integer input in [minVal, maxVal]
int readIntInRange(const string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        cout << "  [Error] Please enter an integer between " << minVal << " and " << maxVal << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Helper: safe double input >= minVal
double readDoubleMin(const string& prompt, double minVal) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal) {
            return value;
        }
        cout << "  [Error] Please enter a number >= " << minVal << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Compute timing metrics from the head movement sequence
SimulationResult buildResult(
    const string& name,
    const vector<int>& sequence,
    int numRequests,
    int returnJumpDistance,
    double seekTimePerTrackMs,
    double rpm
) {
    int totalMovement = 0;
    for (size_t i = 1; i < sequence.size(); ++i) {
        totalMovement += abs(sequence[i] - sequence[i - 1]);
    }

    double avgMovement = (numRequests > 0) ? static_cast<double>(totalMovement) / numRequests : 0.0;
    double totalSeekMs = totalMovement * seekTimePerTrackMs;
    double avgSeekMs = (numRequests > 0) ? totalSeekMs / numRequests : 0.0;

    // Average rotational latency = half of one full disk rotation (in ms)
    double avgRotMs = (rpm > 0.0) ? (0.5 * (60000.0 / rpm)) : 0.0;
    double totalAccessMs = totalSeekMs + (numRequests * avgRotMs);

    return SimulationResult{
        name,
        sequence,
        totalMovement,
        returnJumpDistance,
        avgMovement,
        totalSeekMs,
        avgSeekMs,
        avgRotMs,
        totalAccessMs
    };
}

// 1. FCFS: First-Come, First-Served
SimulationResult runFCFS(
    const vector<int>& requests,
    int initialHead,
    double seekTimePerTrackMs,
    double rpm
) {
    vector<int> sequence;
    sequence.push_back(initialHead);
    for (int req : requests) {
        sequence.push_back(req);
    }
    return buildResult("FCFS", sequence, static_cast<int>(requests.size()), 0, seekTimePerTrackMs, rpm);
}

// 2. SSTF: Shortest Seek Time First
SimulationResult runSSTF(
    const vector<int>& requests,
    int initialHead,
    double seekTimePerTrackMs,
    double rpm
) {
    vector<int> sequence;
    sequence.push_back(initialHead);

    vector<bool> visited(requests.size(), false);
    int currentHead = initialHead;

    for (size_t step = 0; step < requests.size(); ++step) {
        int bestIdx = -1;
        int minDistance = numeric_limits<int>::max();

        for (size_t i = 0; i < requests.size(); ++i) {
            if (!visited[i]) {
                int dist = abs(requests[i] - currentHead);
                if (dist < minDistance) {
                    minDistance = dist;
                    bestIdx = static_cast<int>(i);
                }
            }
        }

        visited[bestIdx] = true;
        currentHead = requests[bestIdx];
        sequence.push_back(currentHead);
    }

    return buildResult("SSTF", sequence, static_cast<int>(requests.size()), 0, seekTimePerTrackMs, rpm);
}

// 3. SCAN: Elevator Algorithm
SimulationResult runSCAN(
    const vector<int>& requests,
    int initialHead,
    int diskSize,
    Direction dir,
    double seekTimePerTrackMs,
    double rpm
) {
    vector<int> left, right;
    for (int req : requests) {
        if (req < initialHead) {
            left.push_back(req);
        } else {
            right.push_back(req);
        }
    }

    sort(left.begin(), left.end());   // Ascending: 0 -> ... -> < head
    sort(right.begin(), right.end()); // Ascending: >= head -> ... -> diskSize-1

    vector<int> sequence;
    sequence.push_back(initialHead);

    if (dir == Direction::UP) {
        // Move UP toward diskSize - 1
        for (int r : right) {
            sequence.push_back(r);
        }
        // Only sweep to boundary and reverse if requests exist on the lower side
        if (!left.empty()) {
            if (sequence.back() != diskSize - 1) {
                sequence.push_back(diskSize - 1);
            }
            for (int i = static_cast<int>(left.size()) - 1; i >= 0; --i) {
                sequence.push_back(left[i]);
            }
        }
    } else {
        // Move DOWN toward 0
        for (int i = static_cast<int>(left.size()) - 1; i >= 0; --i) {
            sequence.push_back(left[i]);
        }
        // Only sweep to 0 and reverse if requests exist on the upper side
        if (!right.empty()) {
            if (sequence.back() != 0) {
                sequence.push_back(0);
            }
            for (int r : right) {
                sequence.push_back(r);
            }
        }
    }

    string label = (dir == Direction::UP) ? "SCAN (UP)" : "SCAN (DOWN)";
    return buildResult(label, sequence, static_cast<int>(requests.size()), 0, seekTimePerTrackMs, rpm);
}

// 4. C-SCAN: Circular SCAN
SimulationResult runCSCAN(
    const vector<int>& requests,
    int initialHead,
    int diskSize,
    Direction dir,
    double seekTimePerTrackMs,
    double rpm
) {
    vector<int> left, right;
    for (int req : requests) {
        if (req < initialHead) {
            left.push_back(req);
        } else {
            right.push_back(req);
        }
    }

    sort(left.begin(), left.end());
    sort(right.begin(), right.end());

    vector<int> sequence;
    sequence.push_back(initialHead);
    int returnJump = 0;

    if (dir == Direction::UP) {
        for (int r : right) {
            sequence.push_back(r);
        }
        if (!left.empty()) {
            if (sequence.back() != diskSize - 1) {
                sequence.push_back(diskSize - 1);
            }
            sequence.push_back(0); // Circular wrap from end back to track 0
            returnJump = diskSize - 1;
            for (int r : left) {
                sequence.push_back(r);
            }
        }
    } else {
        for (int i = static_cast<int>(left.size()) - 1; i >= 0; --i) {
            sequence.push_back(left[i]);
        }
        if (!right.empty()) {
            if (sequence.back() != 0) {
                sequence.push_back(0);
            }
            sequence.push_back(diskSize - 1); // Circular wrap from 0 back to end
            returnJump = diskSize - 1;
            for (int i = static_cast<int>(right.size()) - 1; i >= 0; --i) {
                sequence.push_back(right[i]);
            }
        }
    }

    string label = (dir == Direction::UP) ? "C-SCAN (UP)" : "C-SCAN (DOWN)";
    return buildResult(label, sequence, static_cast<int>(requests.size()), returnJump, seekTimePerTrackMs, rpm);
}

// Extension 1: Print ASCII visualization of head movement across tracks [0, diskSize - 1]
void printASCIIVisualization(const SimulationResult& res, int diskSize) {
    const int width = 60;
    cout << "\n  --- Head Movement Visualization: " << res.algorithmName << " ---\n";
    cout << "  Track 0" << string(width - 13, ' ') << "Track " << (diskSize - 1) << "\n";
    cout << "  |" << string(width - 2, '-') << "|\n";

    for (size_t step = 0; step < res.sequence.size(); ++step) {
        int track = res.sequence[step];
        int pos = (diskSize > 1)
                      ? static_cast<int>(round((static_cast<double>(track) / (diskSize - 1)) * (width - 1)))
                      : 0;
        pos = max(0, min(width - 1, pos));

        string line(width, ' ');
        line[pos] = (step == 0) ? 'H' : '*';

        cout << "  " << line << "  ";
        if (step == 0) {
            cout << "[Start: " << track << "]\n";
        } else {
            int delta = abs(track - res.sequence[step - 1]);
            cout << "[Step " << setw(2) << step << ": " << setw(3) << res.sequence[step - 1]
                 << " -> " << setw(3) << track << " | dist=" << setw(3) << delta << "]\n";
        }
    }
}

// Print detailed result of one algorithm
void printAlgorithmDetails(const SimulationResult& res, int diskSize, bool showVisual) {
    cout << "\n======================================================================\n";
    cout << "Algorithm: " << res.algorithmName << "\n";
    cout << "Service Sequence: ";
    for (size_t i = 0; i < res.sequence.size(); ++i) {
        cout << res.sequence[i];
        if (i + 1 < res.sequence.size()) cout << " -> ";
    }
    cout << "\n";

    cout << fixed << setprecision(2);
    cout << "Total Head Movement : " << res.totalHeadMovement << " cylinders";
    if (res.returnJumpDistance > 0) {
        cout << " (excluding wrap jump: " << (res.totalHeadMovement - res.returnJumpDistance) << " cylinders)";
    }
    cout << "\n";
    cout << "Average Head Move   : " << res.avgHeadMovement << " cylinders/request\n";
    cout << "Total Seek Time     : " << res.totalSeekTimeMs << " ms\n";
    cout << "Average Seek Time   : " << res.avgSeekTimeMs << " ms/request\n";
    cout << "Avg Rotational Lat. : " << res.avgRotationalMs << " ms/request\n";
    cout << "Total Access Time   : " << res.totalAccessTimeMs << " ms (Seek + Rotational)\n";

    if (showVisual) {
        printASCIIVisualization(res, diskSize);
    }
}

// Print side-by-side comparison table across all simulated algorithms
void printComparisonTable(const vector<SimulationResult>& results) {
    cout << "\n================================================================================\n";
    cout << "                        PERFORMANCE COMPARISON SUMMARY                          \n";
    cout << "================================================================================\n";
    cout << left << setw(16) << "Algorithm"
         << right << setw(14) << "Total Move"
         << setw(14) << "Avg Move"
         << setw(16) << "Total Seek(ms)"
         << setw(18) << "Total Access(ms)" << "\n";
    cout << string(78, '-') << "\n";

    const SimulationResult* best = &results[0];
    for (const auto& res : results) {
        if (res.totalHeadMovement < best->totalHeadMovement) {
            best = &res;
        }
        cout << left << setw(16) << res.algorithmName
             << right << setw(14) << res.totalHeadMovement
             << setw(14) << fixed << setprecision(2) << res.avgHeadMovement
             << setw(16) << res.totalSeekTimeMs
             << setw(18) << res.totalAccessTimeMs << "\n";
    }
    cout << string(78, '-') << "\n";
    cout << "Optimal Seek Distance on This Workload: " << best->algorithmName
         << " (" << best->totalHeadMovement << " cylinders)\n";
}

// Export comparison and head sequence to CSV for external charting
void exportResultsToCSV(const vector<SimulationResult>& results, const string& filename) {
    ofstream out(filename);
    if (!out) {
        cout << "  [Warning] Could not open " << filename << " for writing.\n";
        return;
    }
    out << "Algorithm,TotalHeadMovement,AvgHeadMovement,TotalSeekTimeMs,AvgSeekTimeMs,TotalAccessTimeMs,Sequence\n";
    for (const auto& res : results) {
        out << "\"" << res.algorithmName << "\","
            << res.totalHeadMovement << ","
            << fixed << setprecision(4) << res.avgHeadMovement << ","
            << res.totalSeekTimeMs << ","
            << res.avgSeekTimeMs << ","
            << res.totalAccessTimeMs << ",\"";
        for (size_t i = 0; i < res.sequence.size(); ++i) {
            out << res.sequence[i];
            if (i + 1 < res.sequence.size()) out << " ";
        }
        out << "\"\n";
    }
    cout << "  [Saved] Results exported to: " << filename << "\n";
}

// Run all 4 algorithms on a workload
void runFullSimulation(
    const vector<int>& requests,
    int initialHead,
    int diskSize,
    Direction dir,
    double seekTimePerTrackMs,
    double rpm,
    bool showVisual,
    const string& csvPath = ""
) {
    cout << "\n**********************************************************************\n";
    cout << "Disk Parameters:\n";
    cout << "  Disk Size        : 0 to " << (diskSize - 1) << " (" << diskSize << " cylinders)\n";
    cout << "  Initial Head     : " << initialHead << "\n";
    cout << "  Initial Direction: " << (dir == Direction::UP ? "UP (toward " + to_string(diskSize - 1) + ")" : "DOWN (toward 0)") << "\n";
    cout << "  Seek Rate        : " << fixed << setprecision(3) << seekTimePerTrackMs << " ms/cylinder\n";
    cout << "  Disk Speed       : " << setprecision(0) << rpm << " RPM\n";
    cout << "  Request Queue (" << requests.size() << "): ";
    for (size_t i = 0; i < requests.size(); ++i) {
        cout << requests[i] << (i + 1 < requests.size() ? ", " : "\n");
    }
    cout << "**********************************************************************\n";

    vector<SimulationResult> results;
    results.push_back(runFCFS(requests, initialHead, seekTimePerTrackMs, rpm));
    results.push_back(runSSTF(requests, initialHead, seekTimePerTrackMs, rpm));
    results.push_back(runSCAN(requests, initialHead, diskSize, dir, seekTimePerTrackMs, rpm));
    results.push_back(runCSCAN(requests, initialHead, diskSize, dir, seekTimePerTrackMs, rpm));

    for (const auto& res : results) {
        printAlgorithmDetails(res, diskSize, showVisual);
    }
    printComparisonTable(results);

    if (!csvPath.empty()) {
        exportResultsToCSV(results, csvPath);
    }
}

// Extension 2: Real-Time Priority I/O Scheduling Demo
void runPriorityExtensionDemo(double seekTimePerTrackMs, double rpm) {
    cout << "\n======================================================================\n";
    cout << "EXTENSION: REAL-TIME PRIORITY I/O DISK SCHEDULING\n";
    cout << "======================================================================\n";
    cout << "In real-time systems, urgent requests (e.g., audio/video streaming or\n"
         << "critical OS paging) are given HIGH priority and served before NORMAL I/O.\n\n";

    int initialHead = 53;
    vector<DiskRequest> reqs = {
        {98, false}, {183, false}, {37, true}, {122, false},
        {14, false}, {124, true},  {65, false}, {67, false}
    };

    cout << "Initial Head: " << initialHead << "\nRequests: ";
    for (const auto& r : reqs) {
        cout << r.track << (r.highPriority ? "(HIGH) " : "(NORM) ");
    }
    cout << "\n\n";

    vector<int> highTracks, normTracks;
    for (const auto& r : reqs) {
        if (r.highPriority) highTracks.push_back(r.track);
        else normTracks.push_back(r.track);
    }

    // Serve HIGH priority requests first using SSTF, then NORMAL requests using SSTF
    SimulationResult highRes = runSSTF(highTracks, initialHead, seekTimePerTrackMs, rpm);
    int headAfterHigh = highRes.sequence.back();
    SimulationResult normRes = runSSTF(normTracks, headAfterHigh, seekTimePerTrackMs, rpm);

    vector<int> combinedSeq = highRes.sequence;
    for (size_t i = 1; i < normRes.sequence.size(); ++i) {
        combinedSeq.push_back(normRes.sequence[i]);
    }
    SimulationResult prioResult = buildResult(
        "Priority-SSTF", combinedSeq, static_cast<int>(reqs.size()), 0, seekTimePerTrackMs, rpm
    );

    vector<int> plainTracks;
    for (const auto& r : reqs) plainTracks.push_back(r.track);
    SimulationResult stdSSTF = runSSTF(plainTracks, initialHead, seekTimePerTrackMs, rpm);

    printAlgorithmDetails(prioResult, 200, true);
    cout << "\nComparison vs Standard SSTF (without priority):\n";
    cout << "  Standard SSTF Total Movement : " << stdSSTF.totalHeadMovement << " cylinders\n";
    cout << "  Priority-SSTF Total Movement : " << prioResult.totalHeadMovement << " cylinders\n";
    cout << "  Trade-off: Real-time tasks (37, 124) finish immediately with minimal delay,\n"
         << "  at the cost of " << (prioResult.totalHeadMovement - stdSSTF.totalHeadMovement)
         << " extra cylinders of head movement.\n";
}

// Extension 3: HDD vs. SSD Scheduling Comparison Demo
void runSSDComparisonDemo(const vector<int>& requests, int initialHead, double seekTimePerTrackMs, double rpm) {
    cout << "\n======================================================================\n";
    cout << "EXTENSION: HDD vs. SSD (SOLID-STATE DRIVE) SCHEDULING COMPARISON\n";
    cout << "======================================================================\n";
    cout << "Mechanical HDDs suffer from seek time (moving the arm) and rotational\n"
         << "latency (spinning the platter). SSDs use NAND flash memory with NO\n"
         << "moving parts, so seek time = 0 ms and rotational latency = 0 ms!\n\n";

    SimulationResult hddFCFS = runFCFS(requests, initialHead, seekTimePerTrackMs, rpm);
    SimulationResult hddSSTF = runSSTF(requests, initialHead, seekTimePerTrackMs, rpm);

    // Typical NVMe/SATA SSD random 4KB read/write latency ~ 0.08 ms per request
    const double ssdFixedAccessMs = 0.08;
    double ssdTotalMs = requests.size() * ssdFixedAccessMs;

    cout << fixed << setprecision(2);
    cout << left << setw(28) << "Storage Device & Policy"
         << right << setw(16) << "Seek Time(ms)"
         << setw(16) << "Rot. Lat.(ms)"
         << setw(18) << "Total Time(ms)" << "\n";
    cout << string(78, '-') << "\n";
    cout << left << setw(28) << "HDD (FCFS)"
         << right << setw(16) << hddFCFS.totalSeekTimeMs
         << setw(16) << (requests.size() * hddFCFS.avgRotationalMs)
         << setw(18) << hddFCFS.totalAccessTimeMs << "\n";
    cout << left << setw(28) << "HDD (SSTF)"
         << right << setw(16) << hddSSTF.totalSeekTimeMs
         << setw(16) << (requests.size() * hddSSTF.avgRotationalMs)
         << setw(18) << hddSSTF.totalAccessTimeMs << "\n";
    cout << left << setw(28) << "SSD (No-Op / NVMe FIFO)"
         << right << setw(16) << 0.00
         << setw(16) << 0.00
         << setw(18) << ssdTotalMs << "\n";
    cout << string(78, '-') << "\n";
    cout << "Takeaway: On SSDs, ordering requests by track number gives ZERO speed gain.\n"
         << "Modern OS kernels (Linux blk-mq 'none' / Windows StorNVMe) use simple FIFO\n"
         << "and let the SSD controller handle parallelism and wear-leveling.\n";
}

int main(int argc, char* argv[]) {
    // Textbook workload (Silberschatz OS Concepts, Ch. 11)
    const vector<int> textbookRequests = {98, 183, 37, 122, 14, 124, 65, 67};
    const int defaultHead = 53;
    const int defaultDiskSize = 200;
    const double defaultSeekMs = 0.10; // 0.10 ms per cylinder
    const double defaultRPM = 7200.0;  // 7200 RPM -> ~4.17 ms avg rotational latency

    // Support non-interactive CLI mode for automated testing and CSV export
    if (argc > 1 && string(argv[1]) == "--demo") {
        string csvFile = (argc > 2) ? string(argv[2]) : "";
        runFullSimulation(textbookRequests, defaultHead, defaultDiskSize, Direction::UP,
                          defaultSeekMs, defaultRPM, true, csvFile);
        runPriorityExtensionDemo(defaultSeekMs, defaultRPM);
        runSSDComparisonDemo(textbookRequests, defaultHead, defaultSeekMs, defaultRPM);
        return 0;
    }

    srand(static_cast<unsigned int>(time(nullptr)));

    while (true) {
        cout << "\n======================================================================\n";
        cout << "   CET212 Operating System 1 - Disk Scheduling Algorithms Simulator   \n";
        cout << "======================================================================\n";
        cout << "  1. Run Textbook Preset Workload (98, 183, 37, 122, 14, 124, 65, 67)\n";
        cout << "  2. Enter Custom Disk Requests\n";
        cout << "  3. Generate Random Disk Requests\n";
        cout << "  4. Extension: Real-Time Priority I/O Scheduling Demo\n";
        cout << "  5. Extension: HDD vs. SSD Scheduling Comparison\n";
        cout << "  0. Exit\n";
        cout << "----------------------------------------------------------------------\n";

        int choice = readIntInRange("Select an option (0-5): ", 0, 5);
        if (choice == 0) {
            cout << "Exiting simulator. Good luck with your CET212 discussion!\n";
            break;
        }

        if (choice == 1) {
            int dirChoice = readIntInRange("Select SCAN/C-SCAN direction (1 = UP toward 199, 2 = DOWN toward 0): ", 1, 2);
            Direction dir = (dirChoice == 1) ? Direction::UP : Direction::DOWN;
            runFullSimulation(textbookRequests, defaultHead, defaultDiskSize, dir,
                              defaultSeekMs, defaultRPM, true, "simulation_results.csv");
        } else if (choice == 2) {
            int diskSize = readIntInRange("Enter disk size (number of cylinders, e.g., 200): ", 2, 100000);
            int head = readIntInRange("Enter initial head position (0 to " + to_string(diskSize - 1) + "): ", 0, diskSize - 1);
            int n = readIntInRange("Enter number of disk requests (1 to 100): ", 1, 100);

            vector<int> customReqs;
            for (int i = 0; i < n; ++i) {
                int r = readIntInRange("  Request #" + to_string(i + 1) + " (0 to " + to_string(diskSize - 1) + "): ",
                                       0, diskSize - 1);
                customReqs.push_back(r);
            }

            int dirChoice = readIntInRange("Initial direction (1 = UP, 2 = DOWN): ", 1, 2);
            Direction dir = (dirChoice == 1) ? Direction::UP : Direction::DOWN;
            double seekRate = readDoubleMin("Seek time per cylinder in ms (e.g., 0.1): ", 0.001);
            double rpm = readDoubleMin("Disk speed in RPM (e.g., 7200): ", 100.0);

            runFullSimulation(customReqs, head, diskSize, dir, seekRate, rpm, true, "simulation_results.csv");
        } else if (choice == 3) {
            int diskSize = readIntInRange("Enter disk size (e.g., 200): ", 10, 10000);
            int head = readIntInRange("Enter initial head position (0 to " + to_string(diskSize - 1) + "): ", 0, diskSize - 1);
            int n = readIntInRange("How many random requests to generate (1 to 50)? ", 1, 50);

            vector<int> randReqs;
            for (int i = 0; i < n; ++i) {
                randReqs.push_back(rand() % diskSize);
            }

            int dirChoice = readIntInRange("Initial direction (1 = UP, 2 = DOWN): ", 1, 2);
            Direction dir = (dirChoice == 1) ? Direction::UP : Direction::DOWN;
            runFullSimulation(randReqs, head, diskSize, dir, defaultSeekMs, defaultRPM, n <= 20, "simulation_results.csv");
        } else if (choice == 4) {
            runPriorityExtensionDemo(defaultSeekMs, defaultRPM);
        } else if (choice == 5) {
            runSSDComparisonDemo(textbookRequests, defaultHead, defaultSeekMs, defaultRPM);
        }
    }

    return 0;
}
