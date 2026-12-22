#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

using namespace std;

// Print the path like: 53 -> 98 -> 183
void printPath(vector<int> path) {
    int n = path.size();
    cout << "Path: ";
    for (int i = 0; i < n; i++) {
        cout << path[i];
        if (i + 1 < n) {
            cout << " -> ";
        }
    }
    cout << "\n";
}

// Calculate total head movement
int getTotalMovement(vector<int> path) {
    int total = 0;
    int n = path.size();
    for (int i = 1; i < n; i++) {
        total = total + abs(path[i] - path[i - 1]);
    }
    return total;
}

// 1. FCFS: First-Come, First-Served
void fcfs(vector<int> req, int head) {
    vector<int> path;
    path.push_back(head);

    int n = req.size();
    for (int i = 0; i < n; i++) {
        path.push_back(req[i]);
    }

    int total = getTotalMovement(path);
    double avg = (1.0 * total) / n;

    cout << "\n--- FCFS ---\n";
    printPath(path);
    cout << "Total Head Movement   : " << total << " cylinders\n";
    cout << "Average Head Movement : " << avg << " cylinders\n";
}

// 2. SSTF: Shortest Seek Time First
void sstf(vector<int> req, int head) {
    vector<int> path;
    path.push_back(head);

    int n = req.size();
    vector<bool> done(n, false);
    int current = head;

    for (int step = 0; step < n; step++) {
        int best = -1;
        int minDist = 0;

        for (int i = 0; i < n; i++) {
            if (done[i] == false) {
                int dist = abs(req[i] - current);
                if (best == -1 || dist < minDist) {
                    minDist = dist;
                    best = i;
                }
            }
        }

        done[best] = true;
        current = req[best];
        path.push_back(current);
    }

    int total = getTotalMovement(path);
    double avg = (1.0 * total) / n;

    cout << "\n--- SSTF ---\n";
    printPath(path);
    cout << "Total Head Movement   : " << total << " cylinders\n";
    cout << "Average Head Movement : " << avg << " cylinders\n";
}

// Helper: split requests into left (< head) and right (>= head) and sort both
void splitAndSort(vector<int> req, int head, vector<int>& left, vector<int>& right) {
    int n = req.size();
    for (int i = 0; i < n; i++) {
        if (req[i] < head) {
            left.push_back(req[i]);
        } else {
            right.push_back(req[i]);
        }
    }
    sort(left.begin(), left.end());
    sort(right.begin(), right.end());
}

// 3. SCAN: Elevator Algorithm
void scan(vector<int> req, int head, int diskSize, int dir) {
    vector<int> left;
    vector<int> right;
    splitAndSort(req, head, left, right);

    int leftSize = left.size();
    int rightSize = right.size();

    vector<int> path;
    path.push_back(head);

    if (dir == 1) { // UP toward diskSize - 1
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

    int n = req.size();
    int total = getTotalMovement(path);
    double avg = (1.0 * total) / n;

    if (dir == 1) {
        cout << "\n--- SCAN (UP) ---\n";
    } else {
        cout << "\n--- SCAN (DOWN) ---\n";
    }
    printPath(path);
    cout << "Total Head Movement   : " << total << " cylinders\n";
    cout << "Average Head Movement : " << avg << " cylinders\n";
}

// 4. C-SCAN: Circular SCAN
void cscan(vector<int> req, int head, int diskSize, int dir) {
    vector<int> left;
    vector<int> right;
    splitAndSort(req, head, left, right);

    int leftSize = left.size();
    int rightSize = right.size();

    vector<int> path;
    path.push_back(head);

    if (dir == 1) { // UP toward diskSize - 1, then jump to 0
        for (int i = 0; i < rightSize; i++) {
            path.push_back(right[i]);
        }
        if (leftSize > 0) {
            if (path.back() != diskSize - 1) {
                path.push_back(diskSize - 1);
            }
            path.push_back(0);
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
            for (int i = rightSize - 1; i >= 0; i--) {
                path.push_back(right[i]);
            }
        }
    }

    int n = req.size();
    int total = getTotalMovement(path);
    double avg = (1.0 * total) / n;

    if (dir == 1) {
        cout << "\n--- C-SCAN (UP) ---\n";
    } else {
        cout << "\n--- C-SCAN (DOWN) ---\n";
    }
    printPath(path);
    cout << "Total Head Movement   : " << total << " cylinders\n";
    cout << "Average Head Movement : " << avg << " cylinders\n";
}

// Read disk size, initial head, and request queue from the user
void readInputs(int& diskSize, int& head, vector<int>& req) {
    int n;

    cout << "Enter disk size (example: 200): ";
    cin >> diskSize;
    if (diskSize < 2) {
        diskSize = 200;
    }

    cout << "Enter initial head position (0 to " << diskSize - 1 << "): ";
    cin >> head;
    if (head < 0 || head >= diskSize) {
        head = 0;
    }

    cout << "How many requests? ";
    cin >> n;
    if (n < 1) {
        n = 1;
    }

    req.clear();
    for (int i = 0; i < n; i++) {
        int x;
        cout << "Request #" << i + 1 << " (0 to " << diskSize - 1 << "): ";
        cin >> x;
        if (x < 0 || x >= diskSize) {
            x = 0;
        }
        req.push_back(x);
    }
}

int main() {
    int diskSize;
    int head;
    vector<int> req;

    readInputs(diskSize, head, req);

    int choice;
    while (true) {
        cout << "\n===== Disk Scheduling Menu =====\n";
        cout << "1. FCFS\n";
        cout << "2. SSTF\n";
        cout << "3. SCAN\n";
        cout << "4. C-SCAN\n";
        cout << "5. Run All 4 Algorithms\n";
        cout << "6. Enter New Numbers\n";
        cout << "0. Exit\n";
        cout << "Choose an option: ";
        cin >> choice;

        if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        } else if (choice == 1) {
            fcfs(req, head);
        } else if (choice == 2) {
            sstf(req, head);
        } else if (choice == 3) {
            int dir;
            cout << "Direction (1 = UP, 2 = DOWN): ";
            cin >> dir;
            scan(req, head, diskSize, dir);
        } else if (choice == 4) {
            int dir;
            cout << "Direction (1 = UP, 2 = DOWN): ";
            cin >> dir;
            cscan(req, head, diskSize, dir);
        } else if (choice == 5) {
            int dir;
            cout << "Direction for SCAN & C-SCAN (1 = UP, 2 = DOWN): ";
            cin >> dir;
            fcfs(req, head);
            sstf(req, head);
            scan(req, head, diskSize, dir);
            cscan(req, head, diskSize, dir);
        } else if (choice == 6) {
            readInputs(diskSize, head, req);
        } else {
            cout << "Invalid choice! Try again.\n";
        }
    }

    return 0;
}
