#ifndef BANKING_H
#define BANKING_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <stdexcept>
#include <limits>
#include <cstring>
#include <map>

using namespace std;

// ============================================================
// CONSTANTS
// ============================================================
const int MAX_LOGIN_ATTEMPTS = 3;
const double MIN_SAVINGS_DEPOSIT    = 500.0;
const double MIN_CHEQUE_DEPOSIT     = 1000.0;
const double MIN_FIXED_DEPOSIT      = 5000.0;
const double MIN_STUDENT_DEPOSIT    = 100.0;
const double SAVINGS_INTEREST_RATE  = 0.055;  // 5.5% p.a.
const double CHEQUE_INTEREST_RATE   = 0.02;   // 2.0% p.a.
const double FIXED_INTEREST_RATE    = 0.085;  // 8.5% p.a.
const double STUDENT_INTEREST_RATE  = 0.03;   // 3.0% p.a.

// File paths
const string CUSTOMERS_FILE    = "data/customers.dat";
const string TRANSACTIONS_FILE = "data/transactions.dat";
const string BRANCHES_FILE     = "data/branches.dat";
const string TELLERS_FILE      = "data/tellers.dat";
const string CONFIG_FILE       = "data/system_config.txt";
const string BACKUP_DIR        = "data/backup/";

// ============================================================
// UTILITY FUNCTIONS
// ============================================================
string getCurrentDateTime();
string simpleEncrypt(const string& text);
string simpleDecrypt(const string& text);
bool isValidSAID(const string& id);
bool isValidEmail(const string& email);
bool isValidPhone(const string& phone);
void clearScreen();
void pauseScreen();
void printHeader(const string& title);
void printLine(char ch = '-', int width = 60);
string generateAccountNumber(const string& branchCode);
string generatePIN();
string intToStr(int n);
string doubleToStr(double d, int precision = 2);

// ============================================================
// STRUCT: Branch
// ============================================================
struct Branch {
    char code[10];
    char name[50];
    char address[100];
    char phone[15];
    char manager[50];
    int  totalAccounts;
    double totalDeposits;

    Branch() {
        memset(this, 0, sizeof(Branch));
        totalAccounts = 0;
        totalDeposits = 0.0;
    }
};

// ============================================================
// STRUCT: Transaction
// ============================================================
struct Transaction {
    char  transactionID[20];
    char  accountNumber[25];
    char  type[20];         // DEPOSIT, WITHDRAWAL, TRANSFER, INTEREST
    double amount;
    double balanceAfter;
    char  description[100];
    char  dateTime[25];
    char  tellerID[10];     // blank if self-service

    Transaction() {
        memset(this, 0, sizeof(Transaction));
        amount = 0.0;
        balanceAfter = 0.0;
    }
};

// ============================================================
// CLASS: Teller
// ============================================================
class Teller {
public:
    char tellerID[10];
    char fullName[60];
    char encryptedPassword[64];
    char branchCode[10];
    bool isActive;

    Teller() {
        memset(this, 0, sizeof(Teller));
        isActive = true;
    }

    bool verifyPassword(const string& password) const;
    void setPassword(const string& password);
    string getTellerID() const { return string(tellerID); }
    string getFullName() const { return string(fullName); }
    string getBranchCode() const { return string(branchCode); }
};

// ============================================================
// BASE CLASS: Account
// ============================================================
class Account {
protected:
    char   accountNumber[25];
    char   firstName[30];
    char   surname[30];
    char   saID[14];
    char   contactNumber[12];
    char   email[60];
    char   physicalAddress[120];
    char   dateOfBirth[12];
    char   accountType[20];
    double balance;
    char   branchCode[10];
    char   encryptedPIN[16];
    bool   isLocked;
    int    loginAttempts;
    char   createdDate[25];
    bool   isActive;

public:
    Account();
    virtual ~Account() {}

    // Getters
    string getAccountNumber() const { return string(accountNumber); }
    string getFullName() const { return string(firstName) + " " + string(surname); }
    string getFirstName() const { return string(firstName); }
    string getSurname() const { return string(surname); }
    string getSaID() const { return string(saID); }
    string getEmail() const { return string(email); }
    string getBranchCode() const { return string(branchCode); }
    string getAccountType() const { return string(accountType); }
    double getBalance() const { return balance; }
    bool   getIsLocked() const { return isLocked; }
    bool   getIsActive() const { return isActive; }
    string getCreatedDate() const { return string(createdDate); }

    // Setters
    void setAccountNumber(const string& num) { strncpy(accountNumber, num.c_str(), 24); }
    void setFirstName(const string& fn)      { strncpy(firstName, fn.c_str(), 29); }
    void setSurname(const string& sn)        { strncpy(surname, sn.c_str(), 29); }
    void setSaID(const string& id)           { strncpy(saID, id.c_str(), 13); }
    void setContactNumber(const string& cn)  { strncpy(contactNumber, cn.c_str(), 11); }
    void setEmail(const string& em)          { strncpy(email, em.c_str(), 59); }
    void setAddress(const string& addr)      { strncpy(physicalAddress, addr.c_str(), 119); }
    void setDateOfBirth(const string& dob)   { strncpy(dateOfBirth, dob.c_str(), 11); }
    void setAccountType(const string& type)  { strncpy(accountType, type.c_str(), 19); }
    void setBranchCode(const string& bc)     { strncpy(branchCode, bc.c_str(), 9); }
    void setBalance(double b)                { balance = b; }
    void setPIN(const string& pin)           { strncpy(encryptedPIN, simpleEncrypt(pin).c_str(), 15); }
    void setCreatedDate(const string& dt)    { strncpy(createdDate, dt.c_str(), 24); }
    void setIsActive(bool a)                 { isActive = a; }

