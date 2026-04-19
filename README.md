# Hospital-Management-System

## 📌 Overview

This project demonstrates how object-oriented programming can be used to build a simple data management system using **file handling in C++**.

Instead of relying on databases, the system stores and retrieves data using a `.txt` file, simulating basic data persistence in a lightweight environment.

---

## 🎯 Objective

To design a structured application that can **store, manage, and retrieve records** using OOP principles and file handling.

---

## 🧠 Features

* Add new records
* View existing records
* Search data from file
* Store data persistently using `.txt` file
* Simple and interactive console-based interface

---

## ⚙️ Concepts Used

* Object-Oriented Programming (Classes & Objects)
* Encapsulation
* File Handling (`fstream`)
* Basic Data Structures
* Modular Code Design

---

## 🗂️ File Structure

```id="k2m9fp"
├── main.cpp        # Main source code
├── README.md       # Project documentation
```

---

## 💾 Data Storage

* All records are stored in `data.txt`
* Data is saved in a structured format (e.g., comma-separated or space-separated)
* Ensures persistence even after program termination

---

## ▶️ How to Run

1. Compile the code:

```bash
g++ hospital_managment_system.cpp.cpp -o app
```

2. Run the program:

```bash
./app
```

---


## 🔮 Future Improvements

* Add update and delete operations (full CRUD support)
* Improve data validation and error handling
* Replace `.txt` storage with database (e.g., SQLite)
* Build a graphical user interface (GUI)
* Implement file encryption for secure data storage

---

