# CET212 Project Discussion Study Guide (Project #7: Disk Scheduling)

This guide covers everything professors and TAs typically ask in an Operating Systems 1 project discussion (مناقشة المشروع).

---

## 1. Core Concepts to Memorize (The "Why")

### Hard Disk Drive (HDD) Anatomy
- **Platter:** Circular magnetic disk spinning at high speed (e.g., 5400 or 7200 RPM).
- **Track:** One concentric ring on a platter surface.
- **Cylinder:** The set of all tracks at the same radius across all platters (moved together by the actuator arm).
- **Sector:** Smallest addressable storage unit on a track (e.g., 512 B or 4 KB).

### Total Disk Access Time Formula
$$\text{Access Time} = \text{Seek Time} + \text{Rotational Latency} + \text{Transfer Time}$$

1. **Seek Time (Dominant cost):** Time for the mechanical arm to move the read/write head to the target cylinder. **Disk scheduling optimizes this!**
2. **Rotational Latency:** Time for the platter to rotate the target sector under the head.
   $$\text{Avg Rotational Latency} = \frac{1}{2} \times \frac{60{,}000}{\text{RPM}}\text{ ms}$$
   *(At 7200 RPM: $\frac{1}{2} \times \frac{60000}{7200} = 4.17\text{ ms}$ per request.)*
3. **Transfer Time:** Time to read/write bytes once aligned over the sector (very small compared to seek + rotation).

---

## 2. How to Hand-Trace All 4 Algorithms on the Whiteboard

**Standard Practice Example:**  
Queue = `[98, 183, 37, 122, 14, 124, 65, 67]`, Initial Head = `53`, Disk = `0–199`

1. **FCFS (First-Come, First-Served)**
   - **Rule:** Visit requests strictly in the given order.
   - **Trace:** `53 → 98 → 183 → 37 → 122 → 14 → 124 → 65 → 67`
   - **Total Movement:** `45 + 85 + 146 + 85 + 108 + 110 + 59 + 2 = 640` cylinders.
   - **Key Fact:** Fair, zero starvation, worst seek time.

2. **SSTF (Shortest Seek Time First)**
   - **Rule:** At every step, pick the **unvisited** request with minimum `|request - currentHead|`.
   - **Trace:** `53 → 65 (12) → 67 (2) → 37 (30) → 14 (23) → 98 (84) → 122 (24) → 124 (2) → 183 (59)`
   - **Total Movement:** `236` cylinders.
   - **Key Fact:** Best seek time greedily, **causes starvation** if requests keep arriving near the head.

3. **SCAN (Elevator Algorithm)**
   - **Rule:** Move in the given direction (`UP` toward `199` or `DOWN` toward `0`), serve everything on the way, **hit the disk boundary (`199` or `0`)**, then reverse and serve the remaining side.
   - **Trace (UP):** `53 → 65 → 67 → 98 → 122 → 124 → 183 → 199 → 37 → 14` → `(199 - 53) + (199 - 14) = 146 + 185 = 331` cylinders.
   - **Trace (DOWN):** `53 → 37 → 14 → 0 → 65 → 67 → 98 → 122 → 124 → 183` → `(53 - 0) + (183 - 0) = 53 + 183 = 236` cylinders.
   - **Key Fact:** No starvation; requests just behind the head wait almost two sweeps.

4. **C-SCAN (Circular SCAN)**
   - **Rule:** Sweep one direction to the boundary (`199`), jump immediately back to `0` (without servicing during the return), and continue in the same direction.
   - **Trace (UP):** `53 → 65 → 67 → 98 → 122 → 124 → 183 → 199 → 0 → 14 → 37`
   - **Total Movement:** `(199 - 53) + (199 - 0) + (37 - 0) = 146 + 199 + 37 = 382` cylinders *(or `183` if your instructor excludes the return jump)*.
   - **Key Fact:** More **uniform waiting time** than SCAN.

---

## 3. Most Common Discussion Questions & Model Answers

1. **Q: Why does an OS need disk scheduling?**  
   *A:* Disks are mechanical and milliseconds slower than RAM (nanoseconds). Scheduling minimizes head seek distance so I/O latency drops and system throughput improves.

2. **Q: What is starvation, and which algorithm suffers from it?**  
   *A:* Starvation happens when a request waits indefinitely because other requests continuously get priority. **SSTF** suffers from starvation: if requests keep arriving near the current head position, distant requests at track `0` or `199` may wait forever.

3. **Q: What is the difference between SCAN and C-SCAN?**  
   *A:* **SCAN** reverses direction at the disk boundary and services requests on the way back. **C-SCAN** wraps back to track `0` without servicing on the return trip and only services in one direction, giving much more **uniform waiting time** across all cylinders.

4. **Q: What is the difference between SCAN and LOOK (or C-SCAN and C-LOOK)?** *(Classic bonus question!)*  
   *A:* **SCAN / C-SCAN** move all the way to the physical boundary (`0` or `199`) even if there is no request at `0` or `199`. **LOOK / C-LOOK** stop at the last actual request in that direction (`183` instead of `199`) before reversing/wrapping.

5. **Q: Why does `SCAN (UP)` give 331 while `SCAN (DOWN)` gives 236 on the textbook example?**  
   *A:* Initial head is `53`, which is much closer to `0` (`53` away) than to `199` (`146` away). Sweeping to `0` first wastes far less travel beyond the last request (`14 -> 0` is only `14`, vs `183 -> 199` is `16`, plus reversing across the whole disk).

6. **Q: Why is disk scheduling much less important on SSDs?**  
   *A:* SSDs use NAND flash memory with **no moving actuator arm and no spinning platter**. Seek time and rotational latency are `0 ms`, so reading track `199` takes the same time as track `54`. Modern OS kernels (like Linux `none` or Windows `StorNVMe`) use simple FIFO queues and leave parallelism/wear-leveling to the SSD controller.

7. **Q: Walk me through how `runSSTF()` works in your C++ code.**  
   *A:* It uses a `vector<bool> visited(requests.size(), false)` array. In an outer loop running `N` times, an inner loop scans all unvisited requests to find `minDistance = abs(requests[i] - currentHead)`, marks `visited[bestIdx] = true`, updates `currentHead`, and appends it to `sequence`. Time complexity is $O(N^2)$.

8. **Q: Walk me through how `runSCAN()` works in your C++ code.**  
   *A:* It splits requests into `left` (`< initialHead`) and `right` (`>= initialHead`), sorts both vectors ascending ($O(N \log N)$), then depending on `Direction::UP` or `Direction::DOWN`, appends one side, sweeps to the disk boundary (`diskSize - 1` or `0`) if requests exist on the opposite side, and traverses the opposite vector in reverse.

9. **Q: How would you modify your code live if I ask you to convert `SCAN` to `LOOK`?**  
   *A:* Simply remove the two lines in `runSCAN()` that push `diskSize - 1` (for `UP`) or `0` (for `DOWN`) onto `sequence`! Then it reverses right at the farthest request instead of hitting the disk boundary.

10. **Q: Explain your Priority I/O extension. Why did total movement increase from 236 to 382?**  
    *A:* Because high-priority requests (`37` and `124`) are served first via SSTF to guarantee fast real-time response, even though `37 -> 124` crosses over normal requests (`65, 67, 98`) that have to be revisited later. That illustrates the **response time vs. throughput trade-off**.
