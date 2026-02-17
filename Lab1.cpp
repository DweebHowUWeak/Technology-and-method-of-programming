#include <iostream>
#include <string>
#include <sstream>

using namespace std;

class Date {
private:
    int year, month, day;
public:
    Date(const string& dateStr) {
        char dot;
        istringstream iss(dateStr);
        iss >> year >> dot >> month >> dot >> day;
    }
    
    void print() const {
        cout << year << "." << month << "." << day;
    }
};

class PressureMeasurement {
private:
    Date date;
    double altitude;
    int value;
public:
    PressureMeasurement(const string& dateStr, double alt, int val)
        : date(dateStr), altitude(alt), value(val) {}
    
    void display() const {
        cout << "Дата: ";
        date.print();
        cout << ", Высота: " << altitude << ", Давление: " << value << endl;
    }
};

int main() {
    string input;
    cout << "Введите данные (дата высота давление): ";
    getline(cin, input);
    
    istringstream iss(input);
    string dateStr;
    double altitude;
    int value;
    
    iss >> dateStr >> altitude >> value;
    
    PressureMeasurement pm(dateStr, altitude, value);
    pm.display();
    
    return 0;
}