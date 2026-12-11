#include <iostream>
#include <string>
#include <vector>
#include <list>
#include <map>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
using namespace std;

// FACTORY METHOD - Lecture 6, slides 11-15.
// Product and concrete products (like Pizza and its subclasses).
class Transaction {
protected:
    double amount;
    string category, description, month;
public:
    Transaction(double a, string c, string d, string m)
        : amount(a), category(c), description(d), month(m) {
    }
    virtual string getType() const = 0;
    virtual double getIncome() const = 0;
    virtual double getExpense() const = 0;
    double getAmount() const { return amount; }
    string getCategory() const { return category; }
    string getDescription() const { return description; }
    string getMonth() const { return month; }
    virtual ~Transaction() = default;
};
class Income : public Transaction {
public:
    using Transaction::Transaction;
    string getType() const override { return "Income"; }
    double getIncome() const override { return amount; }
    double getExpense() const override { return 0; }
};
class Expense : public Transaction {
public:
    using Transaction::Transaction;
    string getType() const override { return "Expense"; }
    double getIncome() const override { return 0; }
    double getExpense() const override { return amount; }
};
// Abstract creator (like PizzaStore).
class TransactionStore {
protected:
    virtual Transaction* createTransaction(double a, string c, string d, string m) = 0;
public:
    Transaction* recordTransaction(double a, string c, string d, string m) {
        if (!isfinite(a) || a <= 0 || c.empty()) return nullptr;
        return createTransaction(a, c, d, m); // delegated to subclass
    }
    virtual ~TransactionStore() = default;
};
class IncomeStore : public TransactionStore {
protected:
    Transaction* createTransaction(double a, string c, string d, string m) override {
        return new Income(a, c, d, m);
    }
};
class ExpenseStore : public TransactionStore {
protected:
    Transaction* createTransaction(double a, string c, string d, string m) override {
        return new Expense(a, c, d, m);
    }
};

// STRATEGY - Lecture 2, slides 23-26, 29 (Duck/FlyBehavior).
class BudgetBehavior {
public:
    virtual double calculate(double income, double fixedLimit) const = 0;
    virtual string getName() const = 0;
    virtual ~BudgetBehavior() = default;
};
class FixedBudget : public BudgetBehavior {
public:
    double calculate(double, double fixedLimit) const override { return fixedLimit; }
    string getName() const override { return "Fixed"; }
};
class PercentageBudget : public BudgetBehavior {
public:
    double calculate(double income, double) const override { return income * 0.80; }
    string getName() const override { return "80% of income"; }
};
class Budget {
private:
    BudgetBehavior* budgetBehavior; // non-owning pointer to a strategy
public:
    explicit Budget(BudgetBehavior* b) : budgetBehavior(b) {}
    void setBudgetBehavior(BudgetBehavior* b) { budgetBehavior = b; }
    double performCalculation(double income, double fixedLimit) const {
        return budgetBehavior->calculate(income, fixedLimit);
    }
    string getName() const { return budgetBehavior->getName(); }
};

