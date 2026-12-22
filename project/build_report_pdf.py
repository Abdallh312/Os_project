"""
Builds CET212_Project7_Disk_Scheduling_Report.pdf using PyMuPDF (fitz) Story + Vector Cover Page.
"""

import html
import os
import re
import pymupdf

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
CHARTS_DIR = os.path.join(BASE_DIR, "charts")
OUTPUT_PDF = os.path.join(os.path.dirname(BASE_DIR), "pdf", "CET212_Project7_Disk_Scheduling_Report.pdf")
COVER_PDF = os.path.join(BASE_DIR, "_tmp_cover.pdf")
BODY_PDF = os.path.join(BASE_DIR, "_tmp_body.pdf")

TEAL_RGB = (0 / 255, 107 / 255, 143 / 255)      # #006B8F
CORAL_RGB = (224 / 255, 90 / 255, 71 / 255)     # #E05A47
PURPLE_RGB = (91 / 255, 75 / 255, 138 / 255)    # #5B4B8A
SLATE_RGB = (30 / 255, 41 / 255, 59 / 255)      # #1E293B
MUTED_RGB = (100 / 255, 116 / 255, 139 / 255)   # #64748B
LIGHT_BG = (241 / 255, 245 / 255, 249 / 255)    # #F1F5F9
BORDER_RGB = (203 / 255, 213 / 255, 225 / 255)  # #CBD5E1


def build_cover_page():
    doc = pymupdf.open()
    page = doc.new_page(width=595, height=842)  # A4 portrait

    # Top University Banner Bar
    page.draw_rect(pymupdf.Rect(0, 0, 595, 18), color=TEAL_RGB, fill=TEAL_RGB)
    page.draw_rect(pymupdf.Rect(0, 824, 595, 842), color=TEAL_RGB, fill=TEAL_RGB)

    # Geometric emblem inspired by Elsewedy University brand palette
    page.draw_rect(pymupdf.Rect(245, 72, 272, 98), color=CORAL_RGB, fill=CORAL_RGB)
    page.draw_rect(pymupdf.Rect(280, 72, 307, 98), color=PURPLE_RGB, fill=PURPLE_RGB)
    page.draw_rect(pymupdf.Rect(262, 105, 290, 131), color=TEAL_RGB, fill=TEAL_RGB)

    # University Titles
    page.insert_textbox(
        pymupdf.Rect(45, 148, 550, 210),
        "ELSEWEDY UNIVERSITY OF TECHNOLOGY\nPOLYTECHNIC OF EGYPT\nDepartment of Computer Science Technology",
        fontsize=13,
        fontname="helv",
        color=SLATE_RGB,
        align=pymupdf.TEXT_ALIGN_CENTER,
    )

    # Horizontal divider lines (matching official template)
    page.draw_line(pymupdf.Point(55, 232), pymupdf.Point(540, 232), color=TEAL_RGB, width=2.0)
    page.insert_textbox(
        pymupdf.Rect(55, 244, 540, 282),
        "CET212 - OPERATING SYSTEM 1",
        fontsize=20,
        fontname="hebo",
        color=TEAL_RGB,
        align=pymupdf.TEXT_ALIGN_CENTER,
    )
    page.draw_line(pymupdf.Point(55, 284), pymupdf.Point(540, 284), color=TEAL_RGB, width=2.0)

    page.insert_textbox(
        pymupdf.Rect(55, 298, 540, 326),
        "FALL 2026  -  PROJECT REPORT",
        fontsize=12.5,
        fontname="hebo",
        color=SLATE_RGB,
        align=pymupdf.TEXT_ALIGN_CENTER,
    )

    # Project Title Card
    card_rect = pymupdf.Rect(60, 360, 535, 488)
    page.draw_rect(card_rect, color=BORDER_RGB, fill=LIGHT_BG, width=1.0)
    page.draw_rect(pymupdf.Rect(60, 360, 67, 488), color=TEAL_RGB, fill=TEAL_RGB)

    page.insert_textbox(
        pymupdf.Rect(85, 375, 520, 405),
        "PROJECT #7  |  AREA: STORAGE",
        fontsize=10.5,
        fontname="hebo",
        color=TEAL_RGB,
        align=pymupdf.TEXT_ALIGN_LEFT,
    )
    page.insert_textbox(
        pymupdf.Rect(85, 402, 520, 475),
        "Disk Scheduling Algorithms Simulation\n(FCFS, SSTF, SCAN & C-SCAN with Priority I/O & SSD Extensions)",
        fontsize=16,
        fontname="hebo",
        color=SLATE_RGB,
        align=pymupdf.TEXT_ALIGN_LEFT,
    )

    # Submission Info Table Box
    info_rect = pymupdf.Rect(85, 535, 510, 725)
    page.draw_rect(info_rect, color=BORDER_RGB, fill=(1, 1, 1), width=1.0)

    rows = [
        ("Student Name:", "[Enter Your Name Here]"),
        ("Student ID:", "[Enter Your University ID]"),
        ("Course Code:", "CET212 - Operating System 1"),
        ("Instructor / TA:", "[Enter Instructor / TA Name]"),
        ("Implementation:", "C++17 Simulator & Python Charts"),
        ("Semester:", "Fall 2026"),
    ]
    y = 552
    for label, val in rows:
        page.insert_text(pymupdf.Point(108, y), label, fontsize=11, fontname="hebo", color=TEAL_RGB)
        page.insert_text(pymupdf.Point(235, y), val, fontsize=11, fontname="helv", color=SLATE_RGB)
        if y < 700:
            page.draw_line(pymupdf.Point(105, y + 10), pymupdf.Point(490, y + 10), color=(0.9, 0.92, 0.94), width=0.7)
        y += 29

    page.insert_textbox(
        pymupdf.Rect(55, 770, 540, 800),
        "Prepared for Project Evaluation & Technical Discussion",
        fontsize=9.5,
        fontname="helv",
        color=MUTED_RGB,
        align=pymupdf.TEXT_ALIGN_CENTER,
    )

    doc.save(COVER_PDF)
    doc.close()


