/*
 * P22 : Hostel Room Allotment & Mess Billing   (PROTOTYPE)
 * Course : 3CS4-06 Object Oriented Programming Lab (RTU)
 *
 * Primary concepts   : Dynamic Memory Allocation, Destructors
 * Supporting concepts: Constructors (default / parameterised / copy), Array of Objects,
 *                      Classes & Objects, File Handling (write + append only)
 * Restrictions       : console only, standard C++, NO STL containers
 *
 * Classes : Student, Room, MessBill, Hostel
 *
 * Key idea: Room OWNS heap memory (array of occupant names + roll numbers).
 *           So it needs its own copy constructor, assignment operator and
 *           destructor (the "rule of three"). Without a deep copy, two Room
 *           objects would share one array and crash with a double delete[].
 */

#include <iostream>
#include <iomanip>
#include <cstring>
#include <fstream>
using namespace std;

const int NAME_LEN     = 30;
const int MAX_ROOMS    = 10;
const int MAX_STUDENTS = 40;

/* ===================================================================
 *  Student  - plain record of a hostel resident
 * =================================================================== */
class Student {
    int    roll;
    char   name[NAME_LEN];
    int    daysPresent;     // mess days in the month
    double extraItems;      // Rs. spent on extra mess items
    int    roomNo;          // -1 => not allotted
public:
    Student() : roll(0), daysPresent(0), extraItems(0.0), roomNo(-1) { name[0] = '\0'; }

    Student(int r, const char* n) : roll(r), daysPresent(0), extraItems(0.0), roomNo(-1) {
        strncpy(name, n, NAME_LEN - 1);
        name[NAME_LEN - 1] = '\0';
    }

    int         getRoll()  const { return roll; }
    const char* getName()  const { return name; }
    int         getDays()  const { return daysPresent; }
    double      getExtra() const { return extraItems; }
    int         getRoom()  const { return roomNo; }

    void setRoom(int r)                   { roomNo = r; }
    void setMess(int days, double extra)  { daysPresent = days; extraItems = extra; }
};

/* ===================================================================
 *  Room  - resource-owning class (dynamic array of occupants)
 * =================================================================== */
class Room {
    int  roomNo;
    int  type;                    // 1 = single, 2 = double, 3 = triple
    int  capacity;
    int  occupied;
    char (*names)[NAME_LEN];      // dynamically allocated array of occupant names
    int* rolls;                   // dynamically allocated array of occupant roll numbers

    void allocate(int cap) {
        capacity = cap;
        names = new char[cap][NAME_LEN];
        rolls = new int[cap];
    }
    void release() {
        delete[] names;
        delete[] rolls;
        names = 0;
        rolls = 0;
    }
    void copyFrom(const Room& o) {          // deep copy of the occupant list
        roomNo   = o.roomNo;
        type     = o.type;
        occupied = o.occupied;
        capacity = 0;
        names = 0;
        rolls = 0;
        if (o.capacity > 0) {
            allocate(o.capacity);
            for (int i = 0; i < o.occupied; i++) {
                strcpy(names[i], o.names[i]);
                rolls[i] = o.rolls[i];
            }
        }
    }

public:
    static bool trace;            // when true, constructors/destructor print messages

    /* default constructor : empty, unallocated room (needed for array of objects) */
    Room() : roomNo(0), type(0), capacity(0), occupied(0), names(0), rolls(0) {}

    /* parameterised constructor : capacity decided by room type */
    Room(int no, int t) : roomNo(0), type(0), capacity(0), occupied(0), names(0), rolls(0) {
        configure(no, t);
    }

    /* copy constructor : DEEP copy */
    Room(const Room& o) {
        copyFrom(o);
        if (trace)
            cout << "   [copy ctor ] Room " << roomNo << " copied -> new array at "
                 << (const void*)names << "\n";
    }

    /* assignment operator : keeps the class safe when one Room is assigned to another */
    Room& operator=(const Room& o) {
        if (this != &o) {
            release();
            copyFrom(o);
        }
        return *this;
    }

    /* destructor : frees the heap memory */
    ~Room() {
        if (trace && capacity > 0)
            cout << "   [destructor] Room " << roomNo << " : freeing array at "
                 << (const void*)names << "\n";
        release();
    }

    /* (re)initialise an empty room of the given type using new[] */
    void configure(int no, int t) {
        release();
        roomNo   = no;
        type     = t;
        occupied = 0;
        allocate(t);                      // 1, 2 or 3 beds
    }

    int  getNo()       const { return roomNo; }
    int  getOccupied() const { return occupied; }
    int  getCapacity() const { return capacity; }
    bool isFull()      const { return occupied >= capacity; }
    bool isConfigured()const { return capacity > 0; }
    const void* dataAddress() const { return (const void*)names; }

