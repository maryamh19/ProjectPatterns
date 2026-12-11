# FinTrack – Personal Finance & Expense Tracker

Software Design Patterns Course Project | C++17

## Project overview

FinTrack is a local personal finance application that helps users record income and expenses, understand their spending habits and manage monthly budgets. It uses a web-based dashboard connected to a C++ backend that implements the design patterns studied in the course.

## Features

- Add and delete income and expense transactions in EGP.
- Organize transactions by category, description and month.
- View total income, expenses, net balance and remaining budget.
- Switch between a fixed budget and a budget equal to 80% of monthly income.
- View a spending breakdown chart and monthly budget progress bar.
- Receive automatic budget warnings and exceeded-budget pop-ups.
- Review saved notifications in a separate Notifications tab.
- Save transactions, budget settings and notification history locally.

## Technologies

| Technology | Purpose |
| --- | --- |
| C++17 | Financial calculations, transaction management, design patterns and financial data storage |
| Python 3 | Local HTTP server, communication with the C++ executable and notification history storage |
| HTML, CSS, JavaScript | Web interface, charts, forms and notification display |
| Visual Studio | Build the C++ application |

All three design patterns and the financial business logic are implemented in C++. The web interface does not replace them.

## Requirements

- Windows with Visual Studio and the **Desktop development with C++** workload (the included solution targets the Visual Studio 2022 v143 toolset and Windows SDK).
- Python 3 installed and accessible through `py` or `python`.
- A modern web browser.

No additional Python packages, database server or external API is required.

## How to run

1. Extract the transaction deletion version of FinTrack, then apply the corrected notification history update to the same folder (replace `server.py` and all three files in `web/`).
2. Open `FinTrack.sln` in Visual Studio.
3. Select Debug or Release, x64, and press **Ctrl + Shift + B** to build the project.
4. Double-click `Start_FinTrack.bat` from the project folder.
5. Open **http://127.0.0.1:8765** if the browser does not open automatically.
6. Keep the server window open while using FinTrack. Close it when finished.

If updating an earlier version, stop the server first, back up `fintrack_data.txt` and `fintrack_notifications.json` if present, replace the application files, rebuild and refresh the browser with **Ctrl + F5**.

## Project structure

```text
FinTrack/
├── main.cpp                 # C++ classes, design patterns and console workflow
├── FinTrack.sln             # Visual Studio solution
├── FinTrack.vcxproj         # C++ project configuration
├── server.py                # Local web-to-C++ adapter and notification history
├── Start_FinTrack.bat        # Starts the local server
├── README.md                # Project documentation
├── web/
│   ├── index.html           # Dashboard and notification history layout
│   ├── style.css            # Interface styling
│   └── app.js               # Interface interaction and API requests
├── bin/                     # Generated executable after building
├── fintrack_data.txt        # Created by C++ when data is saved
└── fintrack_notifications.json  # Created when new notifications are saved
```

## Design patterns

### 1. Factory Method — Lecture 6, slides 11–15

Based on the PizzaStore example. The problem is that creating different transaction types directly in the application would couple the transaction-recording workflow to specific classes.

| Class | Role |
| --- | --- |
| `Transaction` | Abstract product |
| `Income`, `Expense` | Concrete products |
| `TransactionStore` | Abstract creator; provides `recordTransaction()` and declares `createTransaction()` |
| `IncomeStore`, `ExpenseStore` | Concrete creators; override `createTransaction()` |

`recordTransaction()` validates the input and delegates object creation to the appropriate subclass. This separates the common workflow from object creation and reduces dependency on concrete product classes.

### 2. Strategy — Lecture 2, slides 23–26 and 29

Based on the Duck/FlyBehavior example. Budget calculation must be able to change without rewriting the finance system.

| Class | Role |
| --- | --- |
| `BudgetBehavior` | Common strategy interface |
| `FixedBudget` | Returns the configured fixed monthly limit |
| `PercentageBudget` | Calculates 80% of monthly income |
| `Budget` | Context; delegates calculation and switches strategies |

`Budget::setBudgetBehavior()` changes the selected algorithm at runtime. `performCalculation()` delegates to the selected strategy. This demonstrates composition, delegation and programming to an interface.

