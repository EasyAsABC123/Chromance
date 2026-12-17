#pragma once

enum class Holiday { None, Valentine, Independence, Halloween, Christmas, NewYear };

inline const char *holidayName(Holiday holiday)
{
    switch (holiday)
    {
        case Holiday::Valentine: return "Valentine's Day";
        case Holiday::Independence: return "July 4";
        case Holiday::Halloween: return "Halloween";
        case Holiday::Christmas: return "Christmas";
        case Holiday::NewYear: return "New Year's Day";
        default: return "";
    }
}

inline bool validEventLead(int days)
{
    return days == 0 || (days >= 7 && days <= 14);
}

// Local calendar days. Only January, June and December can spill into
// the following month's window, so no epoch or DST arithmetic is needed.
inline Holiday holidayForDate(int month, int day, int lead)
{
    if (!lead || !validEventLead(lead) || day < 1) return Holiday::None;
    if ((month == 1 && day >= 31 + 14 - lead) ||
        (month == 2 && day <= 14 && day >= 14 - lead)) return Holiday::Valentine;
    if ((month == 6 && day >= 30 + 4 - lead) ||
        (month == 7 && day <= 4)) return Holiday::Independence;
    if (month == 10 && day >= 31 - lead) return Holiday::Halloween;
    if (month == 12 && day >= 25 - lead && day <= 25) return Holiday::Christmas;
    if ((month == 12 && day >= 32 - lead) ||
        (month == 1 && day == 1)) return Holiday::NewYear;
    return Holiday::None;
}
