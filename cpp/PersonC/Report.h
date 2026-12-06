// Report.h - abstract base class of every printable report (inheritance + polymorphism).
#pragma once
#include <string>

/**
 * Template-method base class. render() builds the full text as header + body() + footer;
 * each derived report supplies its own title() and body(). Forms can hold a Report* and call
 * render() without knowing which report it is.
 */
class Report {
public:
    virtual ~Report() = default;
    /** Full report text: institution header, title, body and footer. */
    std::string render() const;
    /** Writes render() to a text file. Throws UarmsException if the file cannot be opened. */
    void saveToFile(const std::string& path) const;

protected:
    /** Report heading, e.g. "OFFICIAL TRANSCRIPT". */
    virtual std::string title() const = 0;
    /** The report's main content. */
    virtual std::string body() const = 0;
    /** Formats a number with 2 decimals. */
    static std::string fmt(double value);
    /** Pads (or cuts) text to an exact width, for column layout. */
    static std::string pad(const std::string& text, size_t width);
};
