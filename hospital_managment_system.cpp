#include <iostream>
#include <string>
#include <fstream>
#include <stdexcept>
#include <limits>       
using namespace std;


//  UTILITY — safely flush cin after a bad/partial read

void clearCin() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}



// ABSTRACT BASE CLASS — Person
// Pure virtual methods make this an abstract class (cannot be
// instantiated directly — a core OOP principle).

class Person {
protected:
    string name;
    int    age;
    string gender;

public:
    Person() : age(0) {}
    Person(string n, int a, string g) : name(n), age(a), gender(g) {}

    virtual void   display() const = 0;   // pure virtual
    virtual string getRole() const = 0;   // pure virtual

    string getName()   const { return name; }
    int    getAge()    const { return age; }
    string getGender() const { return gender; }

    virtual ~Person() {}
};



// BILL CLASS
// Encapsulation: all fields private, validated via setDetails.
// Operator overloading: operator+ merges two bills.

class Bill {
private:
    float consultationFee;
    float medicineCost;
    float roomCharges;
    int   daysAdmitted;

public:
    Bill() : consultationFee(0), medicineCost(0), roomCharges(0), daysAdmitted(0) {}

    // validates ALL values before touching any field — no partial state on exception
    void setDetails(float consult, float medicine, int days) {
        if (consult < 0)
            throw invalid_argument("Consultation fee cannot be negative.");
        if (medicine < 0)
            throw invalid_argument("Medicine cost cannot be negative.");
        if (days <= 0)
            throw invalid_argument("Days admitted must be at least 1.");

        consultationFee = consult;
        medicineCost    = medicine;
        daysAdmitted    = days;
        roomCharges     = days * 500.0f;   // Rs. 500 / day fixed room rate
    }

    float getTotal() const {
        return consultationFee + medicineCost + roomCharges;
    }

    void display() const {
        cout << "  --- Bill Summary ---\n";
        cout << "  Consultation Fee : Rs. " << consultationFee << "\n";
        cout << "  Medicine Cost    : Rs. " << medicineCost    << "\n";
        cout << "  Room Charges     : Rs. " << roomCharges
             << " (" << daysAdmitted << " day(s) @ Rs.500/day)\n";
        cout << "  --------------------\n";
        cout << "  Total Amount     : Rs. " << getTotal() << "\n\n";
    }

    // Operator overloading — combine bills for re-admission scenarios
    Bill operator+(const Bill& other) const {
        Bill result;
        result.consultationFee = consultationFee + other.consultationFee;
        result.medicineCost    = medicineCost    + other.medicineCost;
        result.daysAdmitted    = daysAdmitted    + other.daysAdmitted;
        result.roomCharges     = result.daysAdmitted * 500.0f;
        return result;
    }

    void saveToFile(ofstream& out) const {
        out << consultationFee << " " << medicineCost << " " << daysAdmitted << "\n";
    }

    void loadFromFile(ifstream& in) {
        in >> consultationFee >> medicineCost >> daysAdmitted;
        roomCharges = daysAdmitted * 500.0f;
    }
};



// DOCTOR CLASS — Inherits Person
// Static member: doctorCounter tracks total doctors ever added.

class Doctor : public Person {
private:
    static int doctorCounter;
    int        docID;
    string     specialization;
    string     availability;    // e.g., "Mon-Fri"

public:
    Doctor() : docID(0) {}

    // Normal constructor — used when registering a new doctor
    Doctor(string n, int a, string g, string spec, string avail)
        : Person(n, a, g), specialization(spec), availability(avail) {
        docID = ++doctorCounter;
    }

    void display() const override {
        cout << "Doctor ID      : " << docID          << "\n";
        cout << "Name           : Dr. " << name       << "\n";
        cout << "Age            : " << age            << "\n";
        cout << "Gender         : " << gender         << "\n";
        cout << "Specialization : " << specialization << "\n";
        cout << "Availability   : " << availability   << "\n\n";
    }

