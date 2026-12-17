#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
using namespace std;

const int MAX_DELAY = 99;

struct Flight {
    int flightID;
    string source;
    string destination;
    string airline;
    string departureTime;
    string arrivalTime;
    double duration;
    double ticketPrice;
    string status;
    int delayMinutes;
    int priorityScore;
};

void displayFlight(Flight f);

// Read integers strictly.
bool parseInt(string text, int& value) {
    stringstream ss(text);
    char extra;

    if (!(ss >> value)) return false;
    if (ss >> extra) return false;

    return true;
}

bool parseDouble(string text, double& value) {
    stringstream ss(text);
    char extra;

    if (!(ss >> value)) return false;
    if (ss >> extra) return false;

    return isfinite(value);
}

bool validTime(string time) {
    if (time.length() != 5 || time[2] != ':') return false;

    for (int i = 0; i < 5; i++) {
        if (i != 2 && (time[i] < '0' || time[i] > '9'))
            return false;
    }

    int hours = (time[0] - '0') * 10 + time[1] - '0';
    int minutes = (time[3] - '0') * 10 + time[4] - '0';

    return hours < 24 && minutes < 60;
}

bool validText(string text) {
    bool hasCharacter = false;

    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] == ',') return false;

        if (text[i] != ' ' && text[i] != '\t')
            hasCharacter = true;
    }

    return hasCharacter;
}

int getBaseScore(string status) {
    if (status == "Emergency") return 300;
    if (status == "Delayed") return 200;

    return 100;
}

int calculatePriority(Flight f) {
    return getBaseScore(f.status) + f.delayMinutes;
}

bool validFlight(Flight f) {
    if (f.flightID <= 0) return false;
    if (!validText(f.source) || !validText(f.destination)) return false;
    if (!validText(f.airline)) return false;
    if (f.source == f.destination) return false;
    if (!validTime(f.departureTime) || !validTime(f.arrivalTime)) return false;
    if (f.duration <= 0 || f.duration > 24 || !isfinite(f.duration)) return false;
    if (f.ticketPrice < 0 || !isfinite(f.ticketPrice)) return false;

    if (f.status != "Scheduled" &&
        f.status != "Delayed" &&
        f.status != "Emergency") return false;

    if (f.delayMinutes < 0 || f.delayMinutes > MAX_DELAY) return false;
    if (f.status == "Scheduled" && f.delayMinutes != 0) return false;
    if ((f.status == "Delayed" || f.status == "Emergency") &&
        f.delayMinutes == 0) {
        // Emergency may be declared before any delay is reported.
        if (f.status == "Delayed") return false;
    }

    return true;
}

bool readInt(string message, int& value, int smallest, int largest,
    string errorMessage = "Invalid number. Try again.\n") {
    string line;

    while (true) {
        cout << message;

        if (!getline(cin, line)) return false;

        if (parseInt(line, value) &&
            value >= smallest && value <= largest)
            return true;

        cout << errorMessage;
    }
}

bool readDouble(string message, double& value, double smallest, double largest) {
    string line;

    while (true) {
        cout << message;

        if (!getline(cin, line)) return false;

        if (parseDouble(line, value) &&
            value >= smallest && value <= largest)
            return true;

        cout << "Invalid amount. Try again.\n";
    }
}

bool readText(string message, string& value) {
    while (true) {
        cout << message;

        if (!getline(cin, value)) return false;

        if (validText(value)) return true;

        cout << "Cannot be blank or contain commas. Try again.\n";
    }
}

bool readTime(string message, string& value) {
    while (true) {
        cout << message;

        if (!getline(cin, value)) return false;

        if (validTime(value)) return true;

        cout << "Invalid time. Use HH:MM (00:00 to 23:59).\n";
    }
}

bool readStatus(string& value) {
    while (true) {
        cout << "Enter Status (Scheduled/Delayed): ";

        if (!getline(cin, value)) return false;

        if (value == "Scheduled" || value == "Delayed")
            return true;

        cout << "Invalid status. New flights can only be Scheduled or Delayed.\n";
    }
}

