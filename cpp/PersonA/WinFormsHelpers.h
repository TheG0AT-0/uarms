#pragma once
// WinFormsHelpers.h - UTF-8 std::string <-> System::String^ conversions for C++/CLI WinForms.
#include <string>

namespace uarms {
namespace people {
namespace ui {

inline System::String^ toManaged(const std::string& s) {
    return gcnew System::String(const_cast<char*>(s.c_str()), 0, static_cast<int>(s.size()),
                                System::Text::Encoding::UTF8);
}

inline std::string toNative(System::String^ s) {
    if (s == nullptr) return "";
    array<System::Byte>^ bytes = System::Text::Encoding::UTF8->GetBytes(s);
    std::string out(bytes->Length, '\0');
    for (int i = 0; i < bytes->Length; ++i) {
        out[i] = static_cast<char>(bytes[i]);
    }
    return out;
}

inline void showError(System::String^ title, const std::string& msg) {
    System::Windows::Forms::MessageBox::Show(
        toManaged(msg), title,
        System::Windows::Forms::MessageBoxButtons::OK,
        System::Windows::Forms::MessageBoxIcon::Error);
}

inline void showInfo(System::String^ title, const std::string& msg) {
    System::Windows::Forms::MessageBox::Show(
        toManaged(msg), title,
        System::Windows::Forms::MessageBoxButtons::OK,
        System::Windows::Forms::MessageBoxIcon::Information);
}

} // namespace ui
} // namespace people
} // namespace uarms
