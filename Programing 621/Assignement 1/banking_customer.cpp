// banking_customer.cpp — Customer-facing operations + main menu
#include "banking.h"
#include <cstring>
#include <map>

// ============================================================
// CUSTOMER LOGIN
// ============================================================
bool BankingSystem::customerLogin() {
    clearScreen();
    printHeader("CUSTOMER LOGIN");

    string accNum, pin;
    cout << "\n  Account Number: ";
    cin  >> accNum;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    Account* acc = findAccount(accNum);
    if (!acc || !acc->getIsActive()) {
        cout << "\n  [!] Account not found or inactive.\n";
        pauseScreen();
        return false;
    }
    if (acc->getIsLocked()) {
        cout << "\n  [!] This account is LOCKED due to too many failed attempts.\n";
        cout << "      Please visit your nearest branch to unlock.\n";
        pauseScreen();
        return false;
    }

    // Up to MAX_LOGIN_ATTEMPTS tries
    int attemptsLeft = MAX_LOGIN_ATTEMPTS;
    while (attemptsLeft > 0) {
        cout << "  PIN (" << attemptsLeft << " attempt(s) left): ";
        getline(cin, pin);

        if (acc->verifyPIN(pin)) {
            acc->resetLoginAttempts();
            FileManager::updateAccount(*acc);
            loggedInCustomer = acc;
            cout << "\n  [✓] Welcome, " << acc->getFullName() << "!\n";
            pauseScreen();
            return true;
        } else {
            attemptsLeft--;
            acc->incrementLoginAttempts();
            FileManager::updateAccount(*acc);
            if (attemptsLeft > 0)
                cout << "  [!] Incorrect PIN. " << attemptsLeft << " attempt(s) remaining.\n";
        }
    }

    cout << "\n  [!] Account LOCKED after " << MAX_LOGIN_ATTEMPTS << " failed attempts.\n";
    cout << "      Please visit a branch to unlock your account.\n";
    pauseScreen();
    return false;
}

void BankingSystem::customerLogout() {
    loggedInCustomer = nullptr;
    cout << "\n  [✓] You have been logged out safely.\n";
    pauseScreen();
}

// ============================================================
// VIEW BALANCE
// ============================================================
void BankingSystem::viewBalance() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("ACCOUNT BALANCE");
    cout << "\n  Account : " << loggedInCustomer->getAccountNumber() << "\n";
    cout << "  Name    : " << loggedInCustomer->getFullName()      << "\n";
    cout << "  Type    : " << loggedInCustomer->getAccountType()   << "\n";
    cout << "  Branch  : " << loggedInCustomer->getBranchCode()    << "\n";
    printLine('-', 60);
    cout << "  Available Balance: R"
         << fixed << setprecision(2) << loggedInCustomer->getBalance() << "\n";
    printLine('=', 60);
    pauseScreen();
}

