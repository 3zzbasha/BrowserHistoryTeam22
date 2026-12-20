# SWE210 Browser History Manager — Team 22

A C++ browser history manager built using a **Doubly Linked List** data structure with a **Win32 GUI** and console menu interface, developed for **SWE210**.

## Features

- **Visit Pages:** Add new pages to the browsing history and clear forward history when branching from an earlier page.
- **Navigation:** Move backward and forward through visited pages and inspect the current page.
- **Capacity Management:** Enforce history size limits and remove the oldest entries when capacity is reached.
- **History Traversal & Display:** Traverse and display browsing history entries in order.
- **Persistence & GUI:** Save/load history via file handling alongside a native Windows (Win32) graphical interface.

## Team Members & File Ownership

| Member | Role / Module | Assigned Files |
| :--- | :--- | :--- |
| **Ezz Amir** | Team Lead — Main & Navigation | `main.cpp`, `navigation.cpp` |
| **Mostafa Al-Tagoury** | History List Core | `historylist.cpp` |
| **Omar Ayman** | Visit Functionality | `visit.cpp` |
| **Ibrahim Khaled** | Capacity Management | `capacity.cpp` |
| **Youssef Ramy** | History Traversal | `traversal.cpp` |

## Project Structure

```text
SWE210-Browser-History-Team22/
├── browser histo proj.sln          # Visual Studio Solution file
└── browser histo proj/
    ├── browserhistory.h            # Shared Doubly Linked List & function declarations
    ├── browser histo proj.cpp      # Application entry point
    ├── browserwindow.cpp           # Win32 GUI implementation
    ├── BrowserWindow.rc            # Win32 UI resource script
    ├── BrowserHistory.ico          # Application icon
    ├── historyfile.cpp             # File persistence utilities
    ├── main.cpp                    # Console menu interface (Ezz)
    ├── navigation.cpp              # Back/Forward navigation (Ezz)
    ├── historylist.cpp             # Doubly Linked List management (Mostafa)
    ├── visit.cpp                   # Visiting new pages (Omar)
    ├── capacity.cpp                # History capacity handling (Ibrahim)
    └── traversal.cpp               # History traversal & display (Youssef)
