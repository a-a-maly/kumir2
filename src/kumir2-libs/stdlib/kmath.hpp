#ifndef KMATH_HPP
#define KMATH_HPP

#include "kumirstdlib.hpp"

namespace Kumir
{

class KS_DLL Math
{
private:
	static bool isCorrectDouble(double x);

public:
	static void init() {}
	static void finalize() {}

	static bool checkSumm(Int x, Int y);
	static bool checkDiff(Int x, Int y);
	static bool checkProd(Int x, Int y);
	static bool checkDiv(Int x, Int y);

	static bool isCorrectReal(Real val) { return isCorrectDouble(val); }
	static Real maxReal();

	static Int imax(Int x, Int y) { return x > y ? x : y; }
	static Int imin(Int x, Int y) { return x < y ? x : y; }

	static Real rmax(Real x, Real y) { return x > y ? x : y; }
	static Real rmin(Real x, Real y) { return x < y ? x : y; }

	static Real abs(Real x);
	static Int iabs(Int x);
	static Int intt(Real x);

	static Real arcsin(Real x);
	static Real arccos(Real x);
	static Real arctg(Real x);
	static Real arcctg(Real x);

	static Real sin(Real x);
	static Real cos(Real x);
	static Real tg(Real x);
	static Real ctg(Real x);

	static Real exp(Real x);
	static Real ln(Real x);
	static Real lg(Real x);

	static Real sqrt(Real x);
	static Real pow(Real a, Real b);
	static Int ipow(Int a, Int b);

	static Int div(Int a, Int b);
	static Int mod(Int a, Int b);

	template <typename T> static Int sign(T x)
	{
		if (x > 0) {
			return 1;
		} else if (x < 0) {
			return -1;
		} else {
			return 0;
		}
	}
};

class KS_DLL Random
{
public:
	static void init();
	static void finalize() {}

	static void seed(Int s);
	static Int irand(Int a, Int b);
	static Int irnd(Int x);
	static Real rrand(Real a, Real b);
	static Real rrnd(Real x);
};


class KS_DLL Converter
{
private:
	static bool validDecimal(const String &astring);
	static Real fromDecimal(const String &astring);

public:
	enum ParseError {
		NoError,
		EmptyWord,
		WrongHex,
		WrongReal,
		WrongExpForm,
		BadSymbol,
		Overflow
	};

	static void init() {}
	static void finalize() {}

	static Int parseInt(String word, unsigned int base, ParseError &error);
	static Real parseReal(String word, Char dot, ParseError &error);

	static bool isCorrectIntegerConstant(const String &v);

	static String sprintfInt(Int value, unsigned int base, unsigned int width, char al);

	static String sprintfReal(
		Real value, Char dot, bool expform,
		unsigned int width, int decimals, char al
	);

	static String sprintfReal(Real value, unsigned int precision = 16);

	static Int stringToInt(const String &str, bool &ok)
	{
		ParseError error = NoError;
		Int result = parseInt(str, 0, error);
		ok = (error == NoError);
		return result;
	}

	static Real stringToReal(const String &str, bool &ok)
	{
		ParseError error = NoError;
		Real result = parseReal(str, '.', error);
		ok = (error == NoError);
		return result;
	}

	static Int stringToIntDef(const String &str, int def)
	{
		bool ok = false;
		Int val = stringToInt(str, ok);
		return ok ? val : def;
	}

	static Real stringToRealDef(const String &str, Real def)
	{
		bool ok = false;
		Real val = stringToReal(str, ok);
		return ok ? val : def;
	}

	static bool stringToBoolDef(const String &str, bool def);

	static String realToString(Real value)
	{
		return sprintfReal(value, '.', false, 0, -1, 'l');
	}

	static String intToString(Int value)
	{
		return sprintfInt(value, 10, 0, 'l');
	}

};

class KS_DLL StringUtils
{
public:
	static void init() {}
	static void finalize() {}

	static uint16_t code(Char ch);
	static Char symbol(Int code);

	static uint16_t unicode(Char ch)
	{
		return static_cast<uint16_t>(ch);
	}

	static Char unisymbol(Int code);

	template <class S, typename C>
	inline static void trim(S &s)
	{
		size_t a = 0, l = s.length(), b = l;
		for (; a < b; a++) {
			if (s[a] != C(' ') && s[a] != C('\t') && s[a] != C('\n'))
				break;
		}

		for (; b > a; b--) {
			if (s[b - 1] != C(' ') && s[b - 1] != C('\t') && s[b - 1] != C('\n'))
				break;
		}

		if (a) {
			for (size_t i = a; i < b; i++)
				s[i - a] = s[i];
		}

		s.erase(b - a, l - (b - a));
	}

	static inline String toLowerCase(const String &s)
	{
		return Core::toLowerCaseW(s);
	}

	static inline String toUpperCase(const String &s)
	{
		return Core::toUpperCaseW(s);
	}

	static Int find(Int from, const String &substr, const String &s);
	static void insert(const String &substr, String &s, Int pos);
	static void remove(String &s, Int pos, Int count);
	static void replace(
		String &s, const String &oldSubstr,
		const String &newSubstr,
		bool all
	);

};

class KS_DLL System
{
public:
	static void init() {}
	static void finalize() {}

	static Int time();
};

} // namespace Kumir

#endif // KMATH_HPP
