#include "Medical.h"

#include <algorithm>
#include <cerrno>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace {
std::string encode(const std::string& value) {
    std::string result;
    for (char c : value) {
        if (c == '%') result += "%25";
        else if (c == ';') result += "%3B";
        else if (c == '\n') result += "%0A";
        else if (c == '\r') result += "%0D";
        else result += c;
    }
    return result;
}

std::string decode(const std::string& value) {
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            const std::string code = value.substr(i, 3);
            if (code == "%25") { result += '%'; i += 2; continue; }
            if (code == "%3B") { result += ';'; i += 2; continue; }
            if (code == "%0A") { result += '\n'; i += 2; continue; }
            if (code == "%0D") { result += '\r'; i += 2; continue; }
        }
        result += value[i];
    }
    return result;
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ';')) fields.push_back(decode(field));
    if (!line.empty() && line.back() == ';') fields.emplace_back();
    return fields;
}

bool openExistingFile(const std::string& path, std::ifstream& file) {
    std::error_code error;
    const bool exists = std::filesystem::exists(path, error);
    if (error) throw std::runtime_error("Не удалось проверить файл: " + path);
    if (!exists) return false;
    file.open(path);
    if (!file.is_open()) throw std::runtime_error("Не удалось открыть файл для чтения: " + path);
    return true;
}

int parseId(const std::string& value) {
    std::size_t used = 0;
    int result = 0;
    try { result = std::stoi(value, &used); }
    catch (const std::exception&) { throw std::runtime_error("Некорректный идентификатор"); }
    if (used != value.size() || result <= 0) throw std::runtime_error("Некорректный идентификатор");
    return result;
}

bool isLeapYear(int year) {
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}
}

Person::Person(const std::string& name) : fullName(name) {}
const std::string& Person::getFullName() const { return fullName; }

Patient::Patient(int patientId, const std::string& name, const std::string& birth,
                 const std::string& patientPhone, const std::string& patientAddress)
    : Person(name), id(patientId), birthDate(birth), phone(patientPhone), address(patientAddress) {}

std::string Patient::getRole() const { return "Пациент"; }

void Patient::validate() const {
    ClinicManager::validateText(fullName, "ФИО");
    ClinicManager::validateText(birthDate, "Дата рождения");
    ClinicManager::validateText(phone, "Телефон");
    ClinicManager::validateText(address, "Адрес");
    if (!ClinicManager::validDate(birthDate)) throw std::runtime_error("Некорректная дата рождения (ожидается ГГГГ-ММ-ДД)");
}

Visit::Visit(int visitId, int ownerId, const std::string& doctor,
             const std::string& date, const std::string& patientComplaints,
             const std::string& patientDiagnosis, const std::string& patientTreatment,
             const std::string& patientRecommendations)
    : id(visitId), patientId(ownerId), doctorName(doctor), visitDate(date),
      complaints(patientComplaints), diagnosis(patientDiagnosis), treatment(patientTreatment),
      recommendations(patientRecommendations) {}

void Visit::validate() const {
    ClinicManager::validateText(doctorName, "Врач");
    ClinicManager::validateText(visitDate, "Дата приема");
    ClinicManager::validateText(complaints, "Жалобы");
    ClinicManager::validateText(diagnosis, "Диагноз");
    ClinicManager::validateText(treatment, "Лечение");
    ClinicManager::validateText(recommendations, "Рекомендации");
    if (!ClinicManager::validDate(visitDate)) throw std::runtime_error("Некорректная дата приема (ожидается ГГГГ-ММ-ДД)");
}

ClinicManager::ClinicManager() : nextPatientId(1), nextVisitId(1) {}

void ClinicManager::validateText(const std::string& value, const std::string& field) {
    if (value.empty()) throw std::runtime_error("Не заполнено поле: " + field);
    if (value.find('\0') != std::string::npos) throw std::runtime_error("Недопустимый символ в поле: " + field);
}

bool ClinicManager::validDate(const std::string& value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') return false;
    for (std::size_t i = 0; i < value.size(); ++i)
        if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9')) return false;

    const int year = (value[0] - '0') * 1000 + (value[1] - '0') * 100 + (value[2] - '0') * 10 + (value[3] - '0');
    const int month = (value[5] - '0') * 10 + (value[6] - '0');
    const int day = (value[8] - '0') * 10 + (value[9] - '0');
    if (year < 1 || month < 1 || month > 12 || day < 1) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    if (month == 2 && isLeapYear(year)) maxDay = 29;
    return day <= maxDay;
}