### 3. Observer — Lecture 3, slides 26–28

Based on the WeatherData example. The dashboard and alerts need to react automatically to changes without hardcoding separate display calls inside the financial data class.

| Class | Role |
| --- | --- |
| `Subject` | Interface for registering, removing and notifying observers |
| `Observer` | Interface defining `update()` |
| `DisplayElement` | Interface defining `display()` |
| `FinanceData` | Concrete subject; stores financial state and notifies observers |
| `SummaryDisplay` | Observer that updates the financial summary |
| `BudgetAlert` | Observer that checks monthly spending against the budget and displays the current alert |

When a transaction is added or deleted, or budget settings change, `transactionsChanged()` calls `notifyObservers()`. Every registered observer receives `update()`.

- Below 80% of a positive budget: normal status.
- From 80% through 100%: warning.
- Above the budget: exceeded-budget alert (with a small floating-point tolerance in C++).

A zero budget with positive spending also generates an exceeded-budget alert. The Python server compares the initial and final C++ alert messages after each user action. It stores a new notification only if the resulting warning or exceeded-budget message has changed. JavaScript displays the current status, an eight-second dismissible pop-up for new notifications, and the saved history with a filter by alert type. Refreshing or changing the viewed month alone does not create a notification.

Additional observers can be registered without modifying the original Observer interface or the `notifyObservers()` mechanism.

## Application workflow

```text
User action in browser
        ↓
JavaScript sends request to Python server
        ↓
Python runs compiled C++ executable using menu commands
        ↓
Factory Method creates transactions / Strategy calculates budget
        ↓
FinanceData notifies registered observers
        ↓
C++ saves financial data and returns results
        ↓
Python parses output and saves new notifications
        ↓
Browser updates dashboard, charts, alerts and history
```

## Demonstration scenario

Use a month with no existing transactions.

1. Add an income of 5,000 EGP (Factory Method).
2. Set a fixed monthly budget of 2,000 EGP.
3. Add an expense of 1,000 EGP. Spending is at 50% of the budget; no warning appears.
4. Add another expense of 700 EGP. Spending reaches 85% and a budget warning pop-up appears (Observer).
5. Add another expense of 500 EGP. Spending reaches 2,200 EGP, exceeding the budget by 200 EGP. An exceeded-budget pop-up appears.
6. Open the Notifications tab to review the saved warnings and alerts.
7. Delete the 500 EGP and 700 EGP transactions. The dashboard returns to 1,000 EGP in expenses and the current budget status becomes normal. Previous notifications remain in history.
8. Switch the budget method to 80% of income. The monthly budget becomes 4,000 EGP (Strategy).


## Data and limitations

Financial records are stored in `fintrack_data.txt`; notification history is stored in `fintrack_notifications.json`. Keep both files when updating the project. The default fixed monthly budget is 2,000 EGP. Custom fixed limits are stored by month, while the selected budget strategy is shared across months. Notifications include the budget month, timestamp, alert level and message. The sidebar counter represents the total stored notifications, not an unread count.

The application is a local educational prototype, not a bank-connected service, and has no user accounts or encrypted database. Do not run the console and web versions against the same data file simultaneously. The application should be built and verified on the target Windows computer before the demonstration.


## Troubleshooting

- **Build FinTrack first / rebuild updated main.cpp:** Open the included solution and rebuild using Ctrl + Shift + B. Make sure the updated source is used.
- **Python is not recognized:** Install Python 3 and ensure the launcher or executable is available.
- **Website does not open:** Keep the server running and visit http://127.0.0.1:8765. If the port is already in use, stop the previous FinTrack server.
- **Missing notifications or outdated interface:** Make sure `server.py` and all three `web` files are from the same version, then restart the server and hard-refresh the browser.

## Conclusion

FinTrack demonstrates practical use of Factory Method, Strategy and Observer to solve a real-world expense-tracking problem. The patterns improve maintainability, flexibility and extensibility by separating transaction creation, budget algorithms and automatic updates. The web interface is kept separate from the C++ business logic to support high cohesion and low coupling.
