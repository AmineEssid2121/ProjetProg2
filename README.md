# 🚛 Smart City — Waste Collection Management System

A modular procedural C console application designed to simulate and manage urban waste collection operations in a smart city. Built as part of the Procedural Programming mini-project at **ENIT (École Nationale d'Ingénieurs de Tunis)** (1st Year Telecommunications Engineering, 2026/2027).

## 📋 Features

* **1. Zones & Smart Containers Management (`Choix 1`)**
  * Create and list collection zones with unique IDs and descriptions.
  * Add, update, delete, and display smart containers with capacity bounds validation.
  * Real-time fill-level percentage calculation with ANSI red saturation alerts (`val_occup_cont >= val_notif_cont`).
  * Filter containers by zone and toggle operational status (`Active` / `Out of Order`).

* **2. Waste Collection Trucks Management (`Choix 2`)**
  * Register, modify, and remove collection trucks with strict ID uniqueness and capacity checks.
  * Assign trucks to specific zones and manage availability status (`Available` / `Unavailable`).
  * Display fleet details alongside real-time load percentages.

* **3. Collection & Unloading Operations (`Choix 3`)**
  * **Container Emptying:** Automatically filters active, non-empty containers and matches them with available trucks possessing sufficient remaining capacity (`max_occup_cam - val_occup_cam >= val_occup_cont`).
  * **Automated History Logging:** Generates timestamped collection records (`<time.h>`) upon confirmation.
  * **Truck Unloading:** Resets truck load to zero at the central landfill and restores availability.

## 🗂️ Project Structure

```text
├── main.c                        # Application entry point
├── the_head_of_the_project.h     # Data structures, ANSI color macros, and function prototypes
└── the_functions_of_the_project.c # Core business logic, input validation, and console UI