    bool verifyPIN(const string& pin) const;
    void incrementLoginAttempts();
    void resetLoginAttempts();
    void lockAccount()   { isLocked = true; }
    void unlockAccount() { isLocked = false; loginAttempts = 0; }
    bool changePIN(const string& oldPIN, const string& newPIN);

    // Virtual functions
    virtual double getMinimumDeposit() const = 0;
    virtual double getInterestRate() const = 0;
    virtual void   applyInterest() = 0;
    virtual void   displayAccountInfo() const;
    virtual string getTypeDescription() const = 0;
};

// ============================================================
// DERIVED CLASSES
// ============================================================
class SavingsAccount : public Account {
public:
    SavingsAccount() { setAccountType("Savings"); }
    double getMinimumDeposit() const override { return MIN_SAVINGS_DEPOSIT; }
    double getInterestRate()   const override { return SAVINGS_INTEREST_RATE; }
    void   applyInterest()           override;
    string getTypeDescription() const override { return "Savings Account - 5.5% p.a. interest"; }
};

class ChequeAccount : public Account {
public:
    ChequeAccount() { setAccountType("Cheque"); }
    double getMinimumDeposit() const override { return MIN_CHEQUE_DEPOSIT; }
    double getInterestRate()   const override { return CHEQUE_INTEREST_RATE; }
    void   applyInterest()           override;
    string getTypeDescription() const override { return "Cheque Account - 2.0% p.a. interest"; }
};

class FixedDepositAccount : public Account {
public:
    FixedDepositAccount() { setAccountType("FixedDeposit"); }
    double getMinimumDeposit() const override { return MIN_FIXED_DEPOSIT; }
    double getInterestRate()   const override { return FIXED_INTEREST_RATE; }
    void   applyInterest()           override;
    string getTypeDescription() const override { return "Fixed Deposit Account - 8.5% p.a. interest"; }
};

class StudentAccount : public Account {
public:
    StudentAccount() { setAccountType("Student"); }
    double getMinimumDeposit() const override { return MIN_STUDENT_DEPOSIT; }
    double getInterestRate()   const override { return STUDENT_INTEREST_RATE; }
    void   applyInterest()           override;
    string getTypeDescription() const override { return "Student Account - 3.0% p.a. interest"; }
};

// ============================================================
// CLASS: FileManager
// ============================================================
class FileManager {
public:
    static void initializeDataFiles();
    static void seedDefaultData();

    // Teller file I/O
    static bool saveTeller(const Teller& t);
    static bool loadAllTellers(vector<Teller>& tellers);
    static bool updateTeller(const Teller& t);

    // Customer file I/O (uses fixed-size Account struct on disk)
    static bool saveAccount(const Account& acc);
    static bool loadAllAccounts(vector<Account*>& accounts);
    static bool updateAccount(const Account& acc);
    static bool deleteAccount(const string& accountNum);

    // Transaction file I/O
    static bool saveTransaction(const Transaction& tx);
    static bool loadTransactionsByAccount(const string& accountNum, vector<Transaction>& txs);
    static bool loadAllTransactions(vector<Transaction>& txs);

    // Branch file I/O
    static bool saveBranch(const Branch& b);
    static bool loadAllBranches(vector<Branch>& branches);
    static bool updateBranch(const Branch& b);

    // Config
    static bool loadConfig(string& configData);
    static bool saveConfig(const string& configData);

    // Export
    static bool exportAccountsToCSV(const string& filename);
    static bool exportTransactionsToCSV(const string& filename);
    static bool backupAllData();

private:
    // Helper to read/write raw Account data — we store a tag + type + raw bytes
    struct AccountRecord {
        char typeTag[20];  // "Savings","Cheque","FixedDeposit","Student"
        // followed by sizeof(SavingsAccount) bytes — all derived classes same base size
    };
};

// ============================================================
// CLASS: BankingSystem  (main controller)
// ============================================================
class BankingSystem {
private:
    vector<Branch>    branches;
    vector<Teller>    tellers;
    vector<Account*>  accounts;
    vector<Transaction> transactions;

    Teller*  loggedInTeller;
    Account* loggedInCustomer;

    // ---- Internal helpers ----
    Branch*  findBranch(const string& code);
    Teller*  findTeller(const string& id);
    Account* findAccount(const string& accNum);
    Account* findAccountBySAID(const string& saID);
    Account* findAccountByName(const string& name);

    string   generateTransactionID();
    bool     recordTransaction(const string& accNum, const string& type,
                               double amount, double balAfter,
                               const string& desc, const string& tellerID = "");

    // ---- Menu helpers ----
    void showMainMenu();
    void showTellerMenu();
    void showCustomerMenu();

    // ---- Teller operations ----
    bool tellerLogin();
    void tellerLogout();
    void registerNewCustomer();
    void viewCustomerDetails();
    void tellerProcessTransaction();
    void generateBranchReport();
    void viewAllBranches();
    void viewBranchDetails();
    void interBranchComparison();
    void applyInterestToAll();
    void searchCustomer();
    void managementReports();

    // ---- Customer operations ----
    bool customerLogin();
    void customerLogout();
    void viewBalance();
    void customerDeposit();
    void customerWithdraw();
    void customerTransfer();
    void viewStatement();
    void changeCustomerPIN();

    // ---- Account type factory ----
    Account* createAccountByType(const string& type);

public:
    BankingSystem();
    ~BankingSystem();
    void run();
    void initialize();
};

#endif // BANKING_H