    string getRole()           const override { return "Doctor"; }
    int    getID()             const { return docID; }
    string getSpecialization() const { return specialization; }

    static int  getTotalDoctors()     { return doctorCounter; }
    static void restoreCounter(int n) { if (n > doctorCounter) doctorCounter = n; }

    void saveToFile(ofstream& out) const {
        out << docID << " " << name << " " << age << " " << gender << " "
            << specialization << " " << availability << "\n";
    }

    // Load without triggering constructor's ++doctorCounter
    void loadFromFile(ifstream& in) {
        in >> docID >> name >> age >> gender >> specialization >> availability;
        Doctor::restoreCounter(docID);   // keep static counter in sync
    }
};
int Doctor::doctorCounter = 0;



// APPOINTMENT CLASS — Association between Patient and Doctor

class Appointment {
private:
    int    patientID;
    int    doctorID;
    string date;
    string time;
    string reason;

public:
    Appointment() : patientID(0), doctorID(0) {}
    Appointment(int pid, int did, string d, string t, string r)
        : patientID(pid), doctorID(did), date(d), time(t), reason(r) {}

    void display() const {
        cout << "  Patient ID : " << patientID << "\n";
        cout << "  Doctor ID  : " << doctorID  << "\n";
        cout << "  Date       : " << date      << "\n";
        cout << "  Time       : " << time      << "\n";
        cout << "  Reason     : " << reason    << "\n\n";
    }

    int getPatientID() const { return patientID; }
    int getDoctorID()  const { return doctorID;  }

    void saveToFile(ofstream& out) const {
        out << patientID << " " << doctorID << " "
            << date << " " << time << " " << reason << "\n";
    }

    void loadFromFile(ifstream& in) {
        in >> patientID >> doctorID >> date >> time >> reason;
    }
};



// PATIENT CLASS — Inherits Person
// Static counter: auto-increments IDs.
// Operator ==: compares patients by ID.
// Friend function: grants updatePatientDetails access to privates.
//
// ID is only assigned at the END of input(), after ALL validations
// pass — so a thrown exception never wastes an ID.

class Patient : public Person {
private:
    static int patientCounter;
    int         ID;
    string      diagnosis;
    bool        isAdmitted;
    Bill        bill;

public:
    Patient() : ID(0), diagnosis(""), isAdmitted(false) {}

    void input() {
        // Collect all data into temps first
        string tmpName, tmpGender, tmpDiagnosis;
        int    tmpAge;
        float  tmpConsult, tmpMedicine;
        int    tmpDays;

        cout << "Enter Name       : "; cin >> tmpName;
        cout << "Enter Age        : "; cin >> tmpAge;
        if (tmpAge <= 0 || tmpAge > 150)
            throw out_of_range("Age must be between 1 and 150.");

        cout << "Enter Gender     : "; cin >> tmpGender;
        cout << "Enter Diagnosis  : "; cin >> tmpDiagnosis;
        cout << "Consultation Fee : Rs. "; cin >> tmpConsult;
        cout << "Medicine Cost    : Rs. "; cin >> tmpMedicine;
        cout << "Days Admitted    : ";     cin >> tmpDays;

        // bill.setDetails validates and may throw — no ID assigned yet
        bill.setDetails(tmpConsult, tmpMedicine, tmpDays);

        // All validations passed: commit to object
        ID         = ++patientCounter;
        name       = tmpName;
        age        = tmpAge;
        gender     = tmpGender;
        diagnosis  = tmpDiagnosis;
        isAdmitted = true;
    }

    void display() const override {
        cout << "Patient ID  : " << ID                                        << "\n";
        cout << "Name        : " << name                                      << "\n";
        cout << "Age         : " << age                                       << "\n";
        cout << "Gender      : " << gender                                    << "\n";
        cout << "Diagnosis   : " << diagnosis                                 << "\n";
        cout << "Status      : " << (isAdmitted ? "Admitted" : "Discharged") << "\n";
        bill.display();
    }

