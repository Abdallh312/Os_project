# CET212 Operating System 1 – Project #7: Disk Scheduling Algorithms Simulation

**University:** Elsewedy University of Technology – Polytechnic of Egypt  
**Course:** CET212 – Operating System 1 (Fall 2026)  
**Selected Project:** #7 – Disk Scheduling Algorithms Simulation (Area: Storage)

## Project Files
- `disk_scheduler.cpp` — Complete C++17 simulator (FCFS, SSTF, SCAN, C-SCAN + extensions)
- `disk_scheduler.exe` — Precompiled Windows executable (`g++ 16.2.0`)
- `CET212_Project7_Disk_Scheduling_Report.pdf` — Formatted 8-page project report (update your Name, ID, and Instructor in `build_report_pdf.py` and re-run if needed)
- `generate_charts.py` — Runs `disk_scheduler.exe` and generates all figures in `charts/`
- `build_report_pdf.py` — Builds `CET212_Project7_Disk_Scheduling_Report.pdf`
- `simulation_results.csv` — CSV output from the last simulator run
- `STUDY_GUIDE.md` — Complete preparation guide for the project discussion (المناقشة)

## How to Compile & Run
```powershell
g++ -std=c++17 -O2 -Wall -Wextra disk_scheduler.cpp -o disk_scheduler.exe
.\disk_scheduler.exe
```
For automated benchmark output + extensions:
```powershell
.\disk_scheduler.exe --demo simulation_results.csv
```