def extract_cpp_snippet():
    cpp_path = os.path.join(BASE_DIR, "disk_scheduler.cpp")
    with open(cpp_path, encoding="utf-8") as f:
        src = f.read()

    # Extract core algorithm functions for clean appendix listing
    m = re.search(
        r"(// 1\. FCFS: First-Come, First-Served.*?)(?=// Extension 1:)",
        src,
        re.DOTALL,
    )
    if m:
        return m.group(1).strip()
    return "// See disk_scheduler.cpp for full implementation."


def build_body_pdf():
    cpp_snippet = html.escape(extract_cpp_snippet())

    css = """
    body {
        font-family: Helvetica, Arial, sans-serif;
        font-size: 9.5pt;
        line-height: 1.40;
        color: #1E293B;
    }
    h1 {
        font-size: 13.5pt;
        color: #006B8F;
        border-bottom: 1.5px solid #006B8F;
        padding-bottom: 3px;
        margin-top: 12px;
        margin-bottom: 7px;
        page-break-after: avoid;
    }
    h2 {
        font-size: 10.8pt;
        color: #0F172A;
        margin-top: 10px;
        margin-bottom: 4px;
        page-break-after: avoid;
    }
    p {
        margin-top: 0;
        margin-bottom: 6px;
        text-align: justify;
    }
    ul, ol {
        margin-top: 3px;
        margin-bottom: 7px;
        padding-left: 18px;
    }
    li {
        margin-bottom: 2.5px;
    }
    table {
        width: 100%;
        border-collapse: collapse;
        margin-top: 5px;
        margin-bottom: 8px;
        font-size: 8.5pt;
        page-break-inside: avoid;
    }
    th {
        background-color: #006B8F;
        color: #FFFFFF;
        font-weight: bold;
        text-align: left;
        padding: 5px 6px;
        border: 1px solid #005875;
    }
    td {
        padding: 4.5px 6px;
        border: 1px solid #CBD5E1;
        vertical-align: top;
    }
    tr {
        page-break-inside: avoid;
    }
    .keep {
        page-break-inside: avoid;
    }
    tr:nth-child(even) td {
        background-color: #F8FAFC;
    }
    .callout {
        background-color: #F0F9FF;
        border-left: 4px solid #006B8F;
        padding: 8px 10px;
        margin: 8px 0 10px 0;
        font-size: 9.2pt;
    }
    .figbox {
        text-align: center;
        margin: 5px 0 7px 0;
        page-break-inside: avoid;
    }
    .figcap {
        font-size: 8.4pt;
        color: #475569;
        font-style: italic;
        margin-top: 4px;
    }
    code, pre {
        font-family: Courier, monospace;
        font-size: 7.4pt;
    }
    pre {
        background-color: #F8FAFC;
        border: 1px solid #CBD5E1;
        padding: 5px 8px;
        line-height: 1.24;
        white-space: pre-wrap;
    }
    .num {
        text-align: right;
    }
    .best {
        font-weight: bold;
        color: #1B8A6B;
    }
    """

    html_content = f"""
    <html>
    <body>
      <h1>1. Project Overview &amp; Objectives</h1>
      <p>
        In an operating system, secondary storage (Hard Disk Drives) is orders of magnitude slower than main memory (RAM)
        and the CPU. When multiple processes issue concurrent disk I/O requests, the operating system maintains a disk request
        queue and decides the order in which requests are serviced. Choosing an effective ordering directly minimizes mechanical
        head movement, lowers I/O wait times, and increases overall system throughput.
      </p>
      <p>
        This project implements <b>Project #7: Disk Scheduling Algorithms Simulation</b> for <i>CET212 - Operating System 1</i>
        using modular <b>C++17</b>. The simulator fulfills all required project steps and all three suggested extensions:
      </p>
      <ul>
        <li><b>Core Simulation Engine:</b> Models disk tracks/cylinders (<code>0</code> to <code>diskSize - 1</code>), initial read/write head position, movement direction (<code>UP</code> or <code>DOWN</code>), seek rate (ms/cylinder), and spindle speed (RPM).</li>
        <li><b>Four Classic Algorithms:</b> Implements <b>FCFS</b>, <b>SSTF</b>, <b>SCAN</b> (Elevator), and <b>C-SCAN</b> (Circular SCAN).</li>
        <li><b>Performance Metrics:</b> Computes exact service sequence, total head movement (cylinders), average cylinders per request, total/average seek time (ms), average rotational latency, and total access time.</li>
        <li><b>Implemented Extensions:</b> (1) Console ASCII head-movement visualizer &amp; CSV export, (2) Real-Time Priority I/O scheduling (<code>Priority-SSTF</code>), and (3) Mechanical HDD vs. Solid-State Drive (SSD) latency comparison.</li>
      </ul>

      <h1>2. Theoretical Background</h1>
      <p>
        A conventional Hard Disk Drive (HDD) stores data on rotating magnetic <b>platters</b> divided into concentric circular
        <b>tracks</b>. Vertically aligned tracks across all platters form a <b>cylinder</b>, and each track is subdivided into
        fixed-size <b>sectors</b>. Servicing a disk request requires three latency components:
      </p>
      <div class="callout">
        <b>Total Disk Access Time = Seek Time + Rotational Latency + Transfer Time</b><br/>
        &bull; <b>Seek Time:</b> Time required for the actuator arm to move the read/write head to the target cylinder (dominant mechanical cost).<br/>
        &bull; <b>Rotational Latency:</b> Time for the desired sector to rotate under the head. Average rotational latency = &frac12; &times; (60,000 / RPM) ms (at 7200 RPM &approx; <b>4.17 ms</b> per request).<br/>
        &bull; <b>Transfer Time:</b> Time to transfer bytes once the head is positioned over the sector (typically negligible compared to seek + rotation).
      </div>
      <p>
        Because rotational latency cannot easily be altered without hardware changes (faster RPM) and transfer time depends on bus
        bandwidth, OS disk scheduling focuses on minimizing <b>Seek Time</b> by ordering queued cylinder requests intelligently.
      </p>

      <h1>3. Disk Scheduling Algorithms</h1>
      <table>
        <tr>
          <th style="width:14%;">Algorithm</th>
          <th style="width:32%;">Scheduling Policy</th>
          <th style="width:14%;">Time Complexity</th>
          <th style="width:15%;">Starvation Risk</th>
          <th style="width:25%;">Key Trade-offs</th>
        </tr>
        <tr>
          <td><b>FCFS</b><br/>First-Come, First-Served</td>
          <td>Services requests strictly in arrival order from the queue.</td>
          <td>O(N)</td>
          <td><b>None</b> (Fair)</td>
          <td>Simple and starvation-free, but causes excessive back-and-forth head swings ("zig-zagging").</td>
        </tr>
        <tr>
          <td><b>SSTF</b><br/>Shortest Seek Time First</td>
          <td>Greedily picks the pending request closest to the current head position.</td>
          <td>O(N&sup2;)</td>
          <td><b>High</b></td>
          <td>Minimizes total seek distance on small/clustered queues, but distant outer/inner requests may starve.</td>
        </tr>
        <tr>
          <td><b>SCAN</b><br/>Elevator Algorithm</td>
          <td>Sweeps continuously in one direction to the disk boundary, servicing requests along the path, then reverses.</td>
          <td>O(N log N)</td>
          <td><b>None</b></td>
          <td>Eliminates starvation and bounds wait time; requests just behind the head wait nearly a full double sweep.</td>
        </tr>
        <tr>
          <td><b>C-SCAN</b><br/>Circular SCAN</td>
          <td>Sweeps in one direction to the end, wraps back to track 0 without servicing on return, then repeats.</td>
          <td>O(N log N)</td>
          <td><b>None</b></td>
          <td>Provides much more uniform wait times across all cylinders than SCAN, at the cost of a return jump.</td>
        </tr>
      </table>

      <h1>4. System Design &amp; Architecture</h1>
      <p>
        The simulator is written in standard C++17 (<code>disk_scheduler.cpp</code>) with zero external library dependencies so it compiles
        cleanly on Windows, Linux, and macOS using <code>g++</code>. Key architectural components include:
      </p>
      <ul>
        <li><b>Data Structures:</b> <code>SimulationResult</code> captures the full traversal sequence, cylinder movement count, return-wrap distance (for C-SCAN), and timing metrics. <code>DiskRequest</code> pairs a track index with a <code>highPriority</code> flag for real-time I/O testing.</li>
        <li><b>Input Validation &amp; Modes:</b> Interactive menu supporting (1) Textbook Preset, (2) Custom User Input with range validation, (3) Random Workload Generator, (4) Priority I/O Extension, and (5) HDD vs. SSD Extension, plus a non-interactive <code>--demo</code> CLI flag for automated CSV export.</li>
        <li><b>Boundary Handling in SCAN / C-SCAN:</b> Both <code>Direction::UP</code> (toward <code>diskSize - 1</code>) and <code>Direction::DOWN</code> (toward <code>0</code>) are supported. The head sweeps to the boundary only when requests exist on the opposite side, avoiding redundant travel when all requests lie ahead.</li>
      </ul>

      <h1>5. Experimental Results &amp; Comparative Analysis</h1>
      <h2>5.1 Experiment 1: Standard Textbook Benchmark</h2>
      <p>
        We evaluate all four core algorithms on the classic benchmark workload from Silberschatz's <i>Operating System Concepts</i>:
        <b>Queue = [98, 183, 37, 122, 14, 124, 65, 67]</b>, <b>Initial Head = 53</b>, <b>Disk Cylinders = 0–199</b>,
        <b>Seek Rate = 0.10 ms/cylinder</b>, and <b>Spindle Speed = 7200 RPM</b> (avg rotational latency = 4.17 ms/request).
      </p>
      <table>
        <tr>
          <th>Algorithm</th>
          <th>Service Sequence</th>
          <th class="num">Total Move</th>
          <th class="num">Avg Move</th>
          <th class="num">Total Seek (ms)</th>
          <th class="num">Total Access (ms)</th>
        </tr>
        <tr>
          <td><b>FCFS</b></td>
          <td>53 &rarr; 98 &rarr; 183 &rarr; 37 &rarr; 122 &rarr; 14 &rarr; 124 &rarr; 65 &rarr; 67</td>
          <td class="num">640</td>
          <td class="num">80.00</td>
          <td class="num">64.00</td>
          <td class="num">97.33</td>
        </tr>
        <tr>
          <td><b>SSTF</b></td>
          <td>53 &rarr; 65 &rarr; 67 &rarr; 37 &rarr; 14 &rarr; 98 &rarr; 122 &rarr; 124 &rarr; 183</td>
          <td class="num best">236</td>
          <td class="num best">29.50</td>
          <td class="num best">23.60</td>
          <td class="num best">56.93</td>
        </tr>
        <tr>
          <td><b>SCAN (UP)</b></td>
          <td>53 &rarr; 65 &rarr; 67 &rarr; 98 &rarr; 122 &rarr; 124 &rarr; 183 &rarr; 199 &rarr; 37 &rarr; 14</td>
          <td class="num">331</td>
          <td class="num">41.38</td>
          <td class="num">33.10</td>
          <td class="num">66.43</td>
        </tr>
        <tr>
          <td><b>SCAN (DOWN)</b></td>
          <td>53 &rarr; 37 &rarr; 14 &rarr; 0 &rarr; 65 &rarr; 67 &rarr; 98 &rarr; 122 &rarr; 124 &rarr; 183</td>
          <td class="num best">236</td>
          <td class="num best">29.50</td>
          <td class="num best">23.60</td>
          <td class="num best">56.93</td>
        </tr>
        <tr>
          <td><b>C-SCAN (UP)</b></td>
          <td>53 &rarr; 65 &rarr; 67 &rarr; 98 &rarr; 122 &rarr; 124 &rarr; 183 &rarr; 199 &rarr; 0 &rarr; 14 &rarr; 37</td>
          <td class="num">382*</td>
          <td class="num">47.75</td>
          <td class="num">38.20</td>
          <td class="num">71.53</td>
        </tr>
        <tr>
          <td><b>C-SCAN (DOWN)</b></td>
          <td>53 &rarr; 37 &rarr; 14 &rarr; 0 &rarr; 199 &rarr; 183 &rarr; 124 &rarr; 122 &rarr; 98 &rarr; 67 &rarr; 65</td>
          <td class="num">386*</td>
          <td class="num">48.25</td>
          <td class="num">38.60</td>
          <td class="num">71.93</td>
        </tr>
      </table>
      <p style="font-size: 8.3pt; color: #475569;">
        *Note: C-SCAN total includes the 199-cylinder circular return jump (199 &rarr; 0 or 0 &rarr; 199). Excluding the return sweep,
        active servicing movement is 183 cylinders (UP) and 187 cylinders (DOWN). Notice how initial direction strongly impacts
        SCAN: moving DOWN yields 236 cylinders (matching SSTF) because 53 is closer to 0 than to 199.
      </p>

      <div class="figbox">
        <img src="fig1_head_movement_trajectories.png" style="width: 96%;"/>
        <div class="figcap">Figure 1: Head movement trajectories generated from the C++ simulator outputs on the textbook workload.</div>
      </div>

      <div class="figbox">
        <img src="fig2_algorithm_comparison.png" style="width: 96%;"/>
        <div class="figcap">Figure 2: (Left) Total cylinder movement across policies including Priority-SSTF. (Right) Total access time on HDD vs. SSD.</div>
      </div>

      <h2>5.2 Experiment 2: Queue Scalability (N = 10 to 80 Requests)</h2>
      <p>
        To measure behavior under heavy I/O load, random queues of size <code>N = 10, 20, 40, 80</code> (tracks 0–199, seed 2026,
        head 100, direction UP) were evaluated directly through the compiled C++ simulator:
      </p>
      <table>
        <tr>
          <th>Queue Size (N)</th>
          <th class="num">FCFS (Cylinders)</th>
          <th class="num">SSTF (Cylinders)</th>
          <th class="num">SCAN UP (Cylinders)</th>
          <th class="num">C-SCAN UP (Cylinders)</th>
        </tr>
        <tr>
          <td><b>N = 10</b></td>
          <td class="num">494</td>
          <td class="num best">213</td>
          <td class="num">272</td>
          <td class="num">379</td>
        </tr>
        <tr>
          <td><b>N = 20</b></td>
          <td class="num">1,050</td>
          <td class="num best">296</td>
          <td class="num">298</td>
          <td class="num">371</td>
        </tr>
        <tr>
          <td><b>N = 40</b></td>
          <td class="num">2,335</td>
          <td class="num best">282</td>
          <td class="num">292</td>
          <td class="num">394</td>
        </tr>
        <tr>
          <td><b>N = 80</b></td>
          <td class="num">4,402</td>
          <td class="num best">290</td>
          <td class="num">296</td>
          <td class="num">390</td>
        </tr>
      </table>
      <p>
        <b>Key Observation:</b> Under FCFS, head movement grows linearly with queue size (494 &rarr; 4,402 cylinders, ~67 cylinders per
        request). By contrast, SSTF, SCAN, and C-SCAN remain bounded below ~395 cylinders regardless of queue size because denser
        requests fall along the same sweep path. At N = 80, SCAN (296) approaches SSTF (290) while guaranteeing zero starvation.
      </p>

      <div class="figbox">
        <img src="fig3_workload_scaling.png" style="width: 82%;"/>
        <div class="figcap">Figure 3: Scalability across queue sizes N = 10 to 80. FCFS degrades linearly while SSTF, SCAN, and C-SCAN stay bounded.</div>
      </div>

      <div class="keep">
        <h1>6. Implemented Extensions</h1>
        <h2>6.1 Real-Time Priority I/O Scheduling (Priority-SSTF)</h2>
        <p>
          In multimedia or real-time systems, critical requests (such as urgent paging or live audio streams) must preempt normal background
          I/O. Our simulator marks tracks <code>37</code> and <code>124</code> as <b>HIGH</b> priority within the standard workload.
          <code>Priority-SSTF</code> services all high-priority tracks first (<code>53 &rarr; 37 &rarr; 124</code>), then services remaining
          normal requests via SSTF (<code>122 &rarr; 98 &rarr; 67 &rarr; 65 &rarr; 14 &rarr; 183</code>). This guarantees immediate service
          for urgent tasks while increasing total seek distance from <code>236</code> to <code>382</code> cylinders (+146 cylinders), clearly
          illustrating the classic latency-vs-throughput OS trade-off.
        </p>
      </div>

      <h2>6.2 Solid-State Drive (SSD) vs. Mechanical HDD Comparison</h2>
      <p>
        Unlike HDDs, Solid-State Drives store data in NAND flash memory cells with <b>no moving read/write arm and no spinning platter</b>.
        Consequently, both seek time and rotational latency drop to <code>0.00 ms</code>. Modeling a typical random 4 KB flash latency of
        <code>0.08 ms</code> per request, all 8 benchmark requests finish in <b>0.64 ms</b> on an SSD—roughly <b>89&times; faster</b> than
        even the optimal HDD SSTF schedule (<b>56.93 ms</b>). Because cylinder adjacency provides zero mechanical benefit on flash storage,
        modern OS kernels (e.g., Linux <code>blk-mq</code> <i>none</i> scheduler and Windows <code>StorNVMe</code>) bypass seek sorting and
        use lightweight FIFO queues while the SSD controller manages parallelism and wear-leveling.
      </p>

      <h2>6.3 Console ASCII Head Visualization &amp; CSV Export</h2>
      <p>
        For quick interactive verification during terminal execution, the simulator plots each step along a 60-character track ruler
        (<code>0</code> to <code>diskSize - 1</code>) and exports metrics and step sequences to <code>simulation_results.csv</code>:
      </p>
      <pre>  Track 0                                               Track 199
  |----------------------------------------------------------|
                  H                                             [Start: 53]
                     *                                          [Step  1:  53 -&gt;  65 | dist= 12]
                      *                                         [Step  2:  65 -&gt;  67 | dist=  2]
             *                                                  [Step  3:  67 -&gt;  37 | dist= 30]</pre>

      <h1>7. Conclusion</h1>
      <p>
        This project demonstrates how OS disk scheduling directly governs mechanical I/O performance. Across our experiments, <b>FCFS</b>
        is fair yet inefficient under load (640 cylinders at N=8; 4,402 at N=80), <b>SSTF</b> achieves the shortest seek path (236 cylinders)
        at the risk of starvation, and <b>SCAN / C-SCAN</b> provide balanced, starvation-free bounded sweeps (~236–382 cylinders) suited for
        production HDDs. Extending the simulator to priority I/O and SSDs further highlights how hardware evolution shifts OS kernel
        scheduling from seek minimization toward low-overhead queuing.
      </p>

      <h1 style="page-break-before: always;">Appendix: Build Instructions &amp; Core C++ Code</h1>
      <p><b>Compile &amp; Run (Windows / Linux / macOS):</b></p>
      <pre>g++ -std=c++17 -O2 -Wall -Wextra disk_scheduler.cpp -o disk_scheduler.exe
.\\disk_scheduler.exe          # Interactive menu
.\\disk_scheduler.exe --demo   # Automated benchmark + CSV export</pre>
      <p><b>Core Scheduling Functions (from <code>disk_scheduler.cpp</code>):</b></p>
      <pre>{cpp_snippet}</pre>
    </body>
    </html>
    """

    def rectfn(rect_num, filled):
        mediabox = pymupdf.Rect(0, 0, 595, 842)
        where = pymupdf.Rect(46, 54, 549, 796)
        return mediabox, where, pymupdf.Identity

    archive = pymupdf.Archive(CHARTS_DIR)
    story = pymupdf.Story(html=html_content, user_css=css, archive=archive)
    writer = pymupdf.DocumentWriter(BODY_PDF)
    story.write(writer, rectfn)
    writer.close()


