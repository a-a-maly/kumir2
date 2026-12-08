#ifndef ENCODINGS_HPP
#define ENCODINGS_HPP

#include "kstdlib_dll.h"
#include "ktypes.hpp"

namespace Kumir
{

typedef const char *charptr;

class AsciiCodingTable
{
public:
	static unsigned char enc(uint32_t symb, EncodingError &error);
	static uint32_t dec(charptr &from, EncodingError &error);
};

class CP866CodingTable
{
public:
	static unsigned char enc(uint32_t symb, EncodingError &error);
	static uint32_t dec(charptr &from, EncodingError &error);
};

class CP1251CodingTable
{
public:
	static unsigned char enc(uint32_t symb, EncodingError &error);
	static uint32_t dec(charptr &from, EncodingError &error);
};

class KOI8RCodingTable
{
public:
	static unsigned char enc(uint32_t symb, EncodingError &error);
	static uint32_t dec(charptr &from, EncodingError &error);
};

struct MultiByte {
	unsigned char data[3];
	unsigned char size;
};

class UTF8CodingTable
{
public:
	static MultiByte enc(uint32_t k, EncodingError &error);
	static uint32_t dec(charptr &from, EncodingError &error);
};

class KS_DLL Coder
{
public:
	static std::string encode(
		Encoding E,
		const String &src,
		EncodingError &error
	);

	static String decode(
		Encoding E,
		const std::string &src,
		EncodingError &error
	);
};

} // namespace Kumir

#endif