// Compare two flights.
// True means flight a must come before flight b.
bool higherPriority(Flight a, Flight b) {
    if (a.priorityScore != b.priorityScore)
        return a.priorityScore > b.priorityScore;

    if (a.departureTime != b.departureTime)
        return a.departureTime < b.departureTime;

    return a.flightID < b.flightID;
}

class FlightMaxHeap {

private:

    Flight* heap;
    int heapSize;                                                                  
    int capacity;                                                                  

    void resizeHeap() {
        int newCapacity = capacity * 2;
        Flight* newHeap = new Flight[newCapacity];

        for (int i = 0; i < heapSize; i++)
            newHeap[i] = heap[i];

        delete[] heap;

        heap = newHeap;
        capacity = newCapacity;
    }

    // Move a newly added or updated flight upwards.
    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (!higherPriority(heap[index], heap[parent]))
                break;

            Flight temp = heap[index];
            heap[index] = heap[parent];
            heap[parent] = temp;

            index = parent;
        }
    }

    // Move the root flight downwards after removal.
    void siftDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int highest = index;

            if (left < heapSize &&
                higherPriority(heap[left], heap[highest]))
                highest = left;

            if (right < heapSize &&
                higherPriority(heap[right], heap[highest]))
                highest = right;

            if (highest == index)
                break;

            Flight temp = heap[index];
            heap[index] = heap[highest];
            heap[highest] = temp;

            index = highest;
        }
    }

    // Restore the complete heap after a priority update.
    void rebuildHeap() {
        for (int i = heapSize / 2 - 1; i >= 0; i--)
            siftDown(i);
    }

    int searchIndex(int id) {
        for (int i = 0; i < heapSize; i++) {
            if (heap[i].flightID == id)
                return i;
        }

        return -1;
    }

    // Save flights in takeoff order without changing the heap.
    void saveSorted(Flight* copy, int count, ofstream& file) {
        // Repeatedly select the highest-priority remaining flight.
        for (int i = 0; i < count; i++) {
            int best = i;

            for (int j = i + 1; j < count; j++) {
                if (higherPriority(copy[j], copy[best]))
                    best = j;
            }

            Flight temp = copy[i];
            copy[i] = copy[best];
            copy[best] = temp;

            Flight f = copy[i];

            file << f.flightID << ","
                << f.source << ","
                << f.destination << ","
                << f.airline << ","
                << f.departureTime << ","
                << f.arrivalTime << ","
                << f.duration << ","
                << f.ticketPrice << ","
                << f.status << ","
                << f.delayMinutes << ","
                << f.priorityScore << endl;
        }
    }