// ============================================================
// CUSTOMER DEPOSIT
// ============================================================
void BankingSystem::customerDeposit() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("DEPOSIT FUNDS");
    cout << "\n  Current Balance: R"
         << fixed << setprecision(2) << loggedInCustomer->getBalance() << "\n";
    cout << "  Deposit Amount : R ";
    string amtStr;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, amtStr);

    try {
        double amt = stod(amtStr);
        if (amt <= 0) throw invalid_argument("Amount must be positive.");

        loggedInCustomer->setBalance(loggedInCustomer->getBalance() + amt);
        FileManager::updateAccount(*loggedInCustomer);
        recordTransaction(loggedInCustomer->getAccountNumber(), "DEPOSIT",
                          amt, loggedInCustomer->getBalance(), "Self-service deposit");
        cout << "\n  [✓] Deposit successful!\n";
        cout << "  New Balance: R" << fixed << setprecision(2)
             << loggedInCustomer->getBalance() << "\n";
    } catch (const exception& e) {
        cout << "\n  [!] Error: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// CUSTOMER WITHDRAWAL
// ============================================================
void BankingSystem::customerWithdraw() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("WITHDRAW FUNDS");
    cout << "\n  Current Balance: R"
         << fixed << setprecision(2) << loggedInCustomer->getBalance() << "\n";
    cout << "  Withdrawal Amount: R ";
    string amtStr;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, amtStr);

    try {
        double amt = stod(amtStr);
        if (amt <= 0) throw invalid_argument("Amount must be positive.");
        if (amt > loggedInCustomer->getBalance()) throw runtime_error("Insufficient funds.");

        loggedInCustomer->setBalance(loggedInCustomer->getBalance() - amt);
        FileManager::updateAccount(*loggedInCustomer);
        recordTransaction(loggedInCustomer->getAccountNumber(), "WITHDRAWAL",
                          amt, loggedInCustomer->getBalance(), "Self-service withdrawal");
        cout << "\n  [✓] Withdrawal successful!\n";
        cout << "  Dispensing: R" << fixed << setprecision(2) << amt << "\n";
        cout << "  New Balance: R" << loggedInCustomer->getBalance() << "\n";
    } catch (const exception& e) {
        cout << "\n  [!] Error: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// CUSTOMER TRANSFER
// ============================================================
void BankingSystem::customerTransfer() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("FUND TRANSFER");
    cout << "\n  Your Balance     : R"
         << fixed << setprecision(2) << loggedInCustomer->getBalance() << "\n";
    cout << "  Destination Account: ";
    string dest;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, dest);

    Account* destAcc = findAccount(dest);
    if (!destAcc || !destAcc->getIsActive()) {
        cout << "\n  [!] Destination account not found or inactive.\n";
        pauseScreen();
        return;
    }
    if (dest == loggedInCustomer->getAccountNumber()) {
        cout << "\n  [!] Cannot transfer to own account.\n";
        pauseScreen();
        return;
    }

    cout << "  Transfer to: " << destAcc->getFullName() << "\n";
    cout << "  Confirm? (yes/no): ";
    string conf; getline(cin, conf);
    if (conf != "yes" && conf != "YES") {
        cout << "\n  Transfer cancelled.\n";
        pauseScreen();
        return;
    }

    cout << "  Amount: R ";
    string amtStr; getline(cin, amtStr);

    try {
        double amt = stod(amtStr);
        if (amt <= 0) throw invalid_argument("Amount must be positive.");
        if (amt > loggedInCustomer->getBalance()) throw runtime_error("Insufficient funds.");

        loggedInCustomer->setBalance(loggedInCustomer->getBalance() - amt);
        destAcc->setBalance(destAcc->getBalance() + amt);
        FileManager::updateAccount(*loggedInCustomer);
        FileManager::updateAccount(*destAcc);

        recordTransaction(loggedInCustomer->getAccountNumber(), "TRANSFER", amt,
                          loggedInCustomer->getBalance(), "Transfer to " + dest);
        recordTransaction(dest, "TRANSFER", amt, destAcc->getBalance(),
                          "Transfer from " + loggedInCustomer->getAccountNumber());

        cout << "\n  [✓] Transfer successful!\n";
        cout << "  Transferred: R" << fixed << setprecision(2) << amt << " to " << destAcc->getFullName() << "\n";
        cout << "  Your new balance: R" << loggedInCustomer->getBalance() << "\n";
    } catch (const exception& e) {
        cout << "\n  [!] Error: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// VIEW STATEMENT
// ============================================================
void BankingSystem::viewStatement() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("ACCOUNT STATEMENT");
    cout << "\n  Account : " << loggedInCustomer->getAccountNumber() << "\n";
    cout << "  Name    : " << loggedInCustomer->getFullName() << "\n";
    cout << "  Generated: " << getCurrentDateTime() << "\n\n";

    vector<Transaction> accTxs;
    FileManager::loadTransactionsByAccount(loggedInCustomer->getAccountNumber(), accTxs);

    if (accTxs.empty()) {
        cout << "  No transactions found.\n";
    } else {
        cout << "  " << left << setw(20) << "TxnID"
             << setw(15) << "Type"
             << setw(12) << "Amount"
             << setw(14) << "Balance After"
             << "Date/Time\n";
        printLine('-', 80);
        for (const auto& tx : accTxs) {
            cout << "  " << left << setw(20) << tx.transactionID
                 << setw(15) << tx.type
                 << "R" << setw(11) << fixed << setprecision(2) << tx.amount
                 << "R" << setw(13) << tx.balanceAfter
                 << tx.dateTime << "\n";
        }
        printLine('-', 80);
        cout << "  Total Transactions: " << accTxs.size() << "\n";
    }
    cout << "\n  Current Balance: R"
         << fixed << setprecision(2) << loggedInCustomer->getBalance() << "\n";
    pauseScreen();
}

// ============================================================
// CHANGE PIN
// ============================================================
void BankingSystem::changeCustomerPIN() {
    if (!loggedInCustomer) return;
    clearScreen();
    printHeader("CHANGE PIN");

    cout << "\n  Current PIN : ";
    string oldPIN;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, oldPIN);

    cout << "  New PIN (5 digits): ";
    string newPIN; getline(cin, newPIN);

    cout << "  Confirm New PIN   : ";
    string confirmPIN; getline(cin, confirmPIN);

    if (newPIN != confirmPIN) {
        cout << "\n  [!] PINs do not match.\n";
        pauseScreen();
        return;
    }

    try {
        if (newPIN.length() != 5) throw invalid_argument("PIN must be exactly 5 digits.");
        for (char c : newPIN) if (!isdigit(c)) throw invalid_argument("PIN must contain digits only.");

        if (!loggedInCustomer->changePIN(oldPIN, newPIN)) {
            cout << "\n  [!] Current PIN is incorrect.\n";
        } else {
            FileManager::updateAccount(*loggedInCustomer);
            cout << "\n  [✓] PIN changed successfully!\n";
        }
    } catch (const exception& e) {
        cout << "\n  [!] Error: " << e.what() << "\n";
    }
    pauseScreen();
}

