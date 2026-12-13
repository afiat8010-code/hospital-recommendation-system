/*
 * =====================================================================
 *  Smart Emergency Hospital Recommendation System
 * =====================================================================
 *  Author      : Afia Tasnim (CSE, BUBT)
 *  Language    : C++ (C++14 or later)
 *
 *  Description :
 *      Recommends the most suitable hospital for an emergency patient.
 *      Each hospital is checked for the required specialty and bed
 *      type (ICU / regular). Eligible hospitals receive a score based
 *      on distance, bed availability, data freshness and patient
 *      severity, and are then ranked from best to worst.
 *
 *  OOP concepts used:
 *      - Encapsulation  : private / protected data with getter functions
 *      - Abstraction    : Hospital is an abstract class (pure virtual)
 *      - Inheritance    : GeneralHospital, SpecializedHospital
 *      - Polymorphism   : virtual functions called through Hospital*
 *
 *  Note: Hospital data in main() is sample data for demonstration.
 *
 *  How to run:
 *      g++ main.cpp -o main
 *      ./main
 * =====================================================================
 */

#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <iomanip>
#include <algorithm>
#include <limits>

using namespace std;

// ---------------------------------------------------------------------
// Constants used in the scoring logic
// ---------------------------------------------------------------------
const int    FRESH_DATA_LIMIT_HOURS = 6;     // data older than this is "outdated"
const double BASE_SCORE             = 100.0;
const double DISTANCE_PENALTY       = 3.0;   // minus per km
const double OUTDATED_PENALTY       = 25.0;
const double ICU_BED_BONUS          = 2.0;   // plus per ICU bed (max 5 beds)
const double REGULAR_BED_BONUS      = 1.0;   // plus per regular bed (max 10 beds)
const double HIGH_SEVERITY_BONUS    = 10.0;

// =====================================================================
// Patient Class
// =====================================================================
class Patient
{
private:
    string name;
    int    age;
    string requiredSpecialty;
    bool   needsICU;
    int    severity;   // 1 = Low, 2 = Medium, 3 = High

public:
    Patient(const string &patientName,
            int patientAge,
            const string &specialty,
            bool icuRequired,
            int patientSeverity)
        : name(patientName),
          age(patientAge),
          requiredSpecialty(specialty),
          needsICU(icuRequired),
          severity(patientSeverity)
    {
    }

    // ----- Getters -----
    string getName() const              { return name; }
    int    getAge() const               { return age; }
    string getRequiredSpecialty() const { return requiredSpecialty; }
    bool   getNeedsICU() const          { return needsICU; }
    int    getSeverity() const          { return severity; }

    string getSeverityText() const
    {
        if (severity == 1) return "Low";
        if (severity == 2) return "Medium";
        return "High";
    }

    void display() const
    {
        cout << "\n------------- Patient Information -------------\n";
        cout << "Name                : " << name << '\n';
        cout << "Age                 : " << age << '\n';
        cout << "Required specialty  : " << requiredSpecialty << '\n';
        cout << "ICU required        : " << (needsICU ? "Yes" : "No") << '\n';
        cout << "Severity            : " << getSeverityText() << '\n';
        cout << "-----------------------------------------------\n";
    }
};

// =====================================================================
// Abstract Hospital Class (Base Class)
// =====================================================================
class Hospital
{
protected:
    string name;
    string location;
    int    regularBeds;
    int    icuBeds;
    int    dataAgeHours;   // how many hours ago the data was updated
    double distanceKm;

public:
    Hospital(const string &hospitalName,
             const string &hospitalLocation,
             int availableRegularBeds,
             int availableICUBeds,
             int informationAgeHours,
             double distance)
        : name(hospitalName),
          location(hospitalLocation),
          regularBeds(availableRegularBeds),
          icuBeds(availableICUBeds),
          dataAgeHours(informationAgeHours),
          distanceKm(distance)
    {
    }

    virtual ~Hospital() = default;

    // ----- Pure virtual functions (make Hospital an abstract class) -----
    virtual string getType() const = 0;
    virtual bool   supportsSpecialty(const string &specialty) const = 0;
    virtual void   displaySpecialties() const = 0;

    // ----- Getters -----
    string getName() const       { return name; }
    double getDistanceKm() const { return distanceKm; }

    // Data is "fresh" if it was updated within the last 6 hours
    bool isDataFresh() const
    {
        return dataAgeHours <= FRESH_DATA_LIMIT_HOURS;
    }

    // Checks whether the hospital has the type of bed the patient needs
    bool hasRequiredBed(const Patient &patient) const
    {
        if (patient.getNeedsICU())
            return icuBeds > 0;

        return regularBeds > 0;
    }

    // A hospital is eligible if it has the specialty AND the required bed
    bool isEligible(const Patient &patient) const
    {
        return supportsSpecialty(patient.getRequiredSpecialty()) &&
               hasRequiredBed(patient);
    }

