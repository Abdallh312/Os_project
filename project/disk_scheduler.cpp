/*
 * CET212 - Operating System 1
 * Project 7: Disk Scheduling Algorithms Simulation (Beginner-Friendly Version)
 *
 * Implements:
 *   - FCFS, SSTF, SCAN, C-SCAN
 *   - Total Head Movement, Seek Time, Rotational Latency, Total Access Time
 *   - Simple ASCII Head Movement Graph
 *   - Extensions: Real-Time Priority I/O & HDD vs. SSD Comparison
 *
 * Compile: g++ -std=c++17 -O2 -Wall -Wextra disk_scheduler.cpp -o disk_scheduler.exe
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Calculate total head movement by summing |current - previous|
int calculateMovement(vector<int> path) {
    int total = 0;
    int n = path.size();
    for (int i = 1; i < n; i++) {
        total = total + abs(path[i] - path[i - 1]);
    }
    return total;
}

// Print a simple horizontal ASCII graph showing head movement
void drawSimpleGraph(vector<int> path, int diskSize) {
    int width = 50;
    int n = path.size();

    cout << "\n--- Head Movement Graph ---\n";
    cout << "0 ------------------------------------------------ " << (diskSize - 1) << "\n";

    for (int i = 0; i < n; i++) {
        int pos = 0;
        if (diskSize > 1) {
            pos = (path[i] * (width - 1)) / (diskSize - 1);
        }

        for (int s = 0; s < pos; s++) {
            cout << " ";
        }

        if (i == 0) {
            cout << "H (" << path[i] << " start)\n";
        } else {
            int stepDist = abs(path[i] - path[i - 1]);
            cout << "* (" << path[i] << ", +" << stepDist << ")\n";
        }
    }
}

// Print all metrics for one algorithm
void printResult(string name, vector<int> path, int numRequests, int diskSize,
                 double seekPerTrack, double rpm, int wrapJump) {
    int totalMove = calculateMovement(path);
    double avgMove = 0.0;
    if (numRequests > 0) {
        avgMove = (1.0 * totalMove) / numRequests;
    }

    double totalSeek = totalMove * seekPerTrack;
    double avgSeek = 0.0;
    if (numRequests > 0) {
        avgSeek = totalSeek / numRequests;
    }

    // Average rotational latency = half of one full disk rotation (in ms)
    double avgRot = 0.0;
    if (rpm > 0) {
        avgRot = 0.5 * (60000.0 / rpm);
    }
    double totalAccess = totalSeek + (numRequests * avgRot);

    cout << "\n==================================================\n";
    cout << "Algorithm: " << name << "\n";
    cout << "Path: ";
    int n = path.size();
    for (int i = 0; i < n; i++) {
        cout << path[i];
        if (i + 1 < n) {
            cout << " -> ";
        }
    }
    cout << "\n";

    cout << "Total Head Movement : " << totalMove << " cylinders";
    if (wrapJump > 0) {
        cout << " (without wrap jump: " << (totalMove - wrapJump) << " cylinders)";
    }
    cout << "\n";
    cout << "Average Head Move   : " << avgMove << " cylinders/request\n";
    cout << "Total Seek Time     : " << totalSeek << " ms\n";
    cout << "Average Seek Time   : " << avgSeek << " ms/request\n";
    cout << "Avg Rotational Lat. : " << avgRot << " ms/request\n";
    cout << "Total Access Time   : " << totalAccess << " ms\n";

    drawSimpleGraph(path, diskSize);
}

// 1. FCFS: serve requests in the exact order they arrive
int runFCFS(vector<int> requests, int head, int diskSize, double seekPerTrack, double rpm) {
    vector<int> path;
    path.push_back(head);

    int n = requests.size();
    for (int i = 0; i < n; i++) {
        path.push_back(requests[i]);
    }

    printResult("FCFS", path, n, diskSize, seekPerTrack, rpm, 0);
    return calculateMovement(path);
}

// Helper for SSTF: builds the shortest-seek-first path from startHead
vector<int> buildSSTFPath(vector<int> requests, int startHead) {
    vector<int> path;
    path.push_back(startHead);

    int n = requests.size();
    vector<bool> visited(n, false);
    int current = startHead;

    for (int step = 0; step < n; step++) {
        int bestIndex = -1;
        int minDist = 0;

        for (int i = 0; i < n; i++) {
            if (visited[i] == false) {
                int dist = abs(requests[i] - current);
                if (bestIndex == -1 || dist < minDist) {
                    minDist = dist;
                    bestIndex = i;
                }
            }
        }

        visited[bestIndex] = true;
        current = requests[bestIndex];
        path.push_back(current);
    }

    return path;
}

// 2. SSTF: always pick the closest unvisited request next
int runSSTF(vector<int> requests, int head, int diskSize, double seekPerTrack, double rpm) {
    vector<int> path = buildSSTFPath(requests, head);
    int n = requests.size();
    printResult("SSTF", path, n, diskSize, seekPerTrack, rpm, 0);
    return calculateMovement(path);
}

// Helper: split requests into left (< head) and right (>= head) and sort both
void splitAndSort(vector<int> requests, int head, vector<int>& left, vector<int>& right) {
    int n = requests.size();
    for (int i = 0; i < n; i++) {
        if (requests[i] < head) {
            left.push_back(requests[i]);
        } else {
            right.push_back(requests[i]);
        }
    }
    sort(left.begin(), left.end());
    sort(right.begin(), right.end());
}

// 3. SCAN (Elevator): go in one direction to the disk end, then reverse
int runSCAN(vector<int> requests, int head, int diskSize, int direction,
            double seekPerTrack, double rpm) {
    vector<int> left;
    vector<int> right;
    int n = requests.size();
    splitAndSort(requests, head, left, right);

    int leftSize = left.size();
    int rightSize = right.size();

    vector<int> path;
    path.push_back(head);

    if (direction == 1) { // UP toward diskSize - 1
        for (int i = 0; i < rightSize; i++) {
            path.push_back(right[i]);
        }
        if (leftSize > 0) {
            if (path.back() != diskSize - 1) {
                path.push_back(diskSize - 1);
            }
            for (int i = leftSize - 1; i >= 0; i--) {
                path.push_back(left[i]);
            }
        }
    } else { // DOWN toward 0
        for (int i = leftSize - 1; i >= 0; i--) {
            path.push_back(left[i]);
        }
        if (rightSize > 0) {
            if (path.back() != 0) {
                path.push_back(0);
            }
            for (int i = 0; i < rightSize; i++) {
                path.push_back(right[i]);
            }
        }
    }

    string name = "SCAN (DOWN)";
    if (direction == 1) {
        name = "SCAN (UP)";
    }

    printResult(name, path, n, diskSize, seekPerTrack, rpm, 0);
    return calculateMovement(path);
}

// 4. C-SCAN (Circular SCAN): sweep to one end, jump back to the other end, and continue
int runCSCAN(vector<int> requests, int head, int diskSize, int direction,
             double seekPerTrack, double rpm) {
    vector<int> left;
    vector<int> right;
    int n = requests.size();
    splitAndSort(requests, head, left, right);

    int leftSize = left.size();
    int rightSize = right.size();

    vector<int> path;
    path.push_back(head);
    int wrapJump = 0;

    if (direction == 1) { // UP toward diskSize - 1, then jump to 0
        for (int i = 0; i < rightSize; i++) {
            path.push_back(right[i]);
        }
        if (leftSize > 0) {
            if (path.back() != diskSize - 1) {
                path.push_back(diskSize - 1);
            }
            path.push_back(0);
            wrapJump = diskSize - 1;
            for (int i = 0; i < leftSize; i++) {
                path.push_back(left[i]);
            }
        }
    } else { // DOWN toward 0, then jump to diskSize - 1
        for (int i = leftSize - 1; i >= 0; i--) {
            path.push_back(left[i]);
        }
        if (rightSize > 0) {
            if (path.back() != 0) {
                path.push_back(0);
            }
            path.push_back(diskSize - 1);
            wrapJump = diskSize - 1;
            for (int i = rightSize - 1; i >= 0; i--) {
                path.push_back(right[i]);
            }
        }
    }

    string name = "C-SCAN (DOWN)";
    if (direction == 1) {
        name = "C-SCAN (UP)";
    }

    printResult(name, path, n, diskSize, seekPerTrack, rpm, wrapJump);
    return calculateMovement(path);
}

// 5. Compare all 4 algorithms side by side
void compareAll(vector<int> requests, int head, int diskSize, int direction,
                double seekPerTrack, double rpm) {
    int fcfsMove = runFCFS(requests, head, diskSize, seekPerTrack, rpm);
    int sstfMove = runSSTF(requests, head, diskSize, seekPerTrack, rpm);
    int scanMove = runSCAN(requests, head, diskSize, direction, seekPerTrack, rpm);
    int cscanMove = runCSCAN(requests, head, diskSize, direction, seekPerTrack, rpm);

    cout << "\n================ COMPARISON SUMMARY ================\n";
    cout << "FCFS   Total Movement : " << fcfsMove << " cylinders\n";
    cout << "SSTF   Total Movement : " << sstfMove << " cylinders\n";
    cout << "SCAN   Total Movement : " << scanMove << " cylinders\n";
    cout << "C-SCAN Total Movement : " << cscanMove << " cylinders\n";

    // Find the best (smallest) movement
    int bestMove = fcfsMove;
    string bestName = "FCFS";

    if (sstfMove < bestMove) {
        bestMove = sstfMove;
        bestName = "SSTF";
    }
    if (scanMove < bestMove) {
        bestMove = scanMove;
        bestName = "SCAN";
    }
    if (cscanMove < bestMove) {
        bestMove = cscanMove;
        bestName = "C-SCAN";
    }

    cout << "Best on this workload : " << bestName << " (" << bestMove << " cylinders)\n";
    cout << "====================================================\n";
}

// Extension 1: Real-Time Priority I/O Scheduling Demo
void runPriorityDemo(double seekPerTrack, double rpm) {
    cout << "\n==================================================\n";
    cout << "EXTENSION: REAL-TIME PRIORITY I/O SCHEDULING\n";
    cout << "==================================================\n";
    cout << "High-priority requests (37, 124) are served first using SSTF,\n";
    cout << "then normal requests (98, 183, 122, 14, 65, 67) are served using SSTF.\n";

    int head = 53;
    vector<int> highReqs = {37, 124};
    vector<int> normalReqs = {98, 183, 122, 14, 65, 67};
    vector<int> allReqs = {98, 183, 37, 122, 14, 124, 65, 67};

    vector<int> highPath = buildSSTFPath(highReqs, head);
    int headAfterHigh = highPath.back();
    vector<int> normalPath = buildSSTFPath(normalReqs, headAfterHigh);

    // Combine both paths into one full path
    vector<int> fullPath = highPath;
    int normalSize = normalPath.size();
    for (int i = 1; i < normalSize; i++) {
        fullPath.push_back(normalPath[i]);
    }

    printResult("Priority-SSTF", fullPath, allReqs.size(), 200, seekPerTrack, rpm, 0);

    int priorityMove = calculateMovement(fullPath);
    int normalSSTFMove = calculateMovement(buildSSTFPath(allReqs, head));

    cout << "\nStandard SSTF Movement : " << normalSSTFMove << " cylinders\n";
    cout << "Priority-SSTF Movement : " << priorityMove << " cylinders\n";
    cout << "Trade-off: Urgent tasks finish fast, but total head movement increases by "
         << (priorityMove - normalSSTFMove) << " cylinders.\n";
}

// Extension 2: HDD vs. SSD Comparison Demo
void runSSDDemo(double seekPerTrack, double rpm) {
    vector<int> requests = {98, 183, 37, 122, 14, 124, 65, 67};
    int head = 53;
    int n = requests.size();

    vector<int> fcfsPath;
    fcfsPath.push_back(head);
    for (int i = 0; i < n; i++) {
        fcfsPath.push_back(requests[i]);
    }
    int fcfsMove = calculateMovement(fcfsPath);
    int sstfMove = calculateMovement(buildSSTFPath(requests, head));

    double avgRot = 0.5 * (60000.0 / rpm);
    double hddFCFSTime = (fcfsMove * seekPerTrack) + (n * avgRot);
    double hddSSTFTime = (sstfMove * seekPerTrack) + (n * avgRot);
    double ssdTime = n * 0.08; // ~0.08 ms per request, zero seek & zero rotation

    cout << "\n==================================================\n";
    cout << "EXTENSION: HDD vs. SSD COMPARISON\n";
    cout << "==================================================\n";
    cout << "HDD (FCFS) Total Time : " << hddFCFSTime << " ms (Seek + Rotation)\n";
    cout << "HDD (SSTF) Total Time : " << hddSSTFTime << " ms (Seek + Rotation)\n";
    cout << "SSD (FIFO) Total Time : " << ssdTime << " ms (No moving parts!)\n";
    cout << "\nNote: SSDs have no arm or spinning disk, so track order does not matter.\n";
}

// Simple helper to safely read an integer
int readInt() {
    int x;
    cin >> x;
    while (cin.fail()) {
        cin.clear();
        string bad;
        cin >> bad;
        cout << "Please enter a valid number: ";
        cin >> x;
    }
    return x;
}

// Simple helper to safely read a positive decimal number
double readPositiveDouble(double defaultVal) {
    double x;
    cin >> x;
    if (cin.fail()) {
        cin.clear();
        string bad;
        cin >> bad;
        return defaultVal;
    }
    if (x <= 0) {
        return defaultVal;
    }
    return x;
}

// Simple function to let the user pick Textbook, Custom, or Random input
void getInputData(vector<int>& requests, int& head, int& diskSize,
                  double& seekPerTrack, double& rpm) {
    cout << "\nChoose input data:\n";
    cout << "  1. Textbook Example (Head = 53, Queue = 98, 183, 37, 122, 14, 124, 65, 67)\n";
    cout << "  2. Enter Your Own Numbers\n";
    cout << "  3. Generate Random Numbers\n";
    cout << "Your choice (1-3): ";

    int dataChoice = readInt();

    if (dataChoice == 2) {
        cout << "Enter disk size (e.g. 200): ";
        diskSize = readInt();
        if (diskSize < 2) diskSize = 200;

        cout << "Enter initial head position (0 to " << (diskSize - 1) << "): ";
        head = readInt();
        if (head < 0 || head >= diskSize) head = 0;

        cout << "How many requests? ";
        int count = readInt();
        if (count < 1) count = 1;

        requests.clear();
        for (int i = 0; i < count; i++) {
            cout << "  Request #" << (i + 1) << " (0 to " << (diskSize - 1) << "): ";
            int req = readInt();
            if (req >= 0 && req < diskSize) {
                requests.push_back(req);
            } else {
                cout << "  Out of range! Replaced with 0.\n";
                requests.push_back(0);
            }
        }

        cout << "Enter seek time per cylinder in ms (e.g. 0.1): ";
        seekPerTrack = readPositiveDouble(0.10);
        cout << "Enter disk speed in RPM (e.g. 7200): ";
        rpm = readPositiveDouble(7200.0);
    } else if (dataChoice == 3) {
        cout << "Enter disk size (e.g. 200): ";
        diskSize = readInt();
        if (diskSize < 2) diskSize = 200;

        cout << "Enter initial head position (0 to " << (diskSize - 1) << "): ";
        head = readInt();
        if (head < 0 || head >= diskSize) head = 0;

        cout << "How many random requests? ";
        int count = readInt();
        if (count < 1) count = 1;

        requests.clear();
        for (int i = 0; i < count; i++) {
            requests.push_back(rand() % diskSize);
        }

        seekPerTrack = 0.10;
        rpm = 7200.0;

        cout << "Generated requests: ";
        int reqCount = requests.size();
        for (int i = 0; i < reqCount; i++) {
            cout << requests[i] << " ";
        }
        cout << "\n";
    } else {
        // Default: Textbook example
        requests = {98, 183, 37, 122, 14, 124, 65, 67};
        head = 53;
        diskSize = 200;
        seekPerTrack = 0.10;
        rpm = 7200.0;
    }
}

int main() {
    srand(time(0));

    while (true) {
        cout << "\n==================================================\n";
        cout << "      CET212 - Disk Scheduling Simulator          \n";
        cout << "==================================================\n";
        cout << "  1. FCFS (First-Come, First-Served)\n";
        cout << "  2. SSTF (Shortest Seek Time First)\n";
        cout << "  3. SCAN (Elevator Algorithm)\n";
        cout << "  4. C-SCAN (Circular SCAN)\n";
        cout << "  5. Compare All 4 Algorithms\n";
        cout << "  6. Priority I/O Scheduling (Extension)\n";
        cout << "  7. HDD vs. SSD Comparison (Extension)\n";
        cout << "  0. Exit\n";
        cout << "--------------------------------------------------\n";
        cout << "Select an option (0-7): ";

        int choice = readInt();

        if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        }

        if (choice >= 1 && choice <= 5) {
            vector<int> requests;
            int head = 53;
            int diskSize = 200;
            double seekPerTrack = 0.10;
            double rpm = 7200.0;

            getInputData(requests, head, diskSize, seekPerTrack, rpm);

            if (choice == 1) {
                runFCFS(requests, head, diskSize, seekPerTrack, rpm);
            } else if (choice == 2) {
                runSSTF(requests, head, diskSize, seekPerTrack, rpm);
            } else if (choice == 3) {
                cout << "Select direction (1 = UP toward " << (diskSize - 1) << ", 2 = DOWN toward 0): ";
                int dir = readInt();
                runSCAN(requests, head, diskSize, dir, seekPerTrack, rpm);
            } else if (choice == 4) {
                cout << "Select direction (1 = UP toward " << (diskSize - 1) << ", 2 = DOWN toward 0): ";
                int dir = readInt();
                runCSCAN(requests, head, diskSize, dir, seekPerTrack, rpm);
            } else if (choice == 5) {
                cout << "Select SCAN/C-SCAN direction (1 = UP toward " << (diskSize - 1) << ", 2 = DOWN toward 0): ";
                int dir = readInt();
                compareAll(requests, head, diskSize, dir, seekPerTrack, rpm);
            }
        } else if (choice == 6) {
            runPriorityDemo(0.10, 7200.0);
        } else if (choice == 7) {
            runSSDDemo(0.10, 7200.0);
        } else {
            cout << "Invalid choice! Please pick a number between 0 and 7.\n";
        }
    }

    return 0;
}
