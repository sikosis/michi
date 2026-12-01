#ifndef MICHI_PROJECT_FILTER_H
#define MICHI_PROJECT_FILTER_H

#include "Project.h"

#include <OS.h>
#include <ctime>

enum : int32 {
	kFilterAll = 0,
	kFilterUnfinished,
	kFilterFinished,
	kFilterToday,
	kFilterNewest,
	kFilterOldest
};

inline constexpr int64 kMonthUsecs = 30LL * 24 * 60 * 60 * 1000000;

inline int64 StartOfToday() {
	time_t now = time(nullptr);
	struct tm localTime;
	if (localtime_r(&now, &localTime) == nullptr)
		return 0;
	localTime.tm_hour = 0;
	localTime.tm_min = 0;
	localTime.tm_sec = 0;
	time_t start = mktime(&localTime);
	return start == static_cast<time_t>(-1) ? 0 : static_cast<int64>(start) * 1000000;
}
//---------------------------------------------------------------------------------------------------------------------------------//

inline bool MatchesProjectFilter(const Project& project, int32 filter, const BString& query) {
	if (!query.IsEmpty() && project.name.IFindFirst(query.String()) < 0)
		return false;
	switch (filter) {
		case kFilterUnfinished: return project.progress < 100;
		case kFilterFinished: return project.progress == 100;
		case kFilterToday: return project.modified >= StartOfToday();
		case kFilterNewest: return project.modified >= real_time_clock_usecs() - kMonthUsecs;
		case kFilterOldest: return project.modified < real_time_clock_usecs() - kMonthUsecs;
		default: return true;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

#endif