    // Calculates a score for this hospital (higher = better)
    double calculateRecommendationScore(const Patient &patient) const
    {
        if (!isEligible(patient))
            return -1.0;

        double score = BASE_SCORE;

        // 1. Closer hospitals get higher scores
        score -= distanceKm * DISTANCE_PENALTY;

        // 2. Outdated information gets a penalty
        if (!isDataFresh())
            score -= OUTDATED_PENALTY;

        // 3. More available beds slightly improve the score
        if (patient.getNeedsICU())
            score += min(icuBeds, 5) * ICU_BED_BONUS;
        else
            score += min(regularBeds, 10) * REGULAR_BED_BONUS;

        // 4. Fresh data matters more for high-severity patients
        if (patient.getSeverity() == 3 && isDataFresh())
            score += HIGH_SEVERITY_BONUS;

        return score;
    }

    void displayBasicInfo() const
    {
        cout << "\nHospital Name       : " << name << '\n';
        cout << "Hospital Type       : " << getType() << '\n';
        cout << "Location            : " << location << '\n';
        cout << "Distance            : " << distanceKm << " km\n";
        cout << "Regular beds        : " << regularBeds << '\n';
        cout << "ICU beds            : " << icuBeds << '\n';
        cout << "Data age            : " << dataAgeHours << " hour(s)\n";

        cout << "Data status         : "
             << (isDataFresh() ? "Fresh" : "WARNING - Data may be outdated")
             << '\n';

        cout << "Specialties         : ";
        displaySpecialties();
        cout << '\n';
    }
};

// =====================================================================
// GeneralHospital Class (Derived Class)
// Supports multiple departments
// =====================================================================
class GeneralHospital : public Hospital
{
private:
    vector<string> departments;

public:
    GeneralHospital(const string &hospitalName,
                    const string &hospitalLocation,
                    int availableRegularBeds,
                    int availableICUBeds,
                    int informationAgeHours,
                    double distance,
                    const vector<string> &supportedDepartments)
        : Hospital(hospitalName, hospitalLocation,
                   availableRegularBeds, availableICUBeds,
                   informationAgeHours, distance),
          departments(supportedDepartments)
    {
    }

    string getType() const override
    {
        return "General Hospital";
    }

    // Searches the department list for the required specialty
    bool supportsSpecialty(const string &specialty) const override
    {
        return find(departments.begin(), departments.end(), specialty)
               != departments.end();
    }

    void displaySpecialties() const override
    {
        for (size_t i = 0; i < departments.size(); i++)
        {
            cout << departments[i];
            if (i + 1 < departments.size())
                cout << ", ";
        }
    }
};

// =====================================================================
// SpecializedHospital Class (Derived Class)
// Supports only one specialization
// =====================================================================
class SpecializedHospital : public Hospital
{
private:
    string specialization;

public:
    SpecializedHospital(const string &hospitalName,
                        const string &hospitalLocation,
                        int availableRegularBeds,
                        int availableICUBeds,
                        int informationAgeHours,
                        double distance,
                        const string &mainSpecialization)
        : Hospital(hospitalName, hospitalLocation,
                   availableRegularBeds, availableICUBeds,
                   informationAgeHours, distance),
          specialization(mainSpecialization)
    {
    }

    string getType() const override
    {
        return "Specialized Hospital";
    }

    bool supportsSpecialty(const string &specialty) const override
    {
        return specialization == specialty;
    }

    void displaySpecialties() const override
    {
        cout << specialization;
    }
};

// =====================================================================
// RecommendationSystem Class
// Stores all hospitals and finds the best one for a patient
// =====================================================================
class RecommendationSystem
{
private:
    vector<shared_ptr<Hospital>> hospitals;

public:
    void addHospital(const shared_ptr<Hospital> &hospital)
    {
        hospitals.push_back(hospital);
    }

    void showAllHospitals() const
    {
        cout << "\n============== Available Hospitals ==============\n";

        for (const auto &hospital : hospitals)
        {
            hospital->displayBasicInfo();
            cout << "-------------------------------------------------\n";
        }
    }