    const char* typeName() const {
        if (type == 1) return "Single";
        if (type == 2) return "Double";
        return "Triple";
    }

    bool allot(int roll, const char* name) {
        if (isFull()) return false;
        strncpy(names[occupied], name, NAME_LEN - 1);
        names[occupied][NAME_LEN - 1] = '\0';
        rolls[occupied] = roll;
        occupied++;
        return true;
    }

    bool vacate(int roll) {
        for (int i = 0; i < occupied; i++) {
            if (rolls[i] == roll) {
                for (int j = i; j < occupied - 1; j++) {      // close the gap
                    strcpy(names[j], names[j + 1]);
                    rolls[j] = rolls[j + 1];
                }
                occupied--;
                return true;
            }
        }
        return false;
    }

    int         rollAt(int i) const { return rolls[i]; }
    const char* nameAt(int i) const { return names[i]; }

    void print(ostream& os) const {
        os << "Room " << setw(3) << roomNo << " [" << setw(6) << left << typeName() << right
           << "] " << occupied << "/" << capacity << " : ";
        if (occupied == 0) os << "(empty)";
        for (int i = 0; i < occupied; i++) {
            os << nameAt(i) << " (" << rolls[i] << ")";
            if (i < occupied - 1) os << ", ";
        }
        os << "\n";
    }
};
bool Room::trace = false;

/* ===================================================================
 *  MessBill  - monthly bill of one occupant
 * =================================================================== */
class MessBill {
    const double ratePerDay;      // constant policy values
    const double fixedCharge;
    int    roll;
    char   name[NAME_LEN];
    int    roomNo;
    int    days;
    double extra;
public:
    MessBill(const Student& s)
        : ratePerDay(120.0), fixedCharge(300.0),
          roll(s.getRoll()), roomNo(s.getRoom()), days(s.getDays()), extra(s.getExtra()) {
        strcpy(name, s.getName());
    }

    double messCharge() const { return days * ratePerDay; }
    double total()      const { return messCharge() + extra + fixedCharge; }

    void print(ostream& os) const {
        os << "-----------------------------------------\n";
        os << "MESS BILL   Roll: " << roll << "   Room: " << roomNo << "\n";
        os << "Name           : " << name << "\n";
        os << fixed << setprecision(2);
        os << "Days present   : " << setw(4) << days << " x Rs." << ratePerDay
           << " = Rs." << setw(9) << messCharge() << "\n";
        os << "Extra items    :                 Rs." << setw(9) << extra << "\n";
        os << "Fixed charges  :                 Rs." << setw(9) << fixedCharge << "\n";
        os << "TOTAL PAYABLE  :                 Rs." << setw(9) << total() << "\n";
        os << "-----------------------------------------\n";
    }
};

/* ===================================================================
 *  Hostel  - manager class (array of Room objects + array of Student objects)
 * =================================================================== */
class Hostel {
    Room    rooms[MAX_ROOMS];
    int     roomCount;
    Student students[MAX_STUDENTS];
    int     studentCount;

    int findStudent(int roll) const {
        for (int i = 0; i < studentCount; i++)
            if (students[i].getRoll() == roll) return i;
        return -1;
    }
    int findRoom(int no) const {
        for (int i = 0; i < roomCount; i++)
            if (rooms[i].getNo() == no) return i;
        return -1;
    }

public:
    Hostel() : roomCount(0), studentCount(0) {}

    bool addRoom(int no, int type) {
        if (roomCount >= MAX_ROOMS || type < 1 || type > 3 || findRoom(no) >= 0) {
            cout << "  ! Cannot add room (limit reached, bad type or duplicate number).\n";
            return false;
        }
        rooms[roomCount++].configure(no, type);
        return true;
    }

    bool registerStudent(int roll, const char* name) {
        if (studentCount >= MAX_STUDENTS || findStudent(roll) >= 0) {
            cout << "  ! Cannot register student (limit reached or duplicate roll number).\n";
            return false;
        }
        students[studentCount++] = Student(roll, name);
        return true;
    }

    bool allot(int roll, int roomNo) {
        int si = findStudent(roll), ri = findRoom(roomNo);
        if (si < 0)                       { cout << "  ! Student not found.\n"; return false; }
        if (ri < 0)                       { cout << "  ! Room not found.\n";    return false; }
        if (students[si].getRoom() >= 0)  { cout << "  ! Student already has Room "
                                                 << students[si].getRoom() << ".\n"; return false; }
        if (rooms[ri].isFull())           { cout << "  ! Room " << roomNo << " is full.\n"; return false; }
        rooms[ri].allot(roll, students[si].getName());
        students[si].setRoom(roomNo);
        return true;
    }

