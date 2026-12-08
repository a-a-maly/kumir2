#ifndef KQSTRING_HPP
#define KQSTRING_HPP

#include "ktypes.hpp"
#include <QString>

namespace Kumir
{

static inline String toKString(const QString &qs)
{
	return String(reinterpret_cast<const char16_t*>(qs.utf16()), qs.length());
}

static inline QString fromKString(const String &ks)
{
	return QString::fromUtf16(
		reinterpret_cast<const ushort*>(ks.data()), 
		static_cast<int>(ks.size())
	);
}

} // namespace Kumir
#endif // KQSTRING_HPP
