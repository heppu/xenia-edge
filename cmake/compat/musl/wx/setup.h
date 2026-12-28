// wxWidgets skips these probes for native Linux builds, assuming glibc.
// Keep its generated settings, but use wx's portable locale fallbacks
// when the libc lacks the full set of *_l conversions and GNU langinfo.
#include_next <wx/setup.h>
#undef HAVE_LOCALE_T
#undef HAVE_NL_TIME_FIRST_WEEKDAY