void ClinicManager::load() {
    // Загружаем данные во временные коллекции. Текущие данные не меняются,
    // пока оба файла не будут прочитаны и проверены.
    std::vector<std::shared_ptr<Patient>> loadedPatients;
    std::vector<Visit> loadedVisits;
    int loadedNextPatientId = 1;
    int loadedNextVisitId = 1;

    std::error_code error;
    const bool patientsExists = std::filesystem::exists("patients.txt", error);
    if (error) throw std::runtime_error("Не удалось проверить patients.txt");
    const bool visitsExists = std::filesystem::exists("visits.txt", error);
    if (error) throw std::runtime_error("Не удалось проверить visits.txt");
    if (!patientsExists || !visitsExists)
        throw std::runtime_error("Не найдены patients.txt и/или visits.txt. Поместите оба файла в рабочую папку программы.");

    {
        std::ifstream file("patients.txt");
        if (!file.is_open()) throw std::runtime_error("Не удалось открыть patients.txt");
        std::string line;
        int lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (line.empty()) continue;
            const auto fields = split(line);
            if (fields.size() != 5)
                throw std::runtime_error("Неверный формат patients.txt, строка " + std::to_string(lineNumber));
            auto patient = std::make_shared<Patient>(parseId(fields[0]), fields[1], fields[2], fields[3], fields[4]);
            patient->validate();
            const bool duplicate = std::any_of(loadedPatients.begin(), loadedPatients.end(),
                [&](const auto& item) { return item->id == patient->id; });
            if (duplicate) throw std::runtime_error("Повторяющийся ID пациента в patients.txt");
            loadedPatients.push_back(patient);
            loadedNextPatientId = (std::max)(loadedNextPatientId, patient->id + 1);
        }
        if (file.bad()) throw std::runtime_error("Ошибка чтения patients.txt");
    }

    {
        std::ifstream file("visits.txt");
        if (!file.is_open()) throw std::runtime_error("Не удалось открыть visits.txt");
        std::string line;
        int lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (line.empty()) continue;
            const auto fields = split(line);
            if (fields.size() != 8)
                throw std::runtime_error("Неверный формат visits.txt, строка " + std::to_string(lineNumber));
            Visit visit(parseId(fields[0]), parseId(fields[1]), fields[2], fields[3],
                        fields[4], fields[5], fields[6], fields[7]);
            visit.validate();
            const bool patientFound = std::any_of(loadedPatients.begin(), loadedPatients.end(),
                [&](const auto& item) { return item->id == visit.patientId; });
            if (!patientFound) throw std::runtime_error("В visits.txt есть прием для отсутствующего пациента");
            const bool duplicate = std::any_of(loadedVisits.begin(), loadedVisits.end(),
                [&](const Visit& item) { return item.id == visit.id; });
            if (duplicate) throw std::runtime_error("Повторяющийся ID приема в visits.txt");
            loadedVisits.push_back(visit);
            loadedNextVisitId = (std::max)(loadedNextVisitId, visit.id + 1);
        }
        if (file.bad()) throw std::runtime_error("Ошибка чтения visits.txt");
    }

    patients.swap(loadedPatients);
    visits.swap(loadedVisits);
    nextPatientId = loadedNextPatientId;
    nextVisitId = loadedNextVisitId;
}

void ClinicManager::save() const {
    {
        std::ofstream file("patients.txt", std::ios::trunc);
        if (!file.is_open()) throw std::runtime_error("Не удалось открыть patients.txt для записи");
        for (const auto& p : patients)
            file << p->id << ';' << encode(p->getFullName()) << ';' << encode(p->birthDate) << ';'
                 << encode(p->phone) << ';' << encode(p->address) << '\n';
        file.close();
        if (!file) throw std::runtime_error("Ошибка записи patients.txt");
    }
    {
        std::ofstream file("visits.txt", std::ios::trunc);
        if (!file.is_open()) throw std::runtime_error("Не удалось открыть visits.txt для записи");
        for (const auto& v : visits)
            file << v.id << ';' << v.patientId << ';' << encode(v.doctorName) << ';'
                 << encode(v.visitDate) << ';' << encode(v.complaints) << ';' << encode(v.diagnosis)
                 << ';' << encode(v.treatment) << ';' << encode(v.recommendations) << '\n';
        file.close();
        if (!file) throw std::runtime_error("Ошибка записи visits.txt");
    }
}

void ClinicManager::addPatient(const std::string& name, const std::string& birth,
                               const std::string& phone, const std::string& address) {
    auto patient = std::make_shared<Patient>(nextPatientId, name, birth, phone, address);
    patient->validate();
    for (const auto& p : patients)
        if (p->getFullName() == name && p->birthDate == birth) throw std::runtime_error("Такой пациент уже зарегистрирован");
    patients.push_back(patient);
    ++nextPatientId;
}

void ClinicManager::addVisit(int patientId, const std::string& doctor, const std::string& date,
                             const std::string& complaints, const std::string& diagnosis,
                             const std::string& treatment, const std::string& recommendations) {
    const bool found = std::any_of(patients.begin(), patients.end(), [&](const auto& p) { return p->id == patientId; });
    if (!found) throw std::runtime_error("Пациент не найден");
    Visit visit(nextVisitId, patientId, doctor, date, complaints, diagnosis, treatment, recommendations);
    visit.validate();
    visits.push_back(visit);
    ++nextVisitId;
}

const std::vector<std::shared_ptr<Patient>>& ClinicManager::getPatients() const { return patients; }

std::vector<Visit> ClinicManager::getPatientVisits(int patientId) const {
    std::vector<Visit> result;
    for (const auto& visit : visits) if (visit.patientId == patientId) result.push_back(visit);
    return result;
}

const std::vector<Visit>& ClinicManager::getVisits() const { return visits; }
