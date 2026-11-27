
# ERL-HUB – Emergency Relief Logistics Hub

ERL-HUB is a C++ console-based project developed for the CIC-211 Object-Oriented Programming course. It simulates how emergency supplies and transport vehicles can be managed and assigned during post-earthquake relief operations.

## Features

- Manages relief supplies such as ration kits, medicines, clean water and blankets.
- Registers different types of transport vehicles, including trucks, helicopters, boats and hybrid vehicles.
- Allocates supplies according to volume and emergency requirements.
- Checks vehicle payload and fuel limits.
- Evaluates routes and handles damaged transport corridors.
- Uses a priority queue to manage emergency missions.
- Gives higher priority to medical emergencies.
- Checks for duplicate cargo entries in vehicle manifests.
- Saves incident history and manifest records using binary files.
- Uses classes, inheritance, polymorphism, operator overloading and other OOP concepts.

## Project Structure

```text
ERL-HUB/
├── include/
│   └── relief_hub.hpp
├── src/
│   ├── main.cpp
│   └── relief_hub.cpp
├── ERL_HUB_Project_Report.pdf
├── ERL_HUB_Project_Report.docx
├── REQUIREMENT_MAPPING.md
├── TEST_RESULTS.md
├── README.md
└── Makefile
```

## Requirements

- C++ compiler (G++ recommended)
- C++17 support
- Windows, Linux or macOS

## How to Compile and Run

### Windows (MinGW)

Open the terminal in the project folder and run:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/relief_hub.cpp -o erl_hub.exe
```

Then run:

```bash
.\erl_hub.exe
```

### Linux / macOS

Compile:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/relief_hub.cpp -o erl_hub
```

Run:

```bash
./erl_hub
```

## Using the Program

After running the program, use the menu to explore its features.

Some options to try:

1. Select `1` to view the available supplies.
2. Select `5` to view the registered vehicles.
3. Select `3` to allocate supplies.
4. Select `6` to add missions to the dispatch queue.
5. Select `10` to dispatch the highest-priority pending mission.
6. Select `7` to view the saved incident history.

## Project Files

- `ERL_HUB_Project_Report.pdf` – Project report in PDF format.
- `ERL_HUB_Project_Report.docx` – Editable Word version of the report.
- `REQUIREMENT_MAPPING.md` – Shows where the assignment requirements are implemented.
- `TEST_RESULTS.md` – Contains the recorded build and testing results.
- `Makefile` – Contains build instructions.

## Additional Information

The program creates `incident_history.bin` and `manifest_audit.bin` when records are saved.

This project is a simulation of emergency relief logistics. Some calculations, such as fuel consumption, route speeds and supply volume conversions, use simplified values for demonstration.
