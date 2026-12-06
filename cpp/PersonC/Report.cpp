#include "Report.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include "../Common/UarmsException.h"

std::string Report::render() const {
    std::ostringstream os;
    os << "ASHESI UNIVERSITY - ACADEMIC RECORD MANAGEMENT SYSTEM\n"
       << title() << "\n" << std::string(72, '=') << "\n" << body() << std::string(72, '=') << "\n";
    return os.str();
}

void Report::saveToFile(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw UarmsException("Cannot write file: " + path);
    out << render();
}

std::string Report::fmt(double value) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << value;
    return os.str();
}

std::string Report::pad(const std::string& text, size_t width) {
    return text.size() >= width ? text.substr(0, width) : text + std::string(width - text.size(), ' ');
}
