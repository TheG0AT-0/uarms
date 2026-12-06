#include "GraduatingListReport.h"
#include <map>
#include <sstream>

GraduatingListReport::GraduatingListReport(std::vector<GraduateRecord> graduates) : graduates_(std::move(graduates)) {}

std::string GraduatingListReport::title() const { return "GRADUATING LIST"; }

std::string GraduatingListReport::body() const {
    std::ostringstream os;
    std::map<std::string, int> perClass;
    os << pad("Number", 12) << pad("Name", 28) << pad("GPA", 7) << "Class\n";
    for (const auto& g : graduates_) {
        os << pad(g.studentNumber(), 12) << pad(g.name(), 28) << pad(fmt(g.cgpa()), 7) << g.graduatingClass() << "\n";
        ++perClass[g.graduatingClass()];
    }
    os << "\nTotal graduates: " << graduates_.size() << "\n";
    for (const auto& kv : perClass) os << "  " << kv.first << ": " << kv.second << "\n";
    return os.str();
}