public:

    FlightMaxHeap() {
        capacity = 10;
        heapSize = 0;
        heap = new Flight[capacity];
    }

    ~FlightMaxHeap() {
        delete[] heap;
    }

    bool isEmpty() {
        return heapSize == 0;
    }

    int size() {
        return heapSize;
    }

    bool contains(int id) {
        return searchIndex(id) != -1;
    }

    // Register a new flight.
    void insert(Flight f) {
        if (contains(f.flightID)) {
            cout << "Duplicate Flight ID! Flight not added.\n";
            return;
        }

        if (heapSize == capacity)
            resizeHeap();

        f.priorityScore = calculatePriority(f);

        heap[heapSize] = f;
        siftUp(heapSize);
        heapSize++;

        cout << "Flight registered successfully!\n";
        cout << "Priority Score: " << f.priorityScore << endl;
    }

    // View the highest-priority flight without removing it.
    void viewNext() {
        if (isEmpty()) {
            cout << "No flights are waiting!\n";
            return;
        }

        cout << "\nNext Flight for Takeoff:\n";
        displayFlight(heap[0]);
    }

    // Remove the highest-priority flight.
    void clearForTakeoff() {
        if (isEmpty()) {
            cout << "Queue is empty! No flight can be cleared.\n";
            return;
        }

        Flight removed = heap[0];

        heap[0] = heap[heapSize - 1];
        heapSize--;

        if (heapSize > 0)
            siftDown(0);

        cout << "\nFlight cleared for takeoff:\n";
        displayFlight(removed);
    }

    // Declare an emergency for a waiting flight.
    void declareEmergency(int id) {
        int index = searchIndex(id);

        if (index == -1) {
            cout << "Flight not found!\n";
            return;
        }

        if (heap[index].status == "Emergency") {
            cout << "This flight is already an Emergency!\n";
            return;
        }

        heap[index].status = "Emergency";
        heap[index].priorityScore = calculatePriority(heap[index]);

        siftUp(index);
        rebuildHeap();

        cout << "Emergency declared successfully!\n";
        cout << "New Priority Score: " << calculatePriority(heap[searchIndex(id)]) << endl;
    }

    // Add delay minutes to an existing flight.
    void reportDelay(int id, int minutes) {
        int index = searchIndex(id);

        if (index == -1) {
            cout << "Flight not found!\n";
            return;
        }

        if (minutes < 1) {
            cout << "Rejected! Delay must be at least 1 minute.\n";
            return;
        }

        if (heap[index].delayMinutes + minutes > MAX_DELAY) {
            cout << "Rejected! Total delay cannot exceed 99 minutes.\n";
            return;
        }

        heap[index].delayMinutes += minutes;

        if (heap[index].status == "Scheduled")
            heap[index].status = "Delayed";

        // Emergency status remains Emergency after a delay report.
        heap[index].priorityScore = calculatePriority(heap[index]);

        siftUp(index);
        rebuildHeap();

        cout << "Delay reported successfully!\n";
        cout << "Total Delay: " << heap[searchIndex(id)].delayMinutes << " minutes\n";
        cout << "New Priority Score: " << heap[searchIndex(id)].priorityScore << endl;
    }

    // Display all flights in takeoff order without changing the heap.
    void displayBoard() {
        if (isEmpty()) {
            cout << "No flights are waiting!\n";
            return;
        }

        Flight* copy = new Flight[heapSize];

        for (int i = 0; i < heapSize; i++)
            copy[i] = heap[i];

        // Sort the copy according to the heap priority rules.
        for (int i = 0; i < heapSize; i++) {
            int best = i;

            for (int j = i + 1; j < heapSize; j++) {
                if (higherPriority(copy[j], copy[best]))
                    best = j;
            }

            Flight temp = copy[i];
            copy[i] = copy[best];
            copy[best] = temp;
        }

        cout << "\n================ DEPARTURE BOARD ================\n";
        cout << "Position\tFlight ID\tDestination\tAirline\t\tStatus\t\tScore\n";
        cout << "--------------------------------------------------------------------------\n";

        for (int i = 0; i < heapSize; i++) {
            cout << i + 1 << "\t\t"
                << copy[i].flightID << "\t\t"
                << copy[i].destination << "\t\t"
                << copy[i].airline << "\t\t"
                << copy[i].status << "\t\t"
                << copy[i].priorityScore << endl;
        }

        cout << "==================================================\n";

        delete[] copy;
    }

    // Save all waiting flights to file.
    void saveToFile() {
        ofstream file("priority_flights.txt");

        if (!file) {
            cout << "File could not be opened!\n";
            return;
        }

        if (heapSize > 0) {
            Flight* copy = new Flight[heapSize];

            for (int i = 0; i < heapSize; i++)
                copy[i] = heap[i];

            saveSorted(copy, heapSize, file);

            delete[] copy;
        }

        file.close();

        cout << "Waiting flights saved successfully!\n";
    }

    // Load flights from file.
    void loadFromFile() {
        ifstream file("priority_flights.txt");

        if (!file) {
            cout << "No existing priority_flights.txt file found.\n";
            return;
        }

        // Clear the current queue before loading.
        heapSize = 0;

        string line;
        int loaded = 0;
        int skipped = 0;

        while (getline(file, line)) {
            if (line.empty())
                continue;

            string fields[11];
            stringstream ss(line);
            bool complete = true;

            for (int i = 0; i < 11; i++) {
                if (!getline(ss, fields[i], ',')) {
                    complete = false;
                    break;
                }
            }

            string extra;
            if (getline(ss, extra, ','))
                complete = false;

            if (!complete) {
                skipped++;
                continue;
            }

            Flight f;

            if (!parseInt(fields[0], f.flightID) ||
                !parseDouble(fields[6], f.duration) ||
                !parseDouble(fields[7], f.ticketPrice) ||
                !parseInt(fields[9], f.delayMinutes)) {
                skipped++;
                continue;
            }

            f.source = fields[1];
            f.destination = fields[2];
            f.airline = fields[3];
            f.departureTime = fields[4];
            f.arrivalTime = fields[5];
            f.status = fields[8];

            if (!validFlight(f) || contains(f.flightID)) {
                skipped++;
                continue;
            }

            // Do not trust the score stored in the file.
            f.priorityScore = calculatePriority(f);

            if (heapSize == capacity)
                resizeHeap();

            heap[heapSize] = f;
            siftUp(heapSize);
            heapSize++;

            loaded++;
        }

        file.close();

        cout << loaded << " flights loaded successfully!\n";

        if (skipped > 0)
            cout << skipped << " invalid or duplicate record(s) skipped.\n";
    }
};

