# 🏥 Smart Emergency Hospital Recommendation System

A console-based C++ application that recommends the most suitable hospital for an emergency patient.

## ✨ Features
- Register a patient with age, required specialty, ICU need and severity level
- Check each hospital's eligibility based on specialty and available regular/ICU beds
- Calculate a recommendation score using distance, bed availability, data freshness and patient severity
- Rank hospitals from best to worst
- Warn the user when a hospital's bed information may be outdated
- Uses sample hospital data for demonstration

## 🧠 Concepts Used
- **Object-Oriented Programming:** encapsulation, inheritance, abstraction (pure virtual functions), runtime polymorphism
- Smart pointers (`shared_ptr`)
- STL `vector` and `sort` with a lambda function
- Input validation

## 🧮 Scoring Logic
| Factor | Effect on score |
|---|---|
| Starting score | 100 |
| Distance | −3 per km |
| Outdated data (older than 6 hours) | −25 |
| Available ICU beds (if ICU needed) | +2 per bed (max 5 beds) |
| Available regular beds | +1 per bed (max 10 beds) |
| High-severity patient + fresh data | +10 |

## 🏗️ Class Structure
```
Hospital (abstract)
├── GeneralHospital      → supports multiple departments
└── SpecializedHospital  → supports one specialization

Patient                  → stores patient information
RecommendationSystem     → stores hospitals, checks eligibility, ranks them
```

## ▶️ How to Run
```bash
g++ main.cpp -o main
./main
```

## 👩‍💻 Author
**Afia Tasnim** — CSE Student, Bangladesh University of Business & Technology (BUBT)
[LinkedIn](https://www.linkedin.com/in/afia-tasnim01)