    void recommendHospital(const Patient &patient) const
    {
        // Stores an eligible hospital together with its score
        struct Result
        {
            shared_ptr<Hospital> hospital;
            double score;
        };

        vector<Result> eligibleHospitals;

        // ---------- Step 1: Check eligibility of every hospital ----------
        cout << "\n============== Eligibility Checking ==============\n";

        for (const auto &hospital : hospitals)
        {
            cout << left << setw(30) << hospital->getName();

            if (!hospital->supportsSpecialty(patient.getRequiredSpecialty()))
            {
                cout << "Not eligible - Specialty unavailable\n";
                continue;
            }

            if (!hospital->hasRequiredBed(patient))
            {
                cout << "Not eligible - Required bed unavailable\n";
                continue;
            }

            double score = hospital->calculateRecommendationScore(patient);
            eligibleHospitals.push_back({hospital, score});

            cout << "Eligible";
            if (!hospital->isDataFresh())
                cout << " [WARNING: Information may be outdated]";
            cout << '\n';
        }

        if (eligibleHospitals.empty())
        {
            cout << "\nNo eligible hospital was found for this patient.\n";
            return;
        }

        // ---------- Step 2: Sort hospitals by score (highest first) ----------
        sort(eligibleHospitals.begin(), eligibleHospitals.end(),
             [](const Result &first, const Result &second)
             {
                 return first.score > second.score;
             });

        // ---------- Step 3: Show the ranked list ----------
        cout << "\n============= Ranked Recommendations =============\n";

        for (size_t i = 0; i < eligibleHospitals.size(); i++)
        {
            const auto &hospital = eligibleHospitals[i].hospital;

            cout << fixed << setprecision(2);
            cout << i + 1 << ". " << hospital->getName()
                 << " | Distance: " << hospital->getDistanceKm() << " km"
                 << " | Score: " << eligibleHospitals[i].score;

            if (!hospital->isDataFresh())
                cout << " | Data warning";

            cout << '\n';
        }

        // ---------- Step 4: Show the best hospital ----------
        const auto &bestHospital = eligibleHospitals.front().hospital;

        cout << "\n>> Recommended Hospital: " << bestHospital->getName() << '\n';
        cout << "   Reason: It satisfies the specialty and bed requirements\n"
             << "           and has the highest recommendation score.\n";

        if (!bestHospital->isDataFresh())
        {
            cout << "   Important warning: Confirm current bed availability\n"
                 << "   before transferring the patient.\n";
        }
    }
};

// =====================================================================
// Helper Function: reads an integer within a valid range
// =====================================================================
int readInteger(const string &prompt, int minimum, int maximum)
{
    int value;

    while (true)
    {
        cout << prompt;

        if (cin >> value && value >= minimum && value <= maximum)
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Invalid input. Enter a value from "
             << minimum << " to " << maximum << ".\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// =====================================================================
// Helper Function: lets the user choose a medical specialty
// =====================================================================
string selectSpecialty()
{
    cout << "\nSelect required specialty:\n";
    cout << "1. Cardiology\n";
    cout << "2. Neurology\n";
    cout << "3. Orthopedics\n";
    cout << "4. General Medicine\n";

    int choice = readInteger("Enter choice: ", 1, 4);

    switch (choice)
    {
        case 1:  return "Cardiology";
        case 2:  return "Neurology";
        case 3:  return "Orthopedics";
        default: return "General Medicine";
    }
}

// =====================================================================
// Main Function
// =====================================================================
int main()
{
    RecommendationSystem system;

    // ----- Sample hospital data -----
    // Parameters: name, location, regular beds, ICU beds,
    //             data age (hours), distance (km), specialty/specialties

    system.addHospital(make_shared<GeneralHospital>(
        "City General Hospital", "Central Dhaka", 12, 3, 2, 5.0,
        vector<string>{"Cardiology", "Orthopedics", "General Medicine"}));

    system.addHospital(make_shared<SpecializedHospital>(
        "National Heart Institute", "North Dhaka", 8, 4, 1, 8.0,
        "Cardiology"));

    system.addHospital(make_shared<SpecializedHospital>(
        "Neuro Care Center", "East Dhaka", 6, 2, 3, 6.5,
        "Neurology"));

    // This hospital has outdated information (10 hours old)
    system.addHospital(make_shared<GeneralHospital>(
        "Community Medical Center", "South Dhaka", 10, 1, 10, 4.0,
        vector<string>{"Neurology", "General Medicine"}));

    // ----- Main menu -----
    while (true)
    {
        cout << "\n================================================\n";
        cout << "  SMART EMERGENCY HOSPITAL RECOMMENDATION SYSTEM\n";
        cout << "================================================\n";
        cout << "1. Show all hospitals\n";
        cout << "2. Register patient and recommend hospital\n";
        cout << "3. Exit\n";

        int menuChoice = readInteger("Enter your choice: ", 1, 3);

        if (menuChoice == 1)
        {
            system.showAllHospitals();
        }
        else if (menuChoice == 2)
        {
            string patientName;

            cout << "\nEnter patient name: ";
            getline(cin, patientName);

            int patientAge = readInteger("Enter patient age: ", 1, 120);
            string specialty = selectSpecialty();

            int icuChoice = readInteger(
                "Does the patient need ICU? (1 = Yes, 2 = No): ", 1, 2);

            int severity = readInteger(
                "Select severity (1 = Low, 2 = Medium, 3 = High): ", 1, 3);

            Patient patient(patientName, patientAge, specialty,
                            icuChoice == 1, severity);

            patient.display();
            system.recommendHospital(patient);
        }
        else
        {
            cout << "\nProgram closed. Stay safe!\n";
            break;
        }
    }

    return 0;
}