    string getRole()            const override { return "Patient"; }
    int    getID()              const { return ID; }
    bool   getAdmissionStatus() const { return isAdmitted; }
    string getDiagnosis()       const { return diagnosis; }
    Bill&  getBill()                  { return bill; }

    void updateAdmission(bool status) { isAdmitted = status; }

    // Operator overloading — compare two patients by ID
    bool operator==(const Patient& other) const { return ID == other.ID; }

    void saveToFile(ofstream& out) const {
        out << ID << " " << name << " " << age << " " << gender << " "
            << diagnosis << " " << isAdmitted << "\n";
        bill.saveToFile(out);
    }

    void loadFromFile(ifstream& in) {
        in >> ID >> name >> age >> gender >> diagnosis >> isAdmitted;
        bill.loadFromFile(in);
        if (ID > patientCounter) patientCounter = ID;
    }

    static int getTotalPatients() { return patientCounter; }

    friend void updatePatientDetails(Patient& p);
};
int Patient::patientCounter = 0;


// Friend function — can access private members of Patient directly

void updatePatientDetails(Patient& p) {
    cout << "\n  1. Name\n  2. Age\n  3. Gender\n  4. Diagnosis\n"
            "  5. Admission Status\n  6. Update Bill\n";
    cout << "  Enter choice: ";
    int choice; cin >> choice;
    cout << "\n";

    switch (choice) {
        case 1:
            cout << "New Name      : "; cin >> p.name;
            break;

        case 2: {
            int newAge;
            cout << "New Age       : "; cin >> newAge;
            if (newAge <= 0 || newAge > 150)
                throw out_of_range("Age must be between 1 and 150.");
            p.age = newAge;
            break;
        }

        case 3:
            cout << "New Gender    : "; cin >> p.gender;
            break;

        case 4:
            cout << "New Diagnosis : "; cin >> p.diagnosis;
            break;

        case 5: {
            int s;
            cout << "1 = Admitted, 0 = Discharged: "; cin >> s;
            if (s != 0 && s != 1) throw invalid_argument("Enter 0 or 1 only.");
            p.isAdmitted = (s == 1);
            break;
        }

        case 6: {
            // Temps ensure bill is unchanged if validation fails
            float c, m; int d;
            cout << "New Consultation Fee : Rs. "; cin >> c;
            cout << "New Medicine Cost    : Rs. "; cin >> m;
            cout << "New Days Admitted    : ";      cin >> d;
            p.bill.setDetails(c, m, d);   // throws on invalid — bill unchanged
            break;
        }

        default:
            cout << "Invalid choice.\n";
    }
}



// HOSPITAL CLASS — Manages all entities via composition

class Hospital {
private:
    Patient     patients[100];
    Doctor      doctors[20];
    Appointment appointments[200];
    int         patientCount, doctorCount, appointmentCount;

public:
    Hospital() : patientCount(0), doctorCount(0), appointmentCount(0) {}

    // ---- Patient Operations ----

    void addPatient() {
        if (patientCount >= 100) { cout << "Hospital is full!\n"; return; }
        try {
            patients[patientCount].input();
            patientCount++;
            cout << "\nPatient registered successfully! "
                 << "ID: " << patients[patientCount - 1].getID() << "\n";
        } catch (exception& e) {
            clearCin();   // flush leftover tokens so future reads aren't corrupted
            cout << "Registration failed -- " << e.what() << "\n";
        }
    }

    void displayAllPatients() const {
        if (patientCount == 0) { cout << "No patients on record.\n"; return; }
        cout << "\n========== ALL PATIENTS ==========\n";
        for (int i = 0; i < patientCount; i++) patients[i].display();
    }

    void searchPatient() const {
        int id; cout << "Enter Patient ID: "; cin >> id;
        for (int i = 0; i < patientCount; i++) {
            if (patients[i].getID() == id) {
                cout << "\n"; patients[i].display(); return;
            }
        }
        cout << "Patient ID " << id << " not found.\n";
    }

