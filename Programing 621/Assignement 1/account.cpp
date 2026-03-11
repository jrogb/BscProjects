// account.cpp — Account base class and derived classes
#include "banking.h"
#include <cstring>

// ============================================================
// Account — Base Class
// ============================================================
Account::Account() {
    memset(accountNumber, 0, sizeof(accountNumber));
    memset(firstName,     0, sizeof(firstName));
    memset(surname,       0, sizeof(surname));
    memset(saID,          0, sizeof(saID));
    memset(contactNumber, 0, sizeof(contactNumber));
    memset(email,         0, sizeof(email));
    memset(physicalAddress,0,sizeof(physicalAddress));
    memset(dateOfBirth,   0, sizeof(dateOfBirth));
    memset(accountType,   0, sizeof(accountType));
    memset(branchCode,    0, sizeof(branchCode));
    memset(encryptedPIN,  0, sizeof(encryptedPIN));
    memset(createdDate,   0, sizeof(createdDate));
    balance       = 0.0;
    isLocked      = false;
    loginAttempts = 0;
    isActive      = true;
}

bool Account::verifyPIN(const string& pin) const {
    string decrypted = simpleDecrypt(string(encryptedPIN));
    return decrypted == pin;
}

void Account::incrementLoginAttempts() {
    loginAttempts++;
    if (loginAttempts >= MAX_LOGIN_ATTEMPTS) {
        isLocked = true;
    }
}

void Account::resetLoginAttempts() {
    loginAttempts = 0;
}

bool Account::changePIN(const string& oldPIN, const string& newPIN) {
    if (!verifyPIN(oldPIN)) return false;
    // Validate new PIN: must be 5 digits
    if (newPIN.length() != 5) return false;
    for (char c : newPIN) if (!isdigit(c)) return false;
    setPIN(newPIN);
    return true;
}

void Account::displayAccountInfo() const {
    printLine('-', 60);
    cout << "  Account Number : " << accountNumber       << "\n";
    cout << "  Name           : " << firstName << " " << surname << "\n";
    cout << "  SA ID          : " << saID                << "\n";
    cout << "  Contact        : " << contactNumber       << "\n";
    cout << "  Email          : " << email               << "\n";
    cout << "  Address        : " << physicalAddress     << "\n";
    cout << "  Date of Birth  : " << dateOfBirth         << "\n";
    cout << "  Account Type   : " << accountType         << "\n";
    cout << "  Branch Code    : " << branchCode          << "\n";
    cout << "  Balance        : R " << fixed << setprecision(2) << balance << "\n";
    cout << "  Status         : " << (isActive ? (isLocked ? "LOCKED" : "Active") : "Closed") << "\n";
    cout << "  Created        : " << createdDate         << "\n";
    printLine('-', 60);
}

// ============================================================
// Teller — Password methods
// ============================================================
bool Teller::verifyPassword(const string& password) const {
    string decrypted = simpleDecrypt(string(encryptedPassword));
    return decrypted == password;
}

void Teller::setPassword(const string& password) {
    string encrypted = simpleEncrypt(password);
    strncpy(encryptedPassword, encrypted.c_str(), 63);
}

// ============================================================
// SavingsAccount
// ============================================================
void SavingsAccount::applyInterest() {
    if (balance > 0) {
        double interest = balance * (SAVINGS_INTEREST_RATE / 12.0);
        balance += interest;
    }
}

// ============================================================
// ChequeAccount
// ============================================================
void ChequeAccount::applyInterest() {
    if (balance > 0) {
        double interest = balance * (CHEQUE_INTEREST_RATE / 12.0);
        balance += interest;
    }
}

// ============================================================
// FixedDepositAccount
// ============================================================
void FixedDepositAccount::applyInterest() {
    if (balance > 0) {
        double interest = balance * (FIXED_INTEREST_RATE / 12.0);
        balance += interest;
    }
}

// ============================================================
// StudentAccount
// ============================================================
void StudentAccount::applyInterest() {
    if (balance > 0) {
        double interest = balance * (STUDENT_INTEREST_RATE / 12.0);
        balance += interest;
    }
}
