#ifndef KUMIRSTDLIB_HPP
#define KUMIRSTDLIB_HPP

#include "ktypes.hpp"

#include "kstdlib_dll.h"
#include <deque>


namespace Kumir
{

#if 0
static inline String &operator+(String &s1, const /*utf8*/ char *s2)
{
	EncodingError encodingError;
	String us2 = Coder::decode(UTF8, std::string(s2), encodingError);
	s1.append(us2);
	return s1;
}
#endif

class KS_DLL Core
{
	static String &takeError();

public:
	static const String &getError();
	static void unsetError() { takeError().clear(); }

	static void init()
	{
		unsetError();
	}

	static void finalize() {}

	static String fromEncoding(Encoding enc, const std::string &s);

	static std::string toEncoding(Encoding enc, const String &s);

	static inline String fromAscii(const std::string &s)
	{
		return fromEncoding(ASCII, s);
	}

	static inline std::string toAscii(const String &s)
	{
		return toEncoding(ASCII, s);
	}

	static inline String fromUtf8(const std::string &s)
	{
		return fromEncoding(UTF8, s);
	}

	static inline std::string toUtf8(const String &s)
	{
		return toEncoding(UTF8, s);
	}

	static std::string toLowerCase(const std::string &s);
	static std::string toUpperCase(const std::string &s);

	static String toLowerCaseW(const String &s);
	static String toUpperCaseW(const String &s);

	static String joinStrings(const std::deque<String> &sl, Char sep);
	static std::deque<String> splitString(
		const String &s,
		const Char sep,
		bool skipEmptyParts
	);

	static Encoding getSystemEncoding();

	typedef void (*AbortHandlerType)();

	static AbortHandlerType getAbortHandler();
	static void setAbortHandler(AbortHandlerType ah);
	static void abort(const String &e);
};


class StringList: public std::deque<String>
{
public:
	StringList() {}
	StringList(const std::deque<String> &d) : std::deque<String> (d) {}
	String join(Char sep) const
	{
		return Core::joinStrings(*this, sep);
	}
};


void KS_DLL initStandardLibrary();
void KS_DLL finalizeStandardLibrary();


} // namespace Kumir

#endif // KUMIRSTDLIB_HPP