// ============================================================
// MENUS
// ============================================================
void BankingSystem::showMainMenu() {
    clearScreen();
    printHeader("STANDARD BANK — BANKING MANAGEMENT SYSTEM");
    cout << "\n  Please select login type:\n\n";
    cout << "  1. Teller Login\n";
    cout << "  2. Customer Login\n";
    cout << "  0. Exit System\n\n";
    cout << "  Choice: ";
}

void BankingSystem::showTellerMenu() {
    clearScreen();
    printHeader("TELLER MENU");
    cout << "  Teller : " << loggedInTeller->getFullName()
         << " | Branch: " << loggedInTeller->getBranchCode() << "\n";
    printLine('-', 60);
    cout << "\n  CUSTOMER MANAGEMENT\n";
    cout << "  1. Register New Customer\n";
    cout << "  2. View Customer Details\n";
    cout << "  3. Search Customer\n";
    cout << "\n  TRANSACTIONS\n";
    cout << "  4. Process Transaction\n";
    cout << "\n  BRANCH MANAGEMENT\n";
    cout << "  5. View All Branches\n";
    cout << "  6. View Branch Details\n";
    cout << "  7. Inter-Branch Comparison\n";
    cout << "\n  FINANCIAL\n";
    cout << "  8. Apply Monthly Interest\n";
    cout << "  9. Management Reports\n";
    cout << "\n  0. Logout\n\n";
    cout << "  Choice: ";
}

void BankingSystem::showCustomerMenu() {
    clearScreen();
    printHeader("CUSTOMER SELF-SERVICE");
    cout << "  Account: " << loggedInCustomer->getAccountNumber()
         << " | " << loggedInCustomer->getFullName() << "\n";
    printLine('-', 60);
    cout << "\n  1. View Balance\n";
    cout << "  2. Deposit Funds\n";
    cout << "  3. Withdraw Funds\n";
    cout << "  4. Transfer Funds\n";
    cout << "  5. View Account Statement\n";
    cout << "  6. Change PIN\n";
    cout << "  0. Logout\n\n";
    cout << "  Choice: ";
}

// ============================================================
// MAIN RUN LOOP
// ============================================================
void BankingSystem::run() {
    cout << "\n  Loading system...\n";
    initialize();
    cout << "  System ready.\n";

    string choice;
    bool running = true;

    while (running) {
        showMainMenu();
        cin >> choice;

        if (choice == "1") {
            // Teller flow
            if (!tellerLogin()) continue;
            string tChoice;
            bool tellerRunning = true;
            while (tellerRunning && loggedInTeller) {
                showTellerMenu();
                cin >> tChoice;
                if      (tChoice == "1") registerNewCustomer();
                else if (tChoice == "2") viewCustomerDetails();
                else if (tChoice == "3") searchCustomer();
                else if (tChoice == "4") tellerProcessTransaction();
                else if (tChoice == "5") viewAllBranches();
                else if (tChoice == "6") viewBranchDetails();
                else if (tChoice == "7") interBranchComparison();
                else if (tChoice == "8") applyInterestToAll();
                else if (tChoice == "9") managementReports();
                else if (tChoice == "0") { tellerLogout(); tellerRunning = false; }
                else { cout << "\n  [!] Invalid option.\n"; pauseScreen(); }
            }
        } else if (choice == "2") {
            // Customer flow
            if (!customerLogin()) continue;
            string cChoice;
            bool custRunning = true;
            while (custRunning && loggedInCustomer) {
                showCustomerMenu();
                cin >> cChoice;
                if      (cChoice == "1") viewBalance();
                else if (cChoice == "2") customerDeposit();
                else if (cChoice == "3") customerWithdraw();
                else if (cChoice == "4") customerTransfer();
                else if (cChoice == "5") viewStatement();
                else if (cChoice == "6") changeCustomerPIN();
                else if (cChoice == "0") { customerLogout(); custRunning = false; }
                else { cout << "\n  [!] Invalid option.\n"; pauseScreen(); }
            }
        } else if (choice == "0") {
            cout << "\n  Saving data and exiting...\n";
            FileManager::backupAllData();
            cout << "  Goodbye!\n\n";
            running = false;
        } else {
            cout << "\n  [!] Invalid option.\n";
            pauseScreen();
        }
    }
}