// OBSERVER - Lecture 3, slides 26-28 (WeatherData and displays).
class Observer {
public:
    virtual void update(double income, double expenses, double limit) = 0;
    virtual ~Observer() = default;
};
class Subject {
public:
    virtual void registerObserver(Observer* o) = 0;
    virtual void removeObserver(Observer* o) = 0;
    virtual void notifyObservers() = 0;
    virtual ~Subject() = default;
};
class DisplayElement {
public:
    virtual void display() const = 0;
    virtual ~DisplayElement() = default;
};
class FinanceData : public Subject {
private:
    list<Observer*> observers;
    vector<Transaction*> transactions; // owns objects from the factory
    Budget& budget;
    string month;
    map<string, double> limits;
public:
    FinanceData(Budget& b, string m) : budget(b), month(m) {}
    FinanceData(const FinanceData&) = delete;
    FinanceData& operator=(const FinanceData&) = delete;
    ~FinanceData() override { for (Transaction* t : transactions) delete t; }
    void registerObserver(Observer* o) override {
        if (find(observers.begin(), observers.end(), o) == observers.end()) observers.push_back(o);
    }
    void removeObserver(Observer* o) override { observers.remove(o); }
    double getIncome() const {
        double sum = 0;
        for (Transaction* t : transactions) if (t->getMonth() == month) sum += t->getIncome();
        return sum;
    }
    double getExpenses() const {
        double sum = 0;
        for (Transaction* t : transactions) if (t->getMonth() == month) sum += t->getExpense();
        return sum;
    }
    double getLimit() const {
        auto it = limits.find(month);
        double fixedLimit = it == limits.end() ? 2000 : it->second;
        return budget.performCalculation(getIncome(), fixedLimit);
    }
    void notifyObservers() override {
        for (Observer* o : observers) o->update(getIncome(), getExpenses(), getLimit());
    }
    void transactionsChanged() { notifyObservers(); }
    void addTransaction(Transaction* t) {
        if (t) { transactions.push_back(t); transactionsChanged(); }
    }
    // Delete the selected transaction in the current month, then notify observers.
    bool deleteTransaction(int number) {
        if (number <= 0) return false;
        int index = 0;
        for (auto it = transactions.begin(); it != transactions.end(); ++it) {
            if ((*it)->getMonth() == month && ++index == number) {
                delete *it;
                transactions.erase(it);
                transactionsChanged();
                return true;
            }
        }
        return false;
    }
    void setMonth(string m) { month = m; transactionsChanged(); }
    string getMonth() const { return month; }
    void setFixedLimit(double limit, BudgetBehavior* fixed) {
        limits[month] = limit; budget.setBudgetBehavior(fixed); transactionsChanged();
    }
    void setBudgetBehavior(BudgetBehavior* b) { budget.setBudgetBehavior(b); transactionsChanged(); }
    void showTransactions() const {
        cout << "\nTransactions for " << month << ":\n";
        int number = 0;
        for (Transaction* t : transactions) if (t->getMonth() == month) {
            cout << ++number << " | " << t->getType() << " | " << t->getCategory() << " | "
                << t->getDescription() << " | EGP " << t->getAmount() << '\n';
        }
        if (!number) cout << "No transactions.\n";
    }
    void showChart() const {
        map<string, double> categories;
        for (Transaction* t : transactions)
            if (t->getMonth() == month && t->getExpense() > 0)
                categories[t->getCategory()] += t->getExpense();
        cout << "\nSpending by category (each # = about 5%):\n";
        if (categories.empty()) cout << "No expenses.\n";
        for (auto entry : categories) {
            double percent = 100 * entry.second / getExpenses();
            cout << entry.first << " | " << string(static_cast<int>(round(percent / 5)), '#')
                << " " << percent << "% | EGP " << entry.second << '\n';
        }
    }
    bool save() const {
        ofstream out("fintrack_data.txt");
        if (!out) return false;
        out << setprecision(17);
        out << "S " << quoted(budget.getName()) << '\n';
        for (auto entry : limits) out << "B " << quoted(entry.first) << ' ' << entry.second << '\n';
        for (Transaction* t : transactions)
            out << "T " << quoted(t->getType()) << ' ' << t->getAmount() << ' '
            << quoted(t->getCategory()) << ' ' << quoted(t->getDescription()) << ' '
            << quoted(t->getMonth()) << '\n';
        return bool(out);
    }
    void load(TransactionStore& income, TransactionStore& expense, BudgetBehavior* fixed, BudgetBehavior* percentage) {
        ifstream in("fintrack_data.txt");
        string line;
        while (getline(in, line)) {
            istringstream row(line); char tag; if (!(row >> tag)) continue;
            if (tag == 'S') {
                string name; if (row >> quoted(name)) budget.setBudgetBehavior(name == "80% of income" ? percentage : fixed);
            }
            else if (tag == 'B') {
                string m; double limit;
                if (row >> quoted(m) >> limit && isfinite(limit) && limit > 0) limits[m] = limit;
            }
            else if (tag == 'T') {
                string type, c, d, m; double a;
                if (row >> quoted(type) >> a >> quoted(c) >> quoted(d) >> quoted(m)) {
                    TransactionStore* store = type == "Income" ? &income : type == "Expense" ? &expense : nullptr;
                    if (store) { Transaction* t = store->recordTransaction(a, c, d, m); if (t) transactions.push_back(t); }
                }
            }
        }
    }
};
class BudgetAlert : public Observer, public DisplayElement {
    FinanceData& financeData;
    double expenses = 0, limit = 0;
public:
    explicit BudgetAlert(FinanceData& data) : financeData(data) { data.registerObserver(this); }
    ~BudgetAlert() override { financeData.removeObserver(this); }
    void update(double, double e, double l) override { expenses = e; limit = l; display(); }
    void display() const override {
        if (expenses - limit > 0.000001) cout << "[ALERT] Budget exceeded by EGP " << expenses - limit << '\n';
        else if (limit > 0 && expenses >= limit * 0.80) cout << "[WARNING] You have used at least 80% of your budget.\n";
        else cout << "[Budget] Within spending limit.\n";
    }
};
class SummaryDisplay : public Observer, public DisplayElement {
    FinanceData& financeData;
    double income = 0, expenses = 0, limit = 0;
public:
    explicit SummaryDisplay(FinanceData& data) : financeData(data) { data.registerObserver(this); }
    ~SummaryDisplay() override { financeData.removeObserver(this); }
    void update(double i, double e, double l) override { income = i; expenses = e; limit = l; }
    void display() const override {
        cout << "\nIncome: EGP " << income << " | Expenses: EGP " << expenses
            << " | Balance: EGP " << income - expenses << "\nBudget: EGP " << limit
            << " | Remaining: EGP " << limit - expenses << '\n';
    }
};

