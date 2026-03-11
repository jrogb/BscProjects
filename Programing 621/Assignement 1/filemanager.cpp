// filemanager.cpp — File I/O for all data persistence
#include "banking.h"
#include <cstring>
#include <cstdio>
#include <sys/stat.h>

// ============================================================
// Helper: ensure directory exists
// ============================================================
static void ensureDir(const string& path) {
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0777);
#endif
}

// ============================================================
// On-disk layout for Account (tagged record)
// ============================================================
// Each record: [char typeTag[20]] + [SavingsAccount bytes]  (largest derived class — they're all same size)
// We store the concrete type name so we can reconstruct the right subclass on load.
//
// Since all our derived classes add no NEW data members, sizeof(SavingsAccount)
// == sizeof(ChequeAccount) == sizeof(FixedDepositAccount) == sizeof(StudentAccount).
// We just cast the raw buffer to the correct type on load.

struct AccountDiskRecord {
    char typeTag[20];
    SavingsAccount data;  // raw bytes — reinterpreted for other types
};

// ============================================================
// Initialize data files / directories
// ============================================================
void FileManager::initializeDataFiles() {
    ensureDir("data");
    ensureDir("data/backup");
    ensureDir("data/export");

    // Create empty files if they don't exist
    auto touch = [](const string& f) {
        ifstream check(f, ios::binary);
        if (!check.good()) {
            ofstream create(f, ios::binary);
        }
    };
    touch(TELLERS_FILE);
    touch(CUSTOMERS_FILE);
    touch(TRANSACTIONS_FILE);
    touch(BRANCHES_FILE);

    // Write default config
    ifstream configCheck(CONFIG_FILE);
    if (!configCheck.good()) {
        ofstream cfg(CONFIG_FILE);
        cfg << "SystemName=Multi-Branch Banking Management System\n";
        cfg << "Version=1.0\n";
        cfg << "Bank=Standard Bank SA\n";
        cfg << "Currency=ZAR\n";
        cfg << "MaxLoginAttempts=3\n";
    }
}

// ============================================================
// Seed default data (branches + one admin teller)
// ============================================================
void FileManager::seedDefaultData() {
    // --- Seed 3 Branches ---
    vector<Branch> existing;
    loadAllBranches(existing);
    if (existing.empty()) {
        Branch b1, b2, b3;

        strncpy(b1.code,    "JHB",                  9);
        strncpy(b1.name,    "Johannesburg Main",    49);
        strncpy(b1.address, "1 Commissioner St, Johannesburg", 99);
        strncpy(b1.phone,   "0112345678",           14);
        strncpy(b1.manager, "Sarah Dlamini",        49);

        strncpy(b2.code,    "CPT",                  9);
        strncpy(b2.name,    "Cape Town Branch",     49);
        strncpy(b2.address, "5 Adderley St, Cape Town",       99);
        strncpy(b2.phone,   "0219876543",           14);
        strncpy(b2.manager, "James van der Merwe",  49);

        strncpy(b3.code,    "DBN",                  9);
        strncpy(b3.name,    "Durban Branch",        49);
        strncpy(b3.address, "20 Smith St, Durban",  99);
        strncpy(b3.phone,   "0315556789",           14);
        strncpy(b3.manager, "Priya Naidoo",         49);

        saveBranch(b1);
        saveBranch(b2);
        saveBranch(b3);
    }

    // --- Seed default tellers ---
    vector<Teller> existingTellers;
    loadAllTellers(existingTellers);
    if (existingTellers.empty()) {
        auto makeTeller = [](const char* id, const char* name, const char* pwd, const char* branch) {
            Teller t;
            strncpy(t.tellerID,  id,     9);
            strncpy(t.fullName,  name,  59);
            strncpy(t.branchCode,branch, 9);
            t.setPassword(string(pwd));
            t.isActive = true;
            return t;
        };

        Teller t1 = makeTeller("T001", "Alice Mokoena",    "teller123", "JHB");
        Teller t2 = makeTeller("T002", "Brian Pietersen",  "teller456", "CPT");
        Teller t3 = makeTeller("T003", "Carol Ngubane",    "teller789", "DBN");

        saveTeller(t1);
        saveTeller(t2);
        saveTeller(t3);
    }
}

// ============================================================
// TELLER I/O
// ============================================================
bool FileManager::saveTeller(const Teller& t) {
    try {
        ofstream f(TELLERS_FILE, ios::binary | ios::app);
        if (!f) throw runtime_error("Cannot open tellers file");
        f.write(reinterpret_cast<const char*>(&t), sizeof(Teller));
        return true;
    } catch (const exception& e) {
        cerr << "saveTeller error: " << e.what() << "\n";
        return false;
    }
}