    void updatePatient() {
        int id; cout << "Enter Patient ID: "; cin >> id;
        for (int i = 0; i < patientCount; i++) {
            if (patients[i].getID() == id) {
                try {
                    updatePatientDetails(patients[i]);
                    cout << "Updated successfully!\n";
                } catch (exception& e) {
                    clearCin();
                    cout << "Update failed -- " << e.what() << "\n";
                }
                return;
            }
        }
        cout << "Patient not found.\n";
    }

    void changeAdmission() {
        int id; cout << "Enter Patient ID: "; cin >> id;
        for (int i = 0; i < patientCount; i++) {
            if (patients[i].getID() == id) {
                int s;
                cout << "1 = Admitted, 0 = Discharged: "; cin >> s;
                if (s != 0 && s != 1) { cout << "Invalid. Enter 0 or 1.\n"; return; }
                patients[i].updateAdmission(s == 1);
                cout << "Status updated to: "
                     << (s == 1 ? "Admitted" : "Discharged") << "\n";
                return;
            }
        }
        cout << "Patient not found.\n";
    }

    // ---- Doctor Operations ----

    void addDoctor() {
        if (doctorCount >= 20) { cout << "Doctor limit reached!\n"; return; }
        string n, g, spec, avail;
        int    a;

        try {
            cout << "Name           : "; cin >> n;
            cout << "Age            : "; cin >> a;
            if (a <= 0 || a > 100)
                throw out_of_range("Doctor age must be between 1 and 100.");
            cout << "Gender         : "; cin >> g;
            cout << "Specialization : "; cin >> spec;
            cout << "Availability   : "; cin >> avail;

            doctors[doctorCount++] = Doctor(n, a, g, spec, avail);
            cout << "Doctor registered! ID: " << doctors[doctorCount - 1].getID() << "\n";
        } catch (exception& e) {
            clearCin();
            cout << "Registration failed -- " << e.what() << "\n";
        }
    }

    void displayAllDoctors() const {
        if (doctorCount == 0) { cout << "No doctors registered.\n"; return; }
        cout << "\n========== ALL DOCTORS ==========\n";
        for (int i = 0; i < doctorCount; i++) doctors[i].display();
    }

    // ---- Appointment Operations ----

    void bookAppointment() {
        if (appointmentCount >= 200) { cout << "Appointment limit reached!\n"; return; }
        int    pid, did;
        string date, time, reason;

        cout << "Patient ID        : "; cin >> pid;
        cout << "Doctor ID         : "; cin >> did;
        cout << "Date (DD/MM/YYYY) : "; cin >> date;
        cout << "Time (HH:MM)      : "; cin >> time;
        cout << "Reason            : "; cin >> reason;

        bool pFound = false, dFound = false;
        for (int i = 0; i < patientCount; i++)
            if (patients[i].getID() == pid) { pFound = true; break; }
        for (int i = 0; i < doctorCount; i++)
            if (doctors[i].getID() == did)  { dFound = true; break; }

        if (!pFound) { cout << "Patient ID " << pid << " not found.\n"; return; }
        if (!dFound) { cout << "Doctor ID "  << did << " not found.\n"; return; }

        appointments[appointmentCount++] = Appointment(pid, did, date, time, reason);
        cout << "Appointment booked successfully!\n";
    }

    void viewAppointments() const {
        if (appointmentCount == 0) { cout << "No appointments scheduled.\n"; return; }
        cout << "\n========== ALL APPOINTMENTS ==========\n";
        for (int i = 0; i < appointmentCount; i++) {
            cout << "Appointment #" << (i + 1) << "\n";
            appointments[i].display();
        }
    }

    // New feature: appointments filtered by patient ID
    void viewPatientAppointments() const {
        int pid; cout << "Enter Patient ID: "; cin >> pid;
        bool found = false;
        cout << "\n";
        for (int i = 0; i < appointmentCount; i++) {
            if (appointments[i].getPatientID() == pid) {
                appointments[i].display();
                found = true;
            }
        }
        if (!found) cout << "No appointments found for Patient ID " << pid << ".\n";
    }

    // Statistics 

