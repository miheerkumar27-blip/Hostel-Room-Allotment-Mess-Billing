# P22 - Hostel Room Allotment & Mess Billing

A simple console program in C++ to manage hostel rooms and monthly mess bills.

**Course:** 3CS4-06 Object Oriented Programming Lab (RTU)

---

## What it does

- Add rooms (Single, Double or Triple)
- Register students
- Allot a room, vacate a room, transfer a student to another room
- Enter mess data (days present and extra items)
- Generate a mess bill for every student who has a room
- Save the current allotment to a file

---

## OOP concepts used

| Concept | Where |
|---|---|
| Dynamic memory allocation | `Room` creates its occupant arrays with `new[]` |
| Destructor | `~Room()` frees the memory with `delete[]` |
| Constructors | default, parameterised and copy constructor in `Room` |
| Copy constructor (deep copy) | `Room(const Room&)` makes a separate copy of the arrays |
| Array of objects | rooms and students are stored in arrays of objects |
| Classes and objects | `Student`, `Room`, `MessBill`, `Hostel` |
| File handling | `allotment.txt` (write mode), `mess_bills.txt` (append mode) |

No STL containers are used.

---

## How to run

### Mac (Terminal or VS Code terminal)

1. Open the terminal in the folder that has `p22_hostel_room.cpp`.
2. Compile and run:

```bash
g++ -std=c++11 p22_hostel_room.cpp -o p22_hostel_room && ./p22_hostel_room
```

If `g++` is not found, run `xcode-select --install` once and try again.

### Windows

```bash
g++ -std=c++11 p22_hostel_room.cpp -o p22_hostel_room.exe
p22_hostel_room.exe
```

---

## Menu

```
 1. Add room                     2. Register student
 3. Allot room                   4. Vacate room
 5. Transfer student             6. Transfer plan (deep-copy demo)
 7. Enter mess data              8. Show allotment
 9. Generate mess bills         10. Save allotment to file
11. Load sample data             0. Exit
```

---

## Quick demo

1. Press `11` to load sample data (4 rooms and 8 students).
2. Press `8` to see the allotment.
3. Press `6`, enter roll `1003` and room `104` to see the deep-copy demo (copy constructor and destructor messages).
4. Press `5` to transfer a student for real.
5. Press `9` to generate mess bills.
6. Press `10` to save the allotment.
7. Press `0` to exit.

---

## Mess bill formula

```
Bill = (days present x Rs. 120) + extra items + Rs. 300 fixed charge
```

---

## Files created by the program

| File | Mode | Content |
|---|---|---|
| `allotment.txt` | write (overwritten each time) | current room allotment |
| `mess_bills.txt` | append (new bills added at the end) | generated mess bills |

Both files are created in the folder where you run the program.

---

## Rules

- Room type decides the beds: Single = 1, Double = 2, Triple = 3.
- A room that is full cannot take more students.
- A student can have only one room at a time.
- Transfer works only if the target room has a free bed.