// Application / user interface. Input helpers are not design patterns.
string readText(const string& prompt) {
    cout << prompt; string value; getline(cin, value); return value;
}
double readAmount(const string& prompt) {
    while (cin) {
        string s = readText(prompt); istringstream in(s); double x; char extra;
        if (in >> x && !(in >> extra) && isfinite(x) && x > 0) return x;
        if (cin) cout << "Enter a positive number.\n";
    }
    return 0;
}
bool validMonth(const string& m) {
    return m.size() == 7 && m[4] == '-' && all_of(m.begin(), m.begin() + 4, [](char c) {return c >= '0' && c <= '9'; })
        && m.substr(5) >= "01" && m.substr(5) <= "12" && m[5] >= '0' && m[5] <= '1' && m[6] >= '0' && m[6] <= '9';
}
int main() {
    cout << fixed << setprecision(2);
    FixedBudget fixedBudget; PercentageBudget percentageBudget;
    Budget budget(&fixedBudget);
    IncomeStore incomeStore; ExpenseStore expenseStore;
    string month;
    do { month = readText("Select month (YYYY-MM): "); if (!cin) return 0; } while (!validMonth(month));
    FinanceData finance(budget, month);
    finance.load(incomeStore, expenseStore, &fixedBudget, &percentageBudget);
    SummaryDisplay summary(finance); BudgetAlert alert(finance);
    finance.notifyObservers();
    while (cin) {
        cout << "\n=== FinTrack | " << finance.getMonth() << " | " << budget.getName() << " ===\n"
            << "1. Add income\n2. Add expense\n3. Monthly dashboard\n4. View transactions\n"
            << "5. Set fixed budget\n6. Switch budget strategy\n7. Spending chart\n8. Change month\n9. Delete transaction\n0. Save and exit\n";
        string choice = readText("Choose: ");
        if (!cin || choice == "0") break;
        if (choice == "1" || choice == "2") {
            TransactionStore* store = choice == "1" ? static_cast<TransactionStore*>(&incomeStore) : static_cast<TransactionStore*>(&expenseStore);
            double a = readAmount("Amount (EGP): "); if (!cin) break;
            string c = readText("Category (e.g. Food, Transport, Salary): ");
            string d = readText("Description: "); if (!cin) break;
            Transaction* t = store->recordTransaction(a, c, d, finance.getMonth());
            if (t) finance.addTransaction(t); else cout << "Invalid transaction.\n";
        }
        else if (choice == "3") summary.display();
        else if (choice == "4") finance.showTransactions();
        else if (choice == "5") {
            double limit = readAmount("New fixed monthly budget (EGP): "); if (!cin) break;
            finance.setFixedLimit(limit, &fixedBudget);
        }
        else if (choice == "6") {
            string method = readText("1. Fixed amount\n2. 80% of income\nChoose: ");
            if (method == "1") finance.setBudgetBehavior(&fixedBudget);
            else if (method == "2") finance.setBudgetBehavior(&percentageBudget);
            else cout << "Invalid option.\n";
        }
        else if (choice == "7") finance.showChart();
        else if (choice == "8") {
            string m = readText("Month (YYYY-MM): "); if (validMonth(m)) finance.setMonth(m); else cout << "Invalid month.\n";
        }
        else if (choice == "9") {
            finance.showTransactions();
            string input = readText("Transaction number to delete: ");
            istringstream in(input); int number; char extra;
            if (in >> number && !(in >> extra) && finance.deleteTransaction(number))
                cout << "Transaction deleted.\n";
            else cout << "Invalid transaction number.\n";
        }
        else cout << "Invalid option.\n";
        if (!finance.save()) cerr << "Could not save data.\n";
    }
    if (finance.save()) cout << "Data saved. Goodbye!\n"; else cerr << "Could not save data.\n";
}