    void showStatistics() const {
        int admitted = 0, discharged = 0;
        for (int i = 0; i < patientCount; i++) {
            if (patients[i].getAdmissionStatus()) admitted++;
            else discharged++;
        }
        cout << "\n========== HOSPITAL STATISTICS ==========\n";
        cout << "Total Patients Registered : " << Patient::getTotalPatients() << "\n";
        cout << "Currently Admitted        : " << admitted                    << "\n";
        cout << "Discharged                : " << discharged                  << "\n";
        cout << "Total Doctors Registered  : " << Doctor::getTotalDoctors()   << "\n";
        cout << "Total Appointments Booked : " << appointmentCount            << "\n\n";
    }

    // File I/O — now saves ALL three entities

    void saveData() const {
        ofstream out("hospital_data.txt");
        if (!out) { cout << "Error: Could not open file.\n"; return; }

        out << patientCount << "\n";
        for (int i = 0; i < patientCount; i++) patients[i].saveToFile(out);

        out << doctorCount << "\n";
        for (int i = 0; i < doctorCount; i++) doctors[i].saveToFile(out);

        out << appointmentCount << "\n";
        for (int i = 0; i < appointmentCount; i++) appointments[i].saveToFile(out);

        out.close();
        cout << "Data saved to hospital_data.txt\n";
    }

    void loadData() {
        ifstream in("hospital_data.txt");
        if (!in) { cout << "No saved data found. Starting fresh.\n"; return; }

        in >> patientCount;
        for (int i = 0; i < patientCount; i++) patients[i].loadFromFile(in);

        in >> doctorCount;
        for (int i = 0; i < doctorCount; i++) doctors[i].loadFromFile(in);

        in >> appointmentCount;
        for (int i = 0; i < appointmentCount; i++) appointments[i].loadFromFile(in);

        in.close();
        cout << "Session restored: "
             << patientCount     << " patient(s), "
             << doctorCount      << " doctor(s), "
             << appointmentCount << " appointment(s).\n";
    }
};


// MAIN

int main() {
    Hospital h;
    h.loadData();

    int choice, cont = 1;

    cout << "\n+======================================+\n";
    cout <<   "|    HOSPITAL MANAGEMENT SYSTEM        |\n";
    cout <<   "+======================================+\n";

    while (cont) {
        cout << "\n---------- PATIENT ----------\n";
        cout << " 1. Add Patient\n";
        cout << " 2. Display All Patients\n";
        cout << " 3. Search Patient by ID\n";
        cout << " 4. Update Patient Details\n";
        cout << " 5. Change Admission Status\n";

        cout << "\n---------- DOCTOR -----------\n";
        cout << " 6. Register Doctor\n";
        cout << " 7. Display All Doctors\n";

        cout << "\n---------- APPOINTMENT ------\n";
        cout << " 8. Book Appointment\n";
        cout << " 9. View All Appointments\n";
        cout << "10. View Patient Appointments\n";

        cout << "\n---------- SYSTEM ----------\n";
        cout << "11. Hospital Statistics\n";
        cout << "12. Save Data\n";

        cout << "\nEnter choice: ";
        cin >> choice;
        cout << "\n";

        switch (choice) {
            case 1:  h.addPatient();               break;
            case 2:  h.displayAllPatients();       break;
            case 3:  h.searchPatient();            break;
            case 4:  h.updatePatient();            break;
            case 5:  h.changeAdmission();          break;
            case 6:  h.addDoctor();                break;
            case 7:  h.displayAllDoctors();        break;
            case 8:  h.bookAppointment();          break;
            case 9:  h.viewAppointments();         break;
            case 10: h.viewPatientAppointments();  break;
            case 11: h.showStatistics();           break;
            case 12: h.saveData();                 break;
            default: cout << "Invalid choice!\n";
        }

        cout << "\nContinue? (1 = Yes  |  0 = Exit): ";
        cin >> cont;
    }

    h.saveData();
    cout << "\nData saved. Goodbye!\n";
    return 0;
}