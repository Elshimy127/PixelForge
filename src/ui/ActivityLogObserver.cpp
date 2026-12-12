#include "ActivityLogObserver.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace pixelforge {

std::string ActivityLogObserver::currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
    localtime_s(&localTm, &tt);
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(2) << localTm.tm_hour << ':'
        << std::setw(2) << localTm.tm_min << ':'
        << std::setw(2) << localTm.tm_sec;
    return oss.str();
}

void ActivityLogObserver::onDocumentChanged(const DocumentEvent& event) {
    if (entries_.size() >= kMaxEntries) {
        entries_.erase(entries_.begin());
    }
    entries_.push_back(ActivityLogEntry{
        currentTimestamp(),
        event.type,
        event.summary,
        event.renderTimeMs
    });
    ++notificationCount_;
}

void ActivityLogObserver::clear() {
    entries_.clear();
}

}  // namespace pixelforge
