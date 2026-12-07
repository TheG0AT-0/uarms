// FormUtil.h - small helpers shared by the Person C forms (string conversion, the one shared connection).
#pragma once
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
#include <cstdio>
#include <string>
#include "../../Common/MySqlDatabase.h"

namespace uarms_forms {

/** std::string (UTF-8) -> System::String^ */
inline System::String^ ms(const std::string& s) {
    return gcnew System::String(const_cast<char*>(s.c_str()), 0, static_cast<int>(s.size()),
                                System::Text::Encoding::UTF8);
}

/** System::String^ -> std::string (UTF-8) */
inline std::string toStd(System::String^ s) {
    array<System::Byte>^ bytes = System::Text::Encoding::UTF8->GetBytes(s);
    std::string out(bytes->Length, '\0');
    for (int i = 0; i < bytes->Length; ++i) out[i] = static_cast<char>(bytes[i]);
    return out;
}

/** A number with 2 decimals, e.g. 85 -> "85.00". */
inline System::String^ fmt2(double v) {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return ms(buf);
}

/** Reads a whole number from a text box. Returns false if the text is not a number. */
inline bool parseId(System::String^ text, long& out) {
    int v = 0;
    if (!System::Int32::TryParse(text->Trim(), v)) return false;
    out = v;
    return true;
}

/** Reads a decimal number (use a dot: 85.5). Returns false if the text is not a number. */
inline bool parseNumber(System::String^ text, double& out) {
    double v = 0;
    if (!System::Double::TryParse(text->Trim(), System::Globalization::NumberStyles::Float,
                                  System::Globalization::CultureInfo::InvariantCulture, v)) return false;
    out = v;
    return true;
}

/** The single shared connection for the whole program (created once at start-up). */
inline MySqlDatabase*& db() {
    static MySqlDatabase* connection = nullptr;
    return connection;
}

} // namespace uarms_forms