    bool vacate(int roll) {
        int si = findStudent(roll);
        if (si < 0)                      { cout << "  ! Student not found.\n"; return false; }
        int r = students[si].getRoom();
        if (r < 0)                       { cout << "  ! Student has no room.\n"; return false; }
        rooms[findRoom(r)].vacate(roll);
        students[si].setRoom(-1);
        return true;
    }

    bool transfer(int roll, int toRoom) {
        int si = findStudent(roll), ti = findRoom(toRoom);
        if (si < 0 || ti < 0)            { cout << "  ! Student or target room not found.\n"; return false; }
        int from = students[si].getRoom();
        if (from < 0)                    { cout << "  ! Student is not allotted any room.\n"; return false; }
        if (from == toRoom)              { cout << "  ! Student is already in that room.\n";  return false; }
        if (rooms[ti].isFull())          { cout << "  ! Target room is full.\n"; return false; }
        rooms[findRoom(from)].vacate(roll);
        rooms[ti].allot(roll, students[si].getName());
        students[si].setRoom(toRoom);
        return true;
    }

    /* Transfer PLAN: works on deep copies, the real rooms stay untouched */
    void planTransfer(int roll, int toRoom) {
        int si = findStudent(roll), ti = findRoom(toRoom);
        if (si < 0 || ti < 0 || students[si].getRoom() < 0) {
            cout << "  ! Invalid student/room for a transfer plan.\n";
            return;
        }
        int fi = findRoom(students[si].getRoom());

        Room::trace = true;
        cout << "\n  Making copies of Room " << rooms[fi].getNo() << " and Room " << rooms[ti].getNo() << "...\n";
        {
            Room fromCopy(rooms[fi]);                 // copy constructor
            Room toCopy(rooms[ti]);                   // copy constructor

            cout << "  Original array addresses : " << rooms[fi].dataAddress() << " | " << rooms[ti].dataAddress() << "\n";
            cout << "  Copy array addresses     : " << fromCopy.dataAddress() << " | " << toCopy.dataAddress()
                 << "   (different => DEEP copy)\n\n";

            fromCopy.vacate(roll);
            if (!toCopy.allot(roll, students[si].getName()))
                cout << "  Plan result: target room is full, transfer NOT possible.\n";

            cout << "  PLAN (on copies):\n    "; fromCopy.print(cout);
            cout << "    "; toCopy.print(cout);
            cout << "  REAL ROOMS (unchanged):\n    "; rooms[fi].print(cout);
            cout << "    "; rooms[ti].print(cout);
            cout << "\n  Leaving scope - copies are destroyed:\n";
        }   // fromCopy and toCopy destructors run here
        Room::trace = false;
        cout << "  (Originals are still valid - no double free.)\n";
    }

    void setMess(int roll, int days, double extra) {
        int si = findStudent(roll);
        if (si < 0) { cout << "  ! Student not found.\n"; return; }
        students[si].setMess(days, extra);
    }

    void showAllotment() const {
        cout << "\n=========== CURRENT ALLOTMENT ===========\n";
        int free = 0;
        for (int i = 0; i < roomCount; i++) {
            rooms[i].print(cout);
            free += rooms[i].getCapacity() - rooms[i].getOccupied();
        }
        cout << "Free beds: " << free << "\n";
        cout << "Students without a room: ";
        bool any = false;
        for (int i = 0; i < studentCount; i++)
            if (students[i].getRoom() < 0) { cout << students[i].getName() << " (" << students[i].getRoll() << ")  "; any = true; }
        if (!any) cout << "none";
        cout << "\n=========================================\n";
    }

    void generateBills() const {
        ofstream fout("mess_bills.txt", ios::app);        // append mode
        double grand = 0;
        int count = 0;
        cout << "\n=============== MONTHLY MESS BILLS ===============\n";
        for (int i = 0; i < roomCount; i++) {
            for (int k = 0; k < rooms[i].getOccupied(); k++) {
                int si = findStudent(rooms[i].rollAt(k));
                MessBill b(students[si]);
                b.print(cout);
                if (fout) b.print(fout);
                grand += b.total();
                count++;
            }
        }
        cout << fixed << setprecision(2);
        cout << "Bills generated: " << count << "   Grand total: Rs." << grand << "\n";
        if (fout) cout << "(Bills appended to mess_bills.txt)\n";
    }

