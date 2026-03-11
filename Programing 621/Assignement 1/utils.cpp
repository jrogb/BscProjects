// utils.cpp — Utility function implementations
#include "banking.h"
#include <cstring>
#include <cstdlib>
#include <sys/stat.h>

// ============================================================
// DATE / TIME
// ============================================================
string getCurrentDateTime() {
    time_t now = time(nullptr);
    char buf[25];
    strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", localtime(&now));
    return string(buf);
}

// ============================================================
// SIMPLE XOR ENCRYPTION (educational — not production-grade)
// ============================================================
static const string CIPHER_KEY = "RICHFIELD621KEY";

string simpleEncrypt(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = result[i] ^ CIPHER_KEY[i % CIPHER_KEY.size()];
    }
    // Convert to hex string so it's printable
    string hex;
    for (unsigned char c : result) {
        char buf[3];
        sprintf(buf, "%02X", (unsigned int)c);
        hex += buf;
    }
    return hex;
}

string simpleDecrypt(const string& hexText) {
    // Convert hex back to bytes
    string bytes;
    for (size_t i = 0; i + 1 < hexText.size(); i += 2) {
        unsigned int val;
        sscanf(hexText.substr(i, 2).c_str(), "%02X", &val);
        bytes += (char)val;
    }
    // XOR decrypt
    for (size_t i = 0; i < bytes.size(); i++) {
        bytes[i] = bytes[i] ^ CIPHER_KEY[i % CIPHER_KEY.size()];
    }
    return bytes;
}

// ============================================================
// SOUTH AFRICAN ID VALIDATION (Luhn-based)
// ============================================================
bool isValidSAID(const string& id) {
    if (id.length() != 13) return false;
    for (char c : id) if (!isdigit(c)) return false;

    // Luhn checksum
    int total = 0;
    for (int i = 0; i < 12; i++) {
        int digit = id[i] - '0';
        if (i % 2 == 0) {
            total += digit;
        } else {
            int doubled = digit * 2;
            total += (doubled > 9) ? doubled - 9 : doubled;
        }
    }
    int checkDigit = (10 - (total % 10)) % 10;
    return checkDigit == (id[12] - '0');
}

// ============================================================
// EMAIL VALIDATION
// ============================================================
bool isValidEmail(const string& email) {
    size_t atPos = email.find('@');
    if (atPos == string::npos || atPos == 0) return false;
    size_t dotPos = email.find('.', atPos);
    if (dotPos == string::npos || dotPos == email.size() - 1) return false;
    return true;
}

// ============================================================
// PHONE VALIDATION
// ============================================================
bool isValidPhone(const string& phone) {
    if (phone.length() != 10) return false;
    for (char c : phone) if (!isdigit(c)) return false;
    return true;
}

// ============================================================
// DISPLAY HELPERS
// ============================================================
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n  Press ENTER to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char ch, int width) {
    cout << string(width, ch) << "\n";
}

void printHeader(const string& title) {
    printLine('=', 60);
    int pad = (60 - (int)title.size()) / 2;
    cout << string(pad, ' ') << title << "\n";
    printLine('=', 60);
}

// ============================================================
// ACCOUNT NUMBER GENERATOR
// ============================================================
static int accCounter = 10001;
string generateAccountNumber(const string& branchCode) {
    // Load current counter from config if possible
    string num = "ACC-" + branchCode + "-" + intToStr(accCounter++);
    return num;
}

// ============================================================
// 5-DIGIT PIN GENERATOR
// ============================================================
string generatePIN() {
    srand((unsigned)time(nullptr) + (unsigned)clock());
    int pin = 10000 + rand() % 90000;
    return intToStr(pin);
}

// ============================================================
// CONVERSION HELPERS
// ============================================================
string intToStr(int n) {
    ostringstream oss;
    oss << n;
    return oss.str();
}

string doubleToStr(double d, int precision) {
    ostringstream oss;
    oss << fixed << setprecision(precision) << d;
    return oss.str();
}
