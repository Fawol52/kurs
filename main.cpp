#include "MainForm.h"

[System::STAThreadAttribute]
int main(array<System::String^>^ args) {
    System::Windows::Forms::Application::EnableVisualStyles();
    System::Windows::Forms::Application::SetCompatibleTextRenderingDefault(false);
    MedicalApp::MainForm^ form = gcnew MedicalApp::MainForm();
    System::Windows::Forms::Application::Run(form);
    return 0;
}
