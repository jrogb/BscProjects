// banking_teller.cpp — Teller-facing operations
#include "banking.h"
#include <cstring>
#include <algorithm>
#include <map>

// ============================================================
// BankingSystem Constructor / Destructor / Initialize
// ============================================================
BankingSystem::BankingSystem() : loggedInTeller(nullptr), loggedInCustomer(nullptr) {}

BankingSystem::~BankingSystem() {
    for (auto* a : accounts) delete a;
}

void BankingSystem::initialize() {
    FileManager::initializeDataFiles();
    FileManager::seedDefaultData();
    FileManager::loadAllBranches(branches);
    FileManager::loadAllTellers(tellers);
    FileManager::loadAllAccounts(accounts);
    FileManager::loadAllTransactions(transactions);
}

// ============================================================
// LOOKUP HELPERS
// ============================================================
Branch* BankingSystem::findBranch(const string& code) {
    for (auto& b : branches)
        if (string(b.code) == code) return &b;
    return nullptr;
}

Teller* BankingSystem::findTeller(const string& id) {
    for (auto& t : tellers)
        if (string(t.tellerID) == id) return &t;
    return nullptr;
}

Account* BankingSystem::findAccount(const string& accNum) {
    for (auto* a : accounts)
        if (a->getAccountNumber() == accNum) return a;
    return nullptr;
}

Account* BankingSystem::findAccountBySAID(const string& saID) {
    for (auto* a : accounts)
        if (a->getSaID() == saID) return a;
    return nullptr;
}

Account* BankingSystem::findAccountByName(const string& name) {
    string nameLower = name;
    transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
    for (auto* a : accounts) {
        string full = a->getFullName();
        transform(full.begin(), full.end(), full.begin(), ::tolower);
        if (full.find(nameLower) != string::npos) return a;
    }
    return nullptr;
}

// ============================================================
// TRANSACTION RECORDING
// ============================================================
string BankingSystem::generateTransactionID() {
    static int counter = 1;
    time_t now = time(nullptr);
    char buf[10];
    strftime(buf, sizeof(buf), "%H%M%S", localtime(&now));
    return "TXN" + string(buf) + intToStr(counter++);
}

bool BankingSystem::recordTransaction(const string& accNum, const string& type,
                                      double amount, double balAfter,
                                      const string& desc, const string& tellerID) {
    Transaction tx;
    string txID = generateTransactionID();
    strncpy(tx.transactionID, txID.c_str(), 19);
    strncpy(tx.accountNumber, accNum.c_str(), 24);
    strncpy(tx.type,          type.c_str(),   19);
    tx.amount       = amount;
    tx.balanceAfter = balAfter;
    strncpy(tx.description, desc.c_str(), 99);
    string dt = getCurrentDateTime();
    strncpy(tx.dateTime, dt.c_str(), 24);
    strncpy(tx.tellerID, tellerID.c_str(), 9);

    transactions.push_back(tx);
    return FileManager::saveTransaction(tx);
}

// ============================================================
// ACCOUNT FACTORY
// ============================================================
Account* BankingSystem::createAccountByType(const string& type) {
    if      (type == "1" || type == "Savings")      return new SavingsAccount();
    else if (type == "2" || type == "Cheque")       return new ChequeAccount();
    else if (type == "3" || type == "FixedDeposit") return new FixedDepositAccount();
    else if (type == "4" || type == "Student")      return new StudentAccount();
    return nullptr;
}

// ============================================================
// TELLER LOGIN
// ============================================================
bool BankingSystem::tellerLogin() {
    clearScreen();
    printHeader("TELLER LOGIN");
    string tellerID, password;

    cout << "\n  Teller ID : ";
    cin  >> tellerID;
    cout << "  Password  : ";

    // Hide input on Windows; just read on others
    password = "";
    char ch;
#ifdef _WIN32
    while ((ch = _getch()) != '\r') {
        if (ch == '\b' && !password.empty()) { password.pop_back(); cout << "\b \b"; }
        else { password += ch; cout << '*'; }
    }
    cout << "\n";
#else
    cin >> password;
#endif

    Teller* t = findTeller(tellerID);
    if (!t || !t->isActive) {
        cout << "\n  [!] Teller ID not found or account inactive.\n";
        pauseScreen();
        return false;
    }
    if (!t->verifyPassword(password)) {
        cout << "\n  [!] Incorrect password.\n";
        pauseScreen();
        return false;
    }

    loggedInTeller = t;
    cout << "\n  [✓] Welcome, " << t->getFullName()
         << " | Branch: " << t->getBranchCode() << "\n";
    pauseScreen();
    return true;
}