bool FileManager::loadAllTellers(vector<Teller>& tellers) {
    tellers.clear();
    try {
        ifstream f(TELLERS_FILE, ios::binary);
        if (!f) return false;
        Teller t;
        while (f.read(reinterpret_cast<char*>(&t), sizeof(Teller))) {
            tellers.push_back(t);
        }
        return true;
    } catch (const exception& e) {
        cerr << "loadAllTellers error: " << e.what() << "\n";
        return false;
    }
}

bool FileManager::updateTeller(const Teller& t) {
    vector<Teller> all;
    loadAllTellers(all);
    bool found = false;
    for (auto& existing : all) {
        if (string(existing.tellerID) == string(t.tellerID)) {
            existing = t;
            found = true;
        }
    }
    if (!found) return false;
    ofstream f(TELLERS_FILE, ios::binary | ios::trunc);
    if (!f) return false;
    for (const auto& teller : all)
        f.write(reinterpret_cast<const char*>(&teller), sizeof(Teller));
    return true;
}

// ============================================================
// ACCOUNT I/O
// ============================================================
bool FileManager::saveAccount(const Account& acc) {
    try {
        ofstream f(CUSTOMERS_FILE, ios::binary | ios::app);
        if (!f) throw runtime_error("Cannot open customers file");
        AccountDiskRecord rec;
        memset(&rec, 0, sizeof(rec));
        strncpy(rec.typeTag, acc.getAccountType().c_str(), 19);
        memcpy(&rec.data, &acc, sizeof(SavingsAccount));
        f.write(reinterpret_cast<const char*>(&rec), sizeof(AccountDiskRecord));
        return true;
    } catch (const exception& e) {
        cerr << "saveAccount error: " << e.what() << "\n";
        return false;
    }
}

bool FileManager::loadAllAccounts(vector<Account*>& accounts) {
    // Free old pointers
    for (auto* a : accounts) delete a;
    accounts.clear();

    try {
        ifstream f(CUSTOMERS_FILE, ios::binary);
        if (!f) return false;
        AccountDiskRecord rec;
        while (f.read(reinterpret_cast<char*>(&rec), sizeof(AccountDiskRecord))) {
            string type(rec.typeTag);
            Account* acc = nullptr;
            if      (type == "Savings")      acc = new SavingsAccount();
            else if (type == "Cheque")       acc = new ChequeAccount();
            else if (type == "FixedDeposit") acc = new FixedDepositAccount();
            else if (type == "Student")      acc = new StudentAccount();
            else                             acc = new SavingsAccount(); // fallback

            memcpy(acc, &rec.data, sizeof(SavingsAccount));
            accounts.push_back(acc);
        }
        return true;
    } catch (const exception& e) {
        cerr << "loadAllAccounts error: " << e.what() << "\n";
        return false;
    }
}

bool FileManager::updateAccount(const Account& acc) {
    vector<Account*> all;
    loadAllAccounts(all);
    bool found = false;
    for (auto* a : all) {
        if (a->getAccountNumber() == acc.getAccountNumber()) {
            // Overwrite fields
            memcpy(a, &acc, sizeof(SavingsAccount));
            found = true;
        }
    }
    if (!found) {
        for (auto* a : all) delete a;
        return false;
    }
    // Rewrite entire file
    ofstream f(CUSTOMERS_FILE, ios::binary | ios::trunc);
    for (auto* a : all) {
        AccountDiskRecord rec;
        memset(&rec, 0, sizeof(rec));
        strncpy(rec.typeTag, a->getAccountType().c_str(), 19);
        memcpy(&rec.data, a, sizeof(SavingsAccount));
        f.write(reinterpret_cast<const char*>(&rec), sizeof(AccountDiskRecord));
    }
    for (auto* a : all) delete a;
    return true;
}

bool FileManager::deleteAccount(const string& accountNum) {
    vector<Account*> all;
    loadAllAccounts(all);
    ofstream f(CUSTOMERS_FILE, ios::binary | ios::trunc);
    for (auto* a : all) {
        if (a->getAccountNumber() != accountNum) {
            AccountDiskRecord rec;
            memset(&rec, 0, sizeof(rec));
            strncpy(rec.typeTag, a->getAccountType().c_str(), 19);
            memcpy(&rec.data, a, sizeof(SavingsAccount));
            f.write(reinterpret_cast<const char*>(&rec), sizeof(AccountDiskRecord));
        }
        delete a;
    }
    return true;
}

// ============================================================
// TRANSACTION I/O
// ============================================================
bool FileManager::saveTransaction(const Transaction& tx) {
    try {
        ofstream f(TRANSACTIONS_FILE, ios::binary | ios::app);
        if (!f) throw runtime_error("Cannot open transactions file");
        f.write(reinterpret_cast<const char*>(&tx), sizeof(Transaction));
        return true;
    } catch (const exception& e) {
        cerr << "saveTransaction error: " << e.what() << "\n";
        return false;
    }
}

