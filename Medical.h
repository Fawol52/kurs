#pragma once

#include <memory>
#include <string>
#include <vector>

class IValidatable {
public:
    virtual ~IValidatable() = default;
    virtual void validate() const = 0;
};

class Person : public IValidatable {
protected:
    std::string fullName;
public:
    explicit Person(const std::string& name);
    virtual ~Person() = default;
    const std::string& getFullName() const;
    virtual std::string getRole() const = 0;
};

class Patient : public Person {
public:
    int id;
    std::string birthDate;
    std::string phone;
    std::string address;

    Patient(int patientId, const std::string& name, const std::string& birth,
            const std::string& patientPhone, const std::string& patientAddress);
    std::string getRole() const override;
    void validate() const override;
};

class Visit : public IValidatable {
public:
    int id;
    int patientId;
    std::string doctorName;
    std::string visitDate;
    std::string complaints;
    std::string diagnosis;
    std::string treatment;
    std::string recommendations;

    Visit(int visitId, int ownerId, const std::string& doctor,
          const std::string& date, const std::string& patientComplaints,
          const std::string& patientDiagnosis, const std::string& patientTreatment,
          const std::string& patientRecommendations);
    void validate() const override;
};

class ClinicManager {
    friend class Patient;
    friend class Visit;
private:
    std::vector<std::shared_ptr<Patient>> patients;
    std::vector<Visit> visits;
    int nextPatientId;
    int nextVisitId;

    static bool validDate(const std::string& value);
    static void validateText(const std::string& value, const std::string& field);
public:
    ClinicManager();
    void load();
    void save() const;
    void addPatient(const std::string& name, const std::string& birth,
                    const std::string& phone, const std::string& address);
    void addVisit(int patientId, const std::string& doctor, const std::string& date,
                  const std::string& complaints, const std::string& diagnosis,
                  const std::string& treatment, const std::string& recommendations);
    const std::vector<std::shared_ptr<Patient>>& getPatients() const;
    std::vector<Visit> getPatientVisits(int patientId) const;
    const std::vector<Visit>& getVisits() const;
};