    bool saveAllotment() const {
        ofstream fout("allotment.txt", ios::out);          // write mode
        if (!fout) { cout << "  ! Could not open allotment.txt\n"; return false; }
        fout << "HOSTEL ALLOTMENT\n";
        fout << "RoomNo\tType\tOccupied\tCapacity\tOccupants\n";
        for (int i = 0; i < roomCount; i++) {
            fout << rooms[i].getNo() << "\t" << rooms[i].typeName() << "\t"
                 << rooms[i].getOccupied() << "\t" << rooms[i].getCapacity() << "\t";
            for (int k = 0; k < rooms[i].getOccupied(); k++) {
                fout << rooms[i].nameAt(k) << "(" << rooms[i].rollAt(k) << ")";
                if (k < rooms[i].getOccupied() - 1) fout << ";";
            }
            fout << "\n";
        }
        cout << "  Allotment saved to allotment.txt\n";
        return true;
    }

    void loadSampleData() {
        if (roomCount > 0 || studentCount > 0) {
            cout << "  ! Sample data can only be loaded into an empty hostel.\n";
            return;
        }
        addRoom(101, 1); addRoom(102, 2); addRoom(103, 3); addRoom(104, 2);

        registerStudent(1001, "Aarav Sharma");  registerStudent(1002, "Rohan Meena");
        registerStudent(1003, "Vikram Singh");  registerStudent(1004, "Sahil Jain");
        registerStudent(1005, "Karan Gupta");   registerStudent(1006, "Manish Yadav");
        registerStudent(1007, "Deepak Joshi");  registerStudent(1008, "Nikhil Verma");

        allot(1001, 101);
        allot(1002, 102); allot(1003, 102);
        allot(1004, 103); allot(1005, 103); allot(1006, 103);
        allot(1007, 104);

        setMess(1001, 28, 450);  setMess(1002, 26, 300);  setMess(1003, 30, 0);
        setMess(1004, 25, 820);  setMess(1005, 29, 150);  setMess(1006, 22, 600);
        setMess(1007, 27, 275);  setMess(1008, 0, 0);
        cout << "  Sample data loaded: 4 rooms, 8 students (1008 has no room yet).\n";
    }
};

/* ===================================================================
 *  Console helpers + menu
 * =================================================================== */
int readInt(const char* prompt) {
    int v;
    cout << prompt;
    while (!(cin >> v)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Enter a number: ";
    }
    return v;
}

double readDouble(const char* prompt) {
    double v;
    cout << prompt;
    while (!(cin >> v)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Enter a number: ";
    }
    return v;
}

void menu() {
    cout << "\n------ HOSTEL ROOM ALLOTMENT & MESS BILLING ------\n"
         << " 1. Add room                     2. Register student\n"
         << " 3. Allot room                   4. Vacate room\n"
         << " 5. Transfer student             6. Transfer plan (deep-copy demo)\n"
         << " 7. Enter mess data              8. Show allotment\n"
         << " 9. Generate mess bills         10. Save allotment to file\n"
         << "11. Load sample data             0. Exit\n"
         << "--------------------------------------------------\n";
}

int main() {
    Hostel h;
    int ch;
    do {
        menu();
        ch = readInt("Choice: ");
        switch (ch) {
        case 1: {
            int no = readInt("Room number: ");
            int t  = readInt("Type (1=Single, 2=Double, 3=Triple): ");
            if (h.addRoom(no, t)) cout << "  Room added.\n";
            break;
        }
        case 2: {
            int roll = readInt("Roll number: ");
            char name[NAME_LEN];
            cout << "Name: ";
            cin.ignore(1000, '\n');
            cin.getline(name, NAME_LEN);
            if (h.registerStudent(roll, name)) cout << "  Student registered.\n";
            break;
        }
        case 3: {
            int roll = readInt("Roll number: ");
            int no   = readInt("Room number: ");
            if (h.allot(roll, no)) cout << "  Room allotted.\n";
            break;
        }
        case 4: {
            int roll = readInt("Roll number: ");
            if (h.vacate(roll)) cout << "  Room vacated.\n";
            break;
        }
        case 5: {
            int roll = readInt("Roll number: ");
            int no   = readInt("Transfer to room: ");
            if (h.transfer(roll, no)) cout << "  Student transferred.\n";
            break;
        }
        case 6: {
            int roll = readInt("Roll number: ");
            int no   = readInt("Planned target room: ");
            h.planTransfer(roll, no);
            break;
        }
        case 7: {
            int roll   = readInt("Roll number: ");
            int days   = readInt("Days present this month: ");
            double ext = readDouble("Extra items (Rs.): ");
            h.setMess(roll, days, ext);
            break;
        }
        case 8:  h.showAllotment();  break;
        case 9:  h.generateBills();  break;
        case 10: h.saveAllotment();  break;
        case 11: h.loadSampleData(); break;
        case 0:  cout << "Goodbye.\n"; break;
        default: cout << "  Invalid choice.\n";
        }
    } while (ch != 0);
    return 0;
}
