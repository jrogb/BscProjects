// main.cpp — Entry point for Multi-Branch Banking Management System
// ============================================================
// PROGRAMMING 621 Assignment — Standard Bank Console Prototype
// Richfield Graduate Institute of Technology
// ============================================================

#include "banking.h"
#include <map>   // needed in banking_teller.cpp

int main() {
    cout << "\n";
    cout << "  ============================================================\n";
    cout << "  |   STANDARD BANK MULTI-BRANCH MANAGEMENT SYSTEM           |\n";
    cout << "  |   Programming 621 — Console Prototype                     |\n";
    cout << "  |   Richfield Graduate Institute of Technology               |\n";
    cout << "  ============================================================\n";
    cout << "\n";

    BankingSystem bank;
    bank.run();

    return 0;
}