void BankingSystem::tellerLogout() {
    loggedInTeller = nullptr;
    cout << "\n  [✓] Teller logged out.\n";
    pauseScreen();
}

// ============================================================
// REGISTER NEW CUSTOMER
// ============================================================
void BankingSystem::registerNewCustomer() {
    if (!loggedInTeller) return;
    clearScreen();
    printHeader("REGISTER NEW CUSTOMER");

    string firstName, surname, saID, contact, email, address, dob, typeChoice, initialDepStr;
    double initialDeposit;

    try {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\n  First Name       : "; getline(cin, firstName);
        cout << "  Surname          : "; getline(cin, surname);

        // SA ID validation
        while (true) {
            cout << "  SA ID (13 digits): "; getline(cin, saID);
            if (!isValidSAID(saID)) {
                cout << "  [!] Invalid SA ID. Please try again.\n";
                continue;
            }
            // Check duplicate
            if (findAccountBySAID(saID)) {
                cout << "  [!] Customer with this SA ID already exists.\n";
                pauseScreen();
                return;
            }
            break;
        }

        // Contact
        while (true) {
            cout << "  Contact (10 digits): "; getline(cin, contact);
            if (!isValidPhone(contact)) cout << "  [!] Invalid phone.\n";
            else break;
        }

        // Email
        while (true) {
            cout << "  Email            : "; getline(cin, email);
            if (!isValidEmail(email)) cout << "  [!] Invalid email.\n";
            else break;
        }

        cout << "  Physical Address : "; getline(cin, address);
        cout << "  Date of Birth (DD/MM/YYYY): "; getline(cin, dob);

        // Account type
        cout << "\n  Account Types:\n"
             << "    1. Savings       (min deposit R500)\n"
             << "    2. Cheque        (min deposit R1000)\n"
             << "    3. Fixed Deposit (min deposit R5000)\n"
             << "    4. Student       (min deposit R100)\n"
             << "  Choice [1-4]: ";
        getline(cin, typeChoice);

        Account* newAcc = createAccountByType(typeChoice);
        if (!newAcc) throw invalid_argument("Invalid account type selected.");

        // Minimum deposit validation
        while (true) {
            cout << "  Initial Deposit (min R" << newAcc->getMinimumDeposit() << "): R ";
            getline(cin, initialDepStr);
            try {
                initialDeposit = stod(initialDepStr);
                if (initialDeposit < newAcc->getMinimumDeposit()) {
                    cout << "  [!] Deposit below minimum. Required: R"
                         << newAcc->getMinimumDeposit() << "\n";
                    continue;
                }
                break;
            } catch (...) {
                cout << "  [!] Invalid amount.\n";
            }
        }

        // Generate account number and PIN
        string accNum = generateAccountNumber(loggedInTeller->getBranchCode());
        string pin    = generatePIN();

        // Populate account
        newAcc->setAccountNumber(accNum);
        newAcc->setFirstName(firstName);
        newAcc->setSurname(surname);
        newAcc->setSaID(saID);
        newAcc->setContactNumber(contact);
        newAcc->setEmail(email);
        newAcc->setAddress(address);
        newAcc->setDateOfBirth(dob);
        newAcc->setBranchCode(loggedInTeller->getBranchCode());
        newAcc->setBalance(initialDeposit);
        newAcc->setPIN(pin);
        newAcc->setCreatedDate(getCurrentDateTime());
        newAcc->setIsActive(true);

        // Save to file and in-memory list
        FileManager::saveAccount(*newAcc);
        accounts.push_back(newAcc);

        // Record initial deposit transaction
        recordTransaction(accNum, "DEPOSIT", initialDeposit, initialDeposit,
                          "Initial deposit on account opening",
                          loggedInTeller->getTellerID());

        // Update branch stats
        Branch* branch = findBranch(loggedInTeller->getBranchCode());
        if (branch) {
            branch->totalAccounts++;
            branch->totalDeposits += initialDeposit;
            FileManager::updateBranch(*branch);
        }

        // Display results
        cout << "\n  =====================================================\n";
        cout << "  [✓] Account Created Successfully!\n";
        cout << "  =====================================================\n";
        cout << "  Account Number : " << accNum       << "\n";
        cout << "  Customer Name  : " << firstName << " " << surname << "\n";
        cout << "  Account Type   : " << newAcc->getAccountType() << "\n";
        cout << "  Initial Deposit: R" << fixed << setprecision(2) << initialDeposit << "\n";
        cout << "\n  *** IMPORTANT — SHOW TO CUSTOMER AND THEN HIDE ***\n";
        cout << "  Customer PIN   : " << pin << "\n";
        cout << "  *** DO NOT store or share this PIN            ***\n";
        cout << "  =====================================================\n";

    } catch (const exception& e) {
        cout << "\n  [!] Error: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// VIEW CUSTOMER DETAILS
// ============================================================
void BankingSystem::viewCustomerDetails() {
    clearScreen();
    printHeader("VIEW CUSTOMER DETAILS");
    cout << "\n  Search by:\n"
         << "  1. Account Number\n"
         << "  2. SA ID\n"
         << "  3. Name\n"
         << "  Choice: ";
    string choice;
    cin >> choice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    Account* acc = nullptr;
    if (choice == "1") {
        cout << "  Account Number: "; string num; getline(cin, num);
        acc = findAccount(num);
    } else if (choice == "2") {
        cout << "  SA ID: "; string id; getline(cin, id);
        acc = findAccountBySAID(id);
    } else {
        cout << "  Name: "; string name; getline(cin, name);
        acc = findAccountByName(name);
    }

    if (!acc) {
        cout << "\n  [!] Customer not found.\n";
    } else {
        acc->displayAccountInfo();
    }
    pauseScreen();
}

// ============================================================
// TELLER-ASSISTED TRANSACTION
// ============================================================
void BankingSystem::tellerProcessTransaction() {
    clearScreen();
    printHeader("TELLER-ASSISTED TRANSACTION");
    cout << "\n  Account Number: ";
    string accNum;
    cin >> accNum;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    Account* acc = findAccount(accNum);
    if (!acc) { cout << "\n  [!] Account not found.\n"; pauseScreen(); return; }
    if (!acc->getIsActive()) { cout << "\n  [!] Account is not active.\n"; pauseScreen(); return; }
    if (acc->getIsLocked()) { cout << "\n  [!] Account is LOCKED.\n"; pauseScreen(); return; }

    // Only tellers from the same branch can process — or allow cross-branch for transfers
    // (Standard Bank allows any branch for deposits; restrict withdrawals to home branch)
    cout << "\n  Customer: " << acc->getFullName() << "\n";
    cout << "  Balance : R" << fixed << setprecision(2) << acc->getBalance() << "\n\n";

    // PIN verification
    cout << "  Verify Customer PIN: ";
    string pin; getline(cin, pin);
    if (!acc->verifyPIN(pin)) {
        acc->incrementLoginAttempts();
        FileManager::updateAccount(*acc);
        cout << "\n  [!] Incorrect PIN.";
        if (acc->getIsLocked()) cout << " Account LOCKED after too many attempts.";
        cout << "\n";
        pauseScreen();
        return;
    }
    acc->resetLoginAttempts();

    // Transaction menu
    cout << "\n  Transaction Type:\n"
         << "  1. Cash Deposit\n"
         << "  2. Cash Withdrawal\n"
         << "  3. Fund Transfer\n"
         << "  Choice: ";
    string txChoice; getline(cin, txChoice);

    try {
        if (txChoice == "1") {
            // Deposit
            cout << "  Amount: R "; string amtStr; getline(cin, amtStr);
            double amt = stod(amtStr);
            if (amt <= 0) throw invalid_argument("Amount must be positive.");
            acc->setBalance(acc->getBalance() + amt);
            FileManager::updateAccount(*acc);
            recordTransaction(accNum, "DEPOSIT", amt, acc->getBalance(),
                              "Cash deposit (teller)", loggedInTeller->getTellerID());
            cout << "\n  [✓] Deposit successful. New balance: R"
                 << fixed << setprecision(2) << acc->getBalance() << "\n";

        } else if (txChoice == "2") {
            // Withdrawal
            cout << "  Amount: R "; string amtStr; getline(cin, amtStr);
            double amt = stod(amtStr);
            if (amt <= 0)             throw invalid_argument("Amount must be positive.");
            if (amt > acc->getBalance()) throw runtime_error("Insufficient funds.");
            acc->setBalance(acc->getBalance() - amt);
            FileManager::updateAccount(*acc);
            recordTransaction(accNum, "WITHDRAWAL", amt, acc->getBalance(),
                              "Cash withdrawal (teller)", loggedInTeller->getTellerID());
            cout << "\n  [✓] Withdrawal successful. New balance: R"
                 << fixed << setprecision(2) << acc->getBalance() << "\n";

        } else if (txChoice == "3") {
            // Transfer
            cout << "  Destination Account: "; string dest; getline(cin, dest);
            Account* destAcc = findAccount(dest);
            if (!destAcc || !destAcc->getIsActive()) throw runtime_error("Destination account not found or inactive.");
            cout << "  Transfer to: " << destAcc->getFullName() << "\n";
            cout << "  Amount: R "; string amtStr; getline(cin, amtStr);
            double amt = stod(amtStr);
            if (amt <= 0)             throw invalid_argument("Amount must be positive.");
            if (amt > acc->getBalance()) throw runtime_error("Insufficient funds.");

            acc->setBalance(acc->getBalance() - amt);
            destAcc->setBalance(destAcc->getBalance() + amt);
            FileManager::updateAccount(*acc);
            FileManager::updateAccount(*destAcc);

            recordTransaction(accNum, "TRANSFER", amt, acc->getBalance(),
                              "Transfer to " + dest, loggedInTeller->getTellerID());
            recordTransaction(dest, "TRANSFER", amt, destAcc->getBalance(),
                              "Transfer from " + accNum, loggedInTeller->getTellerID());

            cout << "\n  [✓] Transfer successful. Your new balance: R"
                 << fixed << setprecision(2) << acc->getBalance() << "\n";
        } else {
            cout << "\n  [!] Invalid choice.\n";
        }
    } catch (const exception& e) {
        cout << "\n  [!] Transaction failed: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// BRANCH MANAGEMENT
// ============================================================
void BankingSystem::viewAllBranches() {
    clearScreen();
    printHeader("ALL BRANCHES");
    FileManager::loadAllBranches(branches);
    cout << "\n";
    for (const auto& b : branches) {
        printLine('-', 60);
        cout << "  Code    : " << b.code    << "\n";
        cout << "  Name    : " << b.name    << "\n";
        cout << "  Address : " << b.address << "\n";
        cout << "  Phone   : " << b.phone   << "\n";
        cout << "  Manager : " << b.manager << "\n";
        cout << "  Accounts: " << b.totalAccounts << "\n";
        cout << "  Deposits: R" << fixed << setprecision(2) << b.totalDeposits << "\n";
    }
    printLine('-', 60);
    pauseScreen();
}

void BankingSystem::viewBranchDetails() {
    clearScreen();
    printHeader("BRANCH DETAILS");
    cout << "\n  Branch Code: ";
    string code; cin >> code;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    Branch* b = findBranch(code);
    if (!b) { cout << "\n  [!] Branch not found.\n"; pauseScreen(); return; }

    // Count accounts in this branch
    int count = 0; double total = 0.0;
    for (auto* a : accounts)
        if (a->getBranchCode() == string(b->code) && a->getIsActive())
        { count++; total += a->getBalance(); }

    printLine('=', 60);
    cout << "  Branch Code    : " << b->code    << "\n";
    cout << "  Branch Name    : " << b->name    << "\n";
    cout << "  Address        : " << b->address << "\n";
    cout << "  Phone          : " << b->phone   << "\n";
    cout << "  Manager        : " << b->manager << "\n";
    cout << "  Active Accounts: " << count      << "\n";
    cout << "  Total Balances : R" << fixed << setprecision(2) << total << "\n";
    printLine('=', 60);
    pauseScreen();
}

void BankingSystem::interBranchComparison() {
    clearScreen();
    printHeader("INTER-BRANCH COMPARISON");

    struct BranchStat { string code; string name; int accounts; double totalBalance; int txCount; };
    vector<BranchStat> stats;

    for (const auto& b : branches) {
        BranchStat st;
        st.code = b.code; st.name = b.name; st.accounts = 0; st.totalBalance = 0.0; st.txCount = 0;
        for (auto* a : accounts) {
            if (a->getBranchCode() == st.code && a->getIsActive()) {
                st.accounts++;
                st.totalBalance += a->getBalance();
            }
        }
        for (const auto& tx : transactions)
            if (string(tx.accountNumber).find(st.code) != string::npos) st.txCount++;
        stats.push_back(st);
    }

    cout << "\n  " << left << setw(6) << "Code" << setw(22) << "Name"
         << setw(10) << "Accounts" << setw(18) << "Total Balance" << "Transactions\n";
    printLine('-', 70);
    for (const auto& s : stats) {
        cout << "  " << left << setw(6) << s.code << setw(22) << s.name
             << setw(10) << s.accounts
             << "R" << setw(17) << fixed << setprecision(2) << s.totalBalance
             << s.txCount << "\n";
    }
    printLine('-', 70);
    pauseScreen();
}

// ============================================================
// INTEREST APPLICATION
// ============================================================
void BankingSystem::applyInterestToAll() {
    clearScreen();
    printHeader("APPLY MONTHLY INTEREST");
    cout << "\n  Applying interest to all eligible accounts...\n\n";

    int count = 0;
    for (auto* a : accounts) {
        if (!a->getIsActive()) continue;
        double before = a->getBalance();
        a->applyInterest();
        double interest = a->getBalance() - before;
        if (interest > 0) {
            FileManager::updateAccount(*a);
            recordTransaction(a->getAccountNumber(), "INTEREST", interest, a->getBalance(),
                              "Monthly interest applied at " + doubleToStr(a->getInterestRate() * 100, 1) + "% p.a.");
            cout << "  " << left << setw(25) << a->getAccountNumber()
                 << " Interest: R" << fixed << setprecision(2) << interest
                 << " | New Bal: R" << a->getBalance() << "\n";
            count++;
        }
    }
    cout << "\n  [✓] Interest applied to " << count << " account(s).\n";
    pauseScreen();
}

// ============================================================
// CUSTOMER SEARCH
// ============================================================
void BankingSystem::searchCustomer() {
    clearScreen();
    printHeader("CUSTOMER SEARCH");
    cout << "\n  Search by:\n"
         << "  1. Account Number (exact)\n"
         << "  2. Name (partial match)\n"
         << "  3. SA ID (exact)\n"
         << "  4. Branch Code\n"
         << "  Choice: ";
    string choice; cin >> choice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    vector<Account*> results;
    if (choice == "1") {
        cout << "  Account Number: "; string num; getline(cin, num);
        Account* a = findAccount(num);
        if (a) results.push_back(a);
    } else if (choice == "2") {
        cout << "  Name (partial): "; string name; getline(cin, name);
        transform(name.begin(), name.end(), name.begin(), ::tolower);
        for (auto* a : accounts) {
            string full = a->getFullName();
            transform(full.begin(), full.end(), full.begin(), ::tolower);
            if (full.find(name) != string::npos) results.push_back(a);
        }
    } else if (choice == "3") {
        cout << "  SA ID: "; string id; getline(cin, id);
        Account* a = findAccountBySAID(id);
        if (a) results.push_back(a);
    } else if (choice == "4") {
        cout << "  Branch Code: "; string bc; getline(cin, bc);
        for (auto* a : accounts)
            if (a->getBranchCode() == bc) results.push_back(a);
    }

    cout << "\n  Found " << results.size() << " result(s):\n";
    for (auto* a : results) a->displayAccountInfo();
    pauseScreen();
}

// ============================================================
// MANAGEMENT REPORTS
// ============================================================
void BankingSystem::generateBranchReport() {
    clearScreen();
    printHeader("BRANCH TRANSACTION REPORT");

    string branchCode = loggedInTeller ? loggedInTeller->getBranchCode() : "";
    if (branchCode.empty()) {
        cout << "  Branch Code: "; cin >> branchCode;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    cout << "\n  Daily Transaction Report — Branch: " << branchCode << "\n";
    cout << "  Generated: " << getCurrentDateTime() << "\n\n";
    cout << "  " << left << setw(20) << "TxnID" << setw(26) << "Account"
         << setw(14) << "Type" << setw(12) << "Amount" << "Date/Time\n";
    printLine('-', 85);

    int count = 0; double total = 0.0;
    for (const auto& tx : transactions) {
        // Filter by branch code embedded in account number
        if (string(tx.accountNumber).find(branchCode) != string::npos) {
            cout << "  " << left << setw(20) << tx.transactionID
                 << setw(26) << tx.accountNumber
                 << setw(14) << tx.type
                 << "R" << setw(11) << fixed << setprecision(2) << tx.amount
                 << tx.dateTime << "\n";
            total += tx.amount;
            count++;
        }
    }
    printLine('-', 85);
    cout << "  Total Transactions: " << count << "  |  Total Amount: R"
         << fixed << setprecision(2) << total << "\n";

    // Export
    FileManager::exportTransactionsToCSV("transactions_export.csv");
    cout << "  [✓] Exported to data/export/transactions_export.csv\n";
    pauseScreen();
}

void BankingSystem::managementReports() {
    clearScreen();
    printHeader("MANAGEMENT REPORTS");
    cout << "\n  1. Daily Transaction Report\n"
         << "  2. Customer Account Summary\n"
         << "  3. Branch Performance Report\n"
         << "  4. Export Accounts to CSV\n"
         << "  5. Backup All Data\n"
         << "  Choice: ";
    string choice; cin >> choice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (choice == "1") {
        generateBranchReport();
    } else if (choice == "2") {
        // Account summary
        clearScreen(); printHeader("CUSTOMER ACCOUNT SUMMARY");
        int active = 0, locked = 0, inactive = 0;
        double totalBal = 0.0;
        map<string,int> typeCount;
        for (auto* a : accounts) {
            if (a->getIsActive()) { active++; totalBal += a->getBalance(); }
            else inactive++;
            if (a->getIsLocked()) locked++;
            typeCount[a->getAccountType()]++;
        }
        cout << "\n  Total Accounts  : " << accounts.size() << "\n";
        cout << "  Active          : " << active    << "\n";
        cout << "  Locked          : " << locked    << "\n";
        cout << "  Inactive/Closed : " << inactive  << "\n";
        cout << "  Total Balances  : R" << fixed << setprecision(2) << totalBal << "\n";
        cout << "\n  By Type:\n";
        for (auto& kv : typeCount)
            cout << "    " << left << setw(14) << kv.first << " : " << kv.second << "\n";
        FileManager::exportAccountsToCSV("accounts_summary.csv");
        cout << "\n  [✓] Exported to data/export/accounts_summary.csv\n";
        pauseScreen();
    } else if (choice == "3") {
        interBranchComparison();
    } else if (choice == "4") {
        FileManager::exportAccountsToCSV("accounts_full.csv");
        cout << "\n  [✓] Exported to data/export/accounts_full.csv\n";
        pauseScreen();
    } else if (choice == "5") {
        if (FileManager::backupAllData())
            cout << "\n  [✓] Backup completed.\n";
        else
            cout << "\n  [!] Backup failed.\n";
        pauseScreen();
    }
}
