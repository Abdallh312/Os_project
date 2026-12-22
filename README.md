# CET212 Operating System 1 – Project #7: Disk Scheduling Algorithms Simulation

**University:** Elsewedy University of Technology – Polytechnic of Egypt  
**Course:** CET212 – Operating System 1 (Fall 2026)  
**Selected Project:** #7 – Disk Scheduling Algorithms Simulation (Area: Storage)

## Folder Structure
- `pdf/`
  - `CET212_Project7_Disk_Scheduling_Report.pdf` — Formatted 8-page project report
- `project/`
  - `disk_scheduler.cpp` — Beginner-friendly C++17 simulator (FCFS, SSTF, SCAN, C-SCAN + extensions)
  - `disk_scheduler.exe` — Compiled Windows executable (ignored by Git)
  - `generate_charts.py` — Script that generates figures in `project/charts/`
  - `build_report_pdf.py` — Builds `pdf/CET212_Project7_Disk_Scheduling_Report.pdf`
  - `charts/` — Generated report figures
  - `simulation_results.csv` — Saved simulation CSV output
  - `STUDY_GUIDE.md` — English preparation guide for the project discussion
  - `STUDY_GUIDE_AR.md` — Arabic preparation guide for the project discussion (دليل المناقشة)

## How to Compile & Run
```powershell
cd project
g++ -std=c++17 -O2 -Wall -Wextra disk_scheduler.cpp -o disk_scheduler.exe
.\disk_scheduler.exe
```