// Display one flight.
void displayFlight(Flight f) {
    cout << "\n----------------------------";
    cout << "\nFlight ID: " << f.flightID;
    cout << "\nSource: " << f.source;
    cout << "\nDestination: " << f.destination;
    cout << "\nAirline: " << f.airline;
    cout << "\nDeparture Time: " << f.departureTime;
    cout << "\nArrival Time: " << f.arrivalTime;
    cout << "\nDuration: " << f.duration << " hours";
    cout << "\nTicket Price: PKR " << f.ticketPrice;
    cout << "\nStatus: " << f.status;
    cout << "\nDelay Minutes: " << f.delayMinutes;
    cout << "\nPriority Score: " << f.priorityScore;
    cout << "\n----------------------------\n";
}

// Main function.
int main() {
    FlightMaxHeap flights;

    flights.loadFromFile();

    int choice;

    while (true) {
        cout << "\n============== RUNWAY COMMAND ==============\n";
        cout << "1. Register Flight\n";
        cout << "2. View Next Flight\n";
        cout << "3. Clear Flight for Takeoff\n";
        cout << "4. Declare Emergency\n";
        cout << "5. Report Flight Delay\n";
        cout << "6. Display Departure Board\n";
        cout << "7. Exit\n";
        cout << "============================================\n";

        if (!readInt("Enter your choice: ", choice, 1, 7))
            break;

        if (choice == 7)
            break;

        if (choice == 1) {
            Flight f;

            if (!readInt("Enter Flight ID: ", f.flightID, 1, 2147483647) ||
                !readText("Enter Source Airport: ", f.source) ||
                !readText("Enter Destination Airport: ", f.destination) ||
                !readText("Enter Airline Name: ", f.airline) ||
                !readTime("Enter Departure Time (HH:MM): ", f.departureTime) ||
                !readTime("Enter Arrival Time (HH:MM): ", f.arrivalTime) ||
                !readDouble("Enter Flight Duration (hours): ", f.duration, 0.000001, 24) ||
                !readDouble("Enter Ticket Price (PKR): ", f.ticketPrice, 0, 1000000000))
                break;

            if (f.source == f.destination) {
                cout << "Source and destination cannot be the same!\n";
                continue;
            }

            if (!readStatus(f.status))
                break;

            if (f.status == "Scheduled") {
                f.delayMinutes = 0;
            }
            else {
                if (!readInt("Enter Delay Minutes (1-99): ",
                    f.delayMinutes, 1, MAX_DELAY))
                    break;
            }

            if (!validFlight(f)) {
                cout << "Invalid flight information. Flight not registered.\n";
            }
            else {
                flights.insert(f);
            }
        }
        else if (choice == 2) {
            flights.viewNext();
        }
        else if (choice == 3) {
            flights.clearForTakeoff();
        }
        else if (choice == 4) {
            int id;

            if (!readInt("Enter Flight ID: ", id, 1, 2147483647))
                break;

            flights.declareEmergency(id);
        }
        else if (choice == 5) {
            int id;
            int minutes;

            if (!readInt("Enter Flight ID: ", id, 1, 2147483647) ||
                !readInt("Enter Additional Delay Minutes: ", minutes, 1, 99,
                    "Rejected! Delay must be between 1 and 99 minutes. Try again.\n"))
                break;

            flights.reportDelay(id, minutes);
        }
        else if (choice == 6) {
            flights.displayBoard();
        }
    }

    flights.saveToFile();

    cout << "\nThank you for using Runway Command!\n";

    return 0;
}