bool FileManager::loadTransactionsByAccount(const string& accountNum, vector<Transaction>& txs) {
    txs.clear();
    try {
        ifstream f(TRANSACTIONS_FILE, ios::binary);
        if (!f) return false;
        Transaction tx;
        while (f.read(reinterpret_cast<char*>(&tx), sizeof(Transaction))) {
            if (string(tx.accountNumber) == accountNum)
                txs.push_back(tx);
        }
        return true;
    } catch (...) { return false; }
}

bool FileManager::loadAllTransactions(vector<Transaction>& txs) {
    txs.clear();
    try {
        ifstream f(TRANSACTIONS_FILE, ios::binary);
        if (!f) return false;
        Transaction tx;
        while (f.read(reinterpret_cast<char*>(&tx), sizeof(Transaction)))
            txs.push_back(tx);
        return true;
    } catch (...) { return false; }
}

// ============================================================
// BRANCH I/O
// ============================================================
bool FileManager::saveBranch(const Branch& b) {
    try {
        ofstream f(BRANCHES_FILE, ios::binary | ios::app);
        if (!f) throw runtime_error("Cannot open branches file");
        f.write(reinterpret_cast<const char*>(&b), sizeof(Branch));
        return true;
    } catch (...) { return false; }
}

bool FileManager::loadAllBranches(vector<Branch>& branches) {
    branches.clear();
    try {
        ifstream f(BRANCHES_FILE, ios::binary);
        if (!f) return false;
        Branch b;
        while (f.read(reinterpret_cast<char*>(&b), sizeof(Branch)))
            branches.push_back(b);
        return true;
    } catch (...) { return false; }
}

bool FileManager::updateBranch(const Branch& b) {
    vector<Branch> all;
    loadAllBranches(all);
    bool found = false;
    for (auto& existing : all) {
        if (string(existing.code) == string(b.code)) {
            existing = b;
            found = true;
        }
    }
    if (!found) return false;
    ofstream f(BRANCHES_FILE, ios::binary | ios::trunc);
    for (const auto& branch : all)
        f.write(reinterpret_cast<const char*>(&branch), sizeof(Branch));
    return true;
}

// ============================================================
// CONFIG
// ============================================================
bool FileManager::loadConfig(string& configData) {
    try {
        ifstream f(CONFIG_FILE);
        if (!f) return false;
        configData.assign((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
        return true;
    } catch (...) { return false; }
}

bool FileManager::saveConfig(const string& configData) {
    try {
        ofstream f(CONFIG_FILE);
        f << configData;
        return true;
    } catch (...) { return false; }
}

// ============================================================
// EXPORT TO CSV
// ============================================================
bool FileManager::exportAccountsToCSV(const string& filename) {
    try {
        vector<Account*> all;
        loadAllAccounts(all);
        ofstream f("data/export/" + filename);
        f << "AccountNumber,FullName,SAID,Email,AccountType,Branch,Balance,Status\n";
        for (auto* a : all) {
            f << a->getAccountNumber() << ","
              << a->getFullName()      << ","
              << a->getSaID()          << ","
              << a->getEmail()         << ","
              << a->getAccountType()   << ","
              << a->getBranchCode()    << ","
              << fixed << setprecision(2) << a->getBalance() << ","
              << (a->getIsActive() ? "Active" : "Closed") << "\n";
            delete a;
        }
        return true;
    } catch (...) { return false; }
}

bool FileManager::exportTransactionsToCSV(const string& filename) {
    try {
        vector<Transaction> all;
        loadAllTransactions(all);
        ofstream f("data/export/" + filename);
        f << "TransactionID,AccountNumber,Type,Amount,BalanceAfter,Description,DateTime,TellerID\n";
        for (const auto& tx : all) {
            f << tx.transactionID << ","
              << tx.accountNumber << ","
              << tx.type          << ","
              << fixed << setprecision(2) << tx.amount << ","
              << tx.balanceAfter  << ","
              << tx.description   << ","
              << tx.dateTime      << ","
              << tx.tellerID      << "\n";
        }
        return true;
    } catch (...) { return false; }
}

// ============================================================
// BACKUP
// ============================================================
bool FileManager::backupAllData() {
    try {
        ensureDir("data/backup");
        string timestamp;
        time_t now = time(nullptr);
        char buf[20];
        strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", localtime(&now));
        timestamp = string(buf);

        auto copyFile = [&](const string& src, const string& dst) {
            ifstream in(src, ios::binary);
            ofstream out(dst, ios::binary);
            out << in.rdbuf();
        };

        copyFile(CUSTOMERS_FILE,    "data/backup/customers_"    + timestamp + ".dat");
        copyFile(TRANSACTIONS_FILE, "data/backup/transactions_" + timestamp + ".dat");
        copyFile(BRANCHES_FILE,     "data/backup/branches_"     + timestamp + ".dat");
        copyFile(TELLERS_FILE,      "data/backup/tellers_"      + timestamp + ".dat");
        return true;
    } catch (...) { return false; }
}