def merge_and_add_headers():
    cover = pymupdf.open(COVER_PDF)
    body = pymupdf.open(BODY_PDF)

    final_doc = pymupdf.open()
    final_doc.insert_pdf(cover)
    final_doc.insert_pdf(body)

    total_pages = len(final_doc)
    for i in range(1, total_pages):  # Skip cover page (index 0)
        page = final_doc[i]
        # Top header
        page.insert_text(
            pymupdf.Point(46, 34),
            "Elsewedy University of Technology  |  CET212 - Operating System 1",
            fontsize=8.3,
            fontname="helv",
            color=MUTED_RGB,
        )
        page.insert_text(
            pymupdf.Point(392, 34),
            "Project 7: Disk Scheduling Simulation",
            fontsize=8.3,
            fontname="hebo",
            color=TEAL_RGB,
        )
        page.draw_line(pymupdf.Point(46, 40), pymupdf.Point(549, 40), color=BORDER_RGB, width=0.8)

        # Bottom footer
        page.draw_line(pymupdf.Point(46, 806), pymupdf.Point(549, 806), color=BORDER_RGB, width=0.8)
        page.insert_text(
            pymupdf.Point(46, 820),
            "Department of Computer Science Technology  |  Fall 2026",
            fontsize=8.3,
            fontname="helv",
            color=MUTED_RGB,
        )
        page.insert_text(
            pymupdf.Point(494, 820),
            f"Page {i + 1} of {total_pages}",
            fontsize=8.3,
            fontname="helv",
            color=MUTED_RGB,
        )

    final_doc.save(OUTPUT_PDF, garbage=4, deflate=True)
    final_doc.close()
    cover.close()
    body.close()

    # Clean up temporary intermediate PDFs
    for tmp in (COVER_PDF, BODY_PDF):
        if os.path.exists(tmp):
            os.remove(tmp)

    print(f"Generated {OUTPUT_PDF} ({total_pages} pages)")


if __name__ == "__main__":
    build_cover_page()
    build_body_pdf()
    merge_and_add_headers()
