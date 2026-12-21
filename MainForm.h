#pragma once

#include "Medical.h"
#include <string>
#include <exception>
#include <stdexcept>
#include <map>
#include <utility>

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

namespace MedicalApp {

public ref class MainForm : public Form {
private:
    ClinicManager* manager;
    DataGridView^ patientsGrid;
    DataGridView^ visitsGrid;
    TextBox^ nameBox;
    TextBox^ birthBox;
    TextBox^ phoneBox;
    TextBox^ addressBox;
    TextBox^ doctorBox;
    TextBox^ dateBox;
    TextBox^ complaintsBox;
    TextBox^ diagnosisBox;
    TextBox^ treatmentBox;
    TextBox^ recommendationsBox;

    String^ fromUtf8(const std::string& value) {
        array<System::Byte>^ bytes =
            gcnew array<System::Byte>(static_cast<int>(value.size()));

        for (int i = 0; i < bytes->Length; ++i) {
            bytes[i] = static_cast<System::Byte>(
                static_cast<unsigned char>(value[i]));
        }

        return System::Text::Encoding::UTF8->GetString(bytes);
    }

    std::string toUtf8(String^ value) {
        if (value == nullptr)
            return "";

        array<System::Byte>^ bytes =
            System::Text::Encoding::UTF8->GetBytes(value->Trim());

        std::string result;
        result.resize(bytes->Length);

        for (int i = 0; i < bytes->Length; ++i)
            result[i] = static_cast<char>(bytes[i]);

        return result;
    }

    void addLabel(String^ caption, int x, int y, int width) {
        Label^ label = gcnew Label();
        label->Text = caption;
        label->Left = x;
        label->Top = y;
        label->Width = width;
        label->Height = 22;
        Controls->Add(label);
    }

    TextBox^ addTextBox(int x, int y, int width) {
        TextBox^ box = gcnew TextBox();
        box->Left = x;
        box->Top = y;
        box->Width = width;
        Controls->Add(box);
        return box;
    }

    void refreshVisits() {
        visitsGrid->Rows->Clear();

        if (patientsGrid->CurrentRow == nullptr)
            return;

        int id = Convert::ToInt32(
            patientsGrid->CurrentRow->Cells[0]->Value
        );

        for (const auto& v : manager->getPatientVisits(id)) {
            visitsGrid->Rows->Add(
                v.id,
                fromUtf8(v.visitDate),
                fromUtf8(v.doctorName),
                fromUtf8(v.complaints),
                fromUtf8(v.diagnosis),
                fromUtf8(v.treatment),
                fromUtf8(v.recommendations)
            );
        }
    }

    void refreshPatients() {
        patientsGrid->Rows->Clear();
        for (const auto& patient : manager->getPatients()) {
            patientsGrid->Rows->Add(patient->id,
                fromUtf8(patient->getFullName()),
                fromUtf8(patient->birthDate),
                fromUtf8(patient->phone),
                fromUtf8(patient->address));
        }
        if (patientsGrid->Rows->Count > 0) patientsGrid->Rows[0]->Selected = true;
        refreshVisits();
    }

    void addPatientClick(Object^, EventArgs^) {
        try {
            manager->addPatient(toUtf8(nameBox->Text), toUtf8(birthBox->Text),
                                toUtf8(phoneBox->Text), toUtf8(addressBox->Text));
            refreshPatients();
            MessageBox::Show("Пациент добавлен.", "Готово", MessageBoxButtons::OK, MessageBoxIcon::Information);
            nameBox->Clear(); birthBox->Clear(); phoneBox->Clear(); addressBox->Clear();
        }
        catch (const std::exception& e) {
            MessageBox::Show(fromUtf8(e.what()), "Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
    }

    void addVisitClick(Object^, EventArgs^) {
        try {
            if (patientsGrid->CurrentRow == nullptr) throw std::runtime_error("Сначала выберите пациента.");
            int patientId = Convert::ToInt32(patientsGrid->CurrentRow->Cells[0]->Value);
            manager->addVisit(patientId, toUtf8(doctorBox->Text), toUtf8(dateBox->Text),
                toUtf8(complaintsBox->Text), toUtf8(diagnosisBox->Text),
                toUtf8(treatmentBox->Text), toUtf8(recommendationsBox->Text));
            refreshVisits();
            MessageBox::Show("Прием добавлен.", "Готово", MessageBoxButtons::OK, MessageBoxIcon::Information);
            doctorBox->Clear(); dateBox->Clear(); complaintsBox->Clear(); diagnosisBox->Clear();
            treatmentBox->Clear(); recommendationsBox->Clear();
        }
        catch (const std::exception& e) {
            MessageBox::Show(fromUtf8(e.what()), "Ошибка", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
    }

    void saveClick(Object^, EventArgs^) {
        try {
            manager->save();
            MessageBox::Show("Данные сохранены в patients.txt и visits.txt.",
                "Сохранение", MessageBoxButtons::OK, MessageBoxIcon::Information);
        }
        catch (const std::exception& e) {
            MessageBox::Show(fromUtf8(e.what()), "Ошибка сохранения",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void importClick(Object^, EventArgs^) {
        try {
            manager->load();
            refreshPatients();
            const int patientCount = static_cast<int>(manager->getPatients().size());
            MessageBox::Show("Импорт завершен. Загружено пациентов: " + patientCount.ToString(),
                "Импорт", MessageBoxButtons::OK, MessageBoxIcon::Information);
        }
        catch (const std::exception& e) {
            MessageBox::Show(fromUtf8(e.what()), "Ошибка импорта",
                MessageBoxButtons::OK, MessageBoxIcon::Error);
        }
    }

    void statisticsClick(Object^, EventArgs^) {
        // Ключ: год и диагноз. Значение: количество посещений.
        std::map<std::pair<std::string, std::string>, int> statistics;

        for (const auto& visit : manager->getVisits()) {
            if (visit.visitDate.size() < 4)
                continue;

            const std::string year = visit.visitDate.substr(0, 4);
            ++statistics[std::make_pair(year, visit.diagnosis)];
        }

        Form^ statisticsForm = gcnew Form();
        statisticsForm->Text = "Статистика болезней";
        statisticsForm->Width = 650;
        statisticsForm->Height = 450;
        statisticsForm->StartPosition = FormStartPosition::CenterParent;
        statisticsForm->MinimizeBox = false;
        statisticsForm->MaximizeBox = false;
        statisticsForm->ShowInTaskbar = false;

        DataGridView^ statisticsGrid = gcnew DataGridView();
        statisticsGrid->Dock = DockStyle::Fill;
        statisticsGrid->ReadOnly = true;
        statisticsGrid->AllowUserToAddRows = false;
        statisticsGrid->AllowUserToDeleteRows = false;
        statisticsGrid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
        statisticsGrid->MultiSelect = false;
        statisticsGrid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;

        statisticsGrid->Columns->Add("year", "Год");
        statisticsGrid->Columns->Add("diagnosis", "Диагноз");
        statisticsGrid->Columns->Add("count", "Количество посещений");
        statisticsGrid->Columns[0]->FillWeight = 25;
        statisticsGrid->Columns[1]->FillWeight = 110;
        statisticsGrid->Columns[2]->FillWeight = 55;

        for (const auto& item : statistics) {
            statisticsGrid->Rows->Add(
                fromUtf8(item.first.first),
                fromUtf8(item.first.second),
                item.second
            );
        }

        statisticsForm->Controls->Add(statisticsGrid);
        statisticsForm->ShowDialog(this);
    }

    void patientSelectionChanged(Object^, EventArgs^) { refreshVisits(); }

public:
    MainForm() : manager(new ClinicManager()) {
        // Файлы данных всегда находятся рядом с MedicalApp.exe.
        System::IO::Directory::SetCurrentDirectory(Application::StartupPath);

        Text = "Учет пациентов и историй болезней";
        Width = 1180;
        Height = 820;
        MinimumSize = Drawing::Size(1000, 700);
        StartPosition = FormStartPosition::CenterScreen;
        Font = gcnew Drawing::Font("Segoe UI", 9);

        Label^ title = gcnew Label();
        title->Text = "Регистрация пациента";
        title->Left = 20; title->Top = 15; title->Width = 350; title->Height = 28;
        title->Font = gcnew Drawing::Font("Segoe UI", 12, FontStyle::Bold);
        Controls->Add(title);

        addLabel("Ф.И.О.", 20, 52, 80); nameBox = addTextBox(105, 49, 220);
        addLabel("Дата рождения (ГГГГ-ММ-ДД)", 340, 52, 190); birthBox = addTextBox(530, 49, 130);
        addLabel("Телефон", 675, 52, 65); phoneBox = addTextBox(740, 49, 130);
        addLabel("Адрес", 885, 52, 50); addressBox = addTextBox(935, 49, 200);

        Button^ addPatientButton = gcnew Button();
        addPatientButton->Text = "Добавить пациента";
        addPatientButton->Left = 20; addPatientButton->Top = 82; addPatientButton->Width = 180;
        addPatientButton->Click += gcnew EventHandler(this, &MainForm::addPatientClick);
        Controls->Add(addPatientButton);

        Button^ saveButton = gcnew Button();
        saveButton->Text = "Сохранить";
        saveButton->Left = 220; saveButton->Top = 82; saveButton->Width = 150;
        saveButton->Click += gcnew EventHandler(this, &MainForm::saveClick);
        Controls->Add(saveButton);

        Button^ importButton = gcnew Button();
        importButton->Text = "Импортировать";
        importButton->Left = 390; importButton->Top = 82; importButton->Width = 150;
        importButton->Click += gcnew EventHandler(this, &MainForm::importClick);
        Controls->Add(importButton);

        Button^ statisticsButton = gcnew Button();
        statisticsButton->Text = "Статистика болезней";
        statisticsButton->Left = 560; statisticsButton->Top = 82; statisticsButton->Width = 180;
        statisticsButton->Click += gcnew EventHandler(this, &MainForm::statisticsClick);
        Controls->Add(statisticsButton);

        patientsGrid = gcnew DataGridView();
        patientsGrid->Left = 20; patientsGrid->Top = 125; patientsGrid->Width = 1115; patientsGrid->Height = 210;
        patientsGrid->ReadOnly = true; patientsGrid->AllowUserToAddRows = false;
        patientsGrid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
        patientsGrid->MultiSelect = false; patientsGrid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
        patientsGrid->Columns->Add("id", "ID");
        patientsGrid->Columns->Add("name", "Ф.И.О.");
        patientsGrid->Columns->Add("birth", "Дата рождения");
        patientsGrid->Columns->Add("phone", "Телефон");
        patientsGrid->Columns->Add("address", "Адрес");
        patientsGrid->Columns[0]->FillWeight = 35;
        patientsGrid->Columns[1]->FillWeight = 150;
        patientsGrid->Columns[2]->FillWeight = 105;
        patientsGrid->Columns[3]->FillWeight = 85;
        patientsGrid->Columns[4]->FillWeight = 125;
        patientsGrid->SelectionChanged += gcnew EventHandler(this, &MainForm::patientSelectionChanged);
        Controls->Add(patientsGrid);

        Label^ visitTitle = gcnew Label();
        visitTitle->Text = "Новый прием выбранного пациента";
        visitTitle->Left = 20; visitTitle->Top = 350; visitTitle->Width = 450; visitTitle->Height = 28;
        visitTitle->Font = gcnew Drawing::Font("Segoe UI", 12, FontStyle::Bold);
        Controls->Add(visitTitle);

        addLabel("Врач", 20, 385, 55); doctorBox = addTextBox(80, 382, 210);
        addLabel("Дата (ГГГГ-ММ-ДД)", 305, 385, 135); dateBox = addTextBox(440, 382, 130);
        addLabel("Жалобы", 585, 385, 60); complaintsBox = addTextBox(645, 382, 210);
        addLabel("Диагноз", 870, 385, 60); diagnosisBox = addTextBox(930, 382, 205);
        addLabel("Лечение", 20, 420, 60); treatmentBox = addTextBox(80, 417, 400);
        addLabel("Рекомендации", 495, 420, 90); recommendationsBox = addTextBox(585, 417, 550);

        Button^ addVisitButton = gcnew Button();
        addVisitButton->Text = "Добавить прием";
        addVisitButton->Left = 20; addVisitButton->Top = 452; addVisitButton->Width = 160;
        addVisitButton->Click += gcnew EventHandler(this, &MainForm::addVisitClick);
        Controls->Add(addVisitButton);

        Label^ historyTitle = gcnew Label();
        historyTitle->Text = "История посещений";
        historyTitle->Left = 20; historyTitle->Top = 500; historyTitle->Width = 300; historyTitle->Height = 28;
        historyTitle->Font = gcnew Drawing::Font("Segoe UI", 12, FontStyle::Bold);
        Controls->Add(historyTitle);

        visitsGrid = gcnew DataGridView();

        visitsGrid->Left = 20;
        visitsGrid->Top = 535;
        visitsGrid->Width = 1115;
        visitsGrid->Height = 220;

        visitsGrid->ReadOnly = true;
        visitsGrid->AllowUserToAddRows = false;
        visitsGrid->SelectionMode =
            DataGridViewSelectionMode::FullRowSelect;
        visitsGrid->MultiSelect = false;

        visitsGrid->AutoSizeRowsMode =
            DataGridViewAutoSizeRowsMode::AllCells;

        visitsGrid->DefaultCellStyle->WrapMode =
            DataGridViewTriState::True;

        visitsGrid->Columns->Add("id", "ID приема");
        visitsGrid->Columns->Add("date", "Дата");
        visitsGrid->Columns->Add("doctor", "Врач");
        visitsGrid->Columns->Add("complaints", "Жалобы");
        visitsGrid->Columns->Add("diagnosis", "Диагноз");
        visitsGrid->Columns->Add("treatment", "Лечение");
        visitsGrid->Columns->Add("recommendations", "Рекомендации");

        visitsGrid->Columns[0]->Width = 65;
        visitsGrid->Columns[1]->Width = 100;
        visitsGrid->Columns[2]->Width = 140;
        visitsGrid->Columns[3]->Width = 170;
        visitsGrid->Columns[4]->Width = 170;
        visitsGrid->Columns[5]->Width = 220;
        visitsGrid->Columns[6]->Width = 220;

        Controls->Add(visitsGrid);

        refreshPatients();
    }

    ~MainForm() {
        this->!MainForm();
    }

    !MainForm() {
        if (manager != nullptr) { delete manager; manager = nullptr; }
    }
};

}
