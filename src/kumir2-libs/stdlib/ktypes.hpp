#ifndef KTYPES_HPP
#define KTYPES_HPP

#include <inttypes.h>
#include <string>

namespace Kumir
{

typedef char16_t Char;
typedef std::u16string String;
typedef double Real;
typedef int64_t Int;
typedef uint64_t UInt;

enum Encoding {
	DefaultEncoding, ASCII, UTF8, UTF16INTEL,
	UTF16MOTOROLA, CP866, CP1251, KOI8R
};

enum EncodingError { NoEncodingError = 0, OutOfTable, StreamEnded };

}

#endif // KTYPES_HPP
