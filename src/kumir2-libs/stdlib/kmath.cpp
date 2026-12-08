#include "kumirstdlib.hpp"
#include "kmath.hpp"
#include "encodings.hpp"

#if defined(WIN32) || defined(_WIN32)
# undef  NOMINMAX
# define NOMINMAX 1
# include <Windows.h>
#else
# include <sys/time.h>
#endif

#include <assert.h>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <float.h>
#include <string.h>

#include <time.h>
#if !defined(_WIN32) || defined(__MINGW32__) 
#include <sys/time.h>
#endif

#include <random>
#include <chrono>

namespace Kumir
{

std::random_device rd;
std::mt19937_64 gen;

static int64_t get_useconds()
{
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();

    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}


void Random::init()
{
	uint64_t seed = rd();
#if defined(APPLE)
	FILE *urandom = fopen("/dev/urandom", "rb");
	fread(&seed, 1, sizeof(seed), urandom);
	fclose(urandom);
#elif defined(__MINGW32__)
	struct timeval tv;
	gettimeofday(&tv, 0);
	seed = uint64_t(tv.tv_sec) * 1000000 + tv.tv_usec;
#endif
	gen.seed(seed);
}


void Random::seed(Int s)
{
	gen.seed(s);
}

Int Random::irand(Int a, Int b)
{
	if (a >= b) {
		if (a > b) {
			Core::abort(Core::fromUtf8("Неверный диапазон чисел"));
			return 0;
		}
		return a;
	}

	std::uniform_int_distribution<Int> dist(a, b);
	return dist(gen);
}

Int Random::irnd(Int x)
{
	return irand(1, x);
}


Real Random::rrand(Real a, Real b)
{
	if (!std::isfinite(a) || !std::isfinite(b) || !(a <= b)) {
		Core::abort(Core::fromUtf8("Неверный диапазон чисел"));
		return 0.0;
	}

	if (a == b) {
		return a;
	}

	std::uniform_real_distribution<Real> dist;	
	Real x = dist(gen);
	return a * (1.0 - x) + b * x;
}

Real Random::rrnd(Real x)
{
	return rrand(0.0, x);
}


Int System::time()
{
#if 1
	return get_useconds() / 1000;
#else
	int hours = 0, mins = 0, secs = 0, msecs = 0;

#if defined(WIN32) || defined(_WIN32)
	SYSTEMTIME st;
	memset(&st, 0, sizeof(SYSTEMTIME));
	GetSystemTime(&st);
	hours = st.wHour;
	mins  = st.wMinute;
	secs  = st.wSecond;
	msecs = st.wMilliseconds;
#else
	struct timeval tv;
	gettimeofday(&tv, 0);
	tzset();
	struct tm dummy;
	time_t epoch = ::time(NULL);
	struct tm *loc = localtime_r(&epoch, &dummy);
	hours = loc->tm_hour;
	mins  = loc->tm_min;
	secs  = loc->tm_sec;
	msecs = tv.tv_usec / 1000;
#endif

	int result = ((hours * 60 + mins) * 60 + secs) * 1000 + msecs;
	return result % 86400000;
#endif
}

// Check for integer overflow
// CLang completely removes the standard check technique due to optimization.
// Use another method: cast to 64 bit

bool Math::checkSumm(int64_t x, int64_t y)
{
	if (x >= 0) {
		return y <= INT64_MAX - x;
	} else {
		return y >= INT64_MIN - x;
	}
}

bool Math::checkDiff(int64_t x, int64_t y)
{
	if (y >= 0) {
		return x >= INT64_MIN + y;
	} else {
		return x <= INT64_MAX + y;
	}
}

bool Math::checkProd(int64_t x, int64_t y)
{
	if ((x & 1) == x) // x == 0 or x == 1
		return true;
	if (x == -1)
		return y != INT64_MIN;

	if (x > 0) {
		return (INT64_MIN / x <= y) && (y <= INT64_MAX / x);
	} else {
		return (INT64_MAX / x <= y) && (y <= INT64_MIN / x);
	} 
}

bool Math::checkDiv(int64_t x, int64_t y)
{
	if (y == 0)
		return false;
	if (y == -1 && x == INT64_MIN)
		return false;
	return true;
}

bool Math::isCorrectDouble(double x)
{
	// !!! WARNING !!
	// this works ONLY for IEEE754-compatible representation!
	union DoubleU64 {
		double d;
		uint64_t u;
	} v;
	v.d = x;
	uint32_t expMask  = 0x7FF;
	uint32_t exponent = (v.u >> 52) & expMask;
	return exponent != expMask;
}

Real Math::maxReal()
{
	return DBL_MAX; // 1.7976931348623157e+308
}

Real Math::abs(Real x)
{
	return ::fabs(x);
}

Int Math::iabs(Int x)
{
	unsigned int y = (unsigned int) x;
	if (y == 0x80000000U) {
		Core::abort(u"Целочисленное переполнение");
		return 0;
	}

	return x >= 0 ? x : -x;
}

Int Math::intt(Real x)
{
	Real y = ::floor(x);
	if (!(INT64_MIN <= y && y <= INT64_MAX)) {
		Core::abort(u"Целочисленное переполнение");
		return 0;
	}
	return (Int) y;
}

Real Math::arcsin(Real x)
{
	if (-1.0 <= x && x <= 1.0) {
		return ::asin(x);
	} else {
		Core::abort(u"Неверный аргумент обратной тригонометрической функции");
		return 0.0;
	}
}

Real Math::arccos(Real x)
{
	if (-1.0 <= x && x <= 1.0) {
		return ::acos(x);
	} else {
		Core::abort(u"Неверный аргумент обратной тригонометрической функции");
		return 0.0;
	}
}

Real Math::arctg(Real x)
{
	Real res = ::atan(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент обратной тригонометрической функции");
		return 0.0;
	}
}

Real Math::arcctg(Real x)
{
	Real res = ::atan2(1.0, x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент обратной тригонометрической функции");
		return 0.0;
	}
}


Real Math::sin(Real x)
{
	Real res = ::sin(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент тригонометрической функции");
		return 0.0;
	}
}

Real Math::cos(Real x)
{
	Real res = ::cos(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент тригонометрической функции");
		return 0.0;
	}
}

Real Math::tg(Real x)
{
	Real res = ::tan(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент тригонометрической функции");
		return 0.0;
	}
}

Real Math::ctg(Real x)
{
	Real res = ::cos(x) / ::sin(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент тригонометрической функции");
		return 0.0;
	}
}

Real Math::exp(Real x)
{
	Real res = ::exp(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент экспоненты");
		return 0.0;
	}
}

Real Math::ln(Real x)
{
	if (!(x > 0.0)) {
		Core::abort(Core::fromUtf8("Логарифм от не положительного числа"));
		return 0.0;
	}
	Real res = ::log(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент логарифма");
		return 0.0;
	}
}

Real Math::lg(Real x)
{
	if (!(x > 0.0)) {
		Core::abort(Core::fromUtf8("Логарифм от не положительного числа"));
		return 0.0;
	}
	Real res = ::log10(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Неверный аргумент логарифма");
		return 0.0;
	}
}

Real Math::sqrt(Real x)
{
	if (!(x > 0.0)) {
		if (x != 0.0)
			Core::abort(u"Нельзя извлечь квадратный корень из отрицательного числа");
		return 0.0;
	}
	Real res = ::sqrt(x);
	if (isCorrectReal(res)) {
		return res;
	} else {
		Core::abort(u"Квадратный корень из бесконечности слишком велик");
		return 0.0;
	}
}

Real Math::pow(Real a, Real b)
{
	Real res = ::pow(a, b);
	if (!Math::isCorrectReal(res)) {
		Core::abort(u"Ошибка возведения в степень");
		return 0.0;
	}
	return res;
}

Int Math::ipow(Int a, Int b)
{
	static const String e_unwhole = u"Результат - не целое число";
	static const String e_ovfl = u"Целочисленное переполнение";
	static const String e_divz = u"Деление на ноль";

	if (b == 0) {
		return 1;
	}

	if (b == 1) {
		return a;
	}

	if (a == 1) {
		return 1;
	}

	if (a == -1) {
		return (b & 1) ? -1 : 1;		
	}

	if (a == 0) {
		if (b < 0) {
			Core::abort(e_divz);
		}
		return 0;
	}

	if (b < 0) {
		Core::abort(e_unwhole);
		return 0;
	}

	if (a == 2) {
		if (63 <= b) {
			Core::abort(e_ovfl);
			return 0;
		}
		return Int(1) << b;
	}

	if (a == -2) {
		if (63 < b) {
			Core::abort(e_ovfl);
			return 0;
		}
		uint64_t res = 1;
		res <<= b;
		return (b & 1) ? 0 - res : res;
	}

	Int res = 1, p = a, _b = b;
	Int rr = INT64_MAX, rp = INT64_MAX / a;
	bool ok = (rp != 0);

	while (ok) {
		if (_b & 1) {
			rr /= p;
			if (rr == 0) {
				ok = false;
				break;
			}
			res *= p;
		}
		_b /= 2;
		if (_b == 0) {
			break;
		}

		rp /= p;
		if (rp == 0) {
			ok = false;
			break;
		}
		p *= p;
	}

	if (!ok) {
		Core::abort(e_ovfl);
		return 0;
	}

	return res;
}

Int Math::div(Int a, Int b)
{
	if (b <= 0) {
		Core::abort(u"Деление на ненатуральное число");
		return 0;
	}

	Int q = a / b, r = a % b;
	if (r < 0) {
		q--;
	}
	return q;
}

Int Math::mod(Int a, Int b)
{
	if (b <= 0) {
		Core::abort(u"Деление на ненатуральное число");
		return 0;
	}

	int r = a % b;
	if (r < 0) {
		r += b;
	}
	return r;
}


bool Converter::validDecimal(const String &astring)
{
	static const String validSymbols = Core::fromAscii("0123456789");
	for (size_t i = 0; i < astring.length(); i++) {
		if (i == 0 && (astring[i] == '-' || astring[i] == '+')) {
			continue;
		}
		if (validSymbols.find(astring[i]) == String::npos) {
			return false;
		}
	}
	return true;
}

Real Converter::fromDecimal(const String &astring)
{
	Real result = 0;
	Real power = 1;
	size_t index;
	Real digit;
	static const String digits = Core::fromAscii("0123456789");
	for (int i = astring.length() - 1; i >= 0; i--) {
		if (i == 0 && astring[i] == '-') {
			result = -1 * result;
			break;
		}
		if (i == 0 && astring[i] == '+') {
			break;
		}
		index = digits.find(astring[i]);
		if (index == String::npos) {
			return 0.0;
		}
		digit = static_cast<Real>(index);
		result += power * digit;
		power *= 10;
	}
	return result;
}

Int Converter::parseInt(String word, unsigned int base, ParseError &error)
{
	error = NoError;
	size_t l = word.length(), pos = 0;

	if (l == 0) {
		error = EmptyWord;
		return 0;
	}

	bool negative = false;

	if (word.at(pos) == Char('-')) {
		negative = true;
		pos += 1;
	} else if (word.at(pos) == Char('+')) {
		pos += 1;
	}

	if (base == 0) {
		if (pos < l && word.at(pos) == Char('$')) {
			base = 16;
			pos += 1;
		} else {
			base = 10;
		}
	}
	if (base <= 1 || base > 36) {
		fprintf(stderr, "Bad conversion base %u, setting to 10 \n", base);
		base = 10;
	}

	if (l == pos) {
		error = EmptyWord;
		return 0;
	}

	unsigned int maxabs = (1U << 31) - (negative ? 0 : 1);
	unsigned int maxabsb = maxabs / base;
	unsigned int result = 0;
	bool overflow = false;

	for (size_t i = pos; i < l; i++) {
		Char ch = word.at(i);
		unsigned int digit = base;

		if ('0' <= ch && ch <= '9') {
			digit = (unsigned int)(ch) - '0';
		} else if ('A' <= ch && ch <= 'Z') {
			digit = 10 + (unsigned int)(ch) - 'A';
		} else if ('a' <= ch && ch <= 'z') {
			digit = 10 + (unsigned int)(ch) - 'a';
		}

		if (base <= digit) {
			error = BadSymbol;
			return 0;
		}

		overflow = overflow || (maxabsb < result);
		result = result * base + digit;
		overflow = overflow || (result < digit);
	}

	overflow = overflow || (maxabs < result);

	if (overflow) {
		error = Overflow;
		return 0;
	}

	return negative ? -result : result;
}

bool Converter::isCorrectIntegerConstant(const String &v)
{
	ParseError e = NoError;
	parseInt(v, 0, e);
	return e == NoError;
}

Real Converter::parseReal(String word, Char dot, ParseError &error)
{
	error = NoError;
	if (word.length() == 0) {
		error = EmptyWord;
		return 0;
	}
	size_t pos = 0;
	bool negative = false;
	if (word.at(pos) == Char('-')) {
		negative = true;
		pos += 1;
	} else if (word.at(pos) == Char('+')) {
		pos += 1;
	}
	Real mantissa = 0.0;
	Real exponenta = 0.0;
	Real fraction = 0.0;
	String sIntegral, sFractional, sExponenta;
	sIntegral.reserve(30);
	sFractional.reserve(30);
	sExponenta.reserve(30);
	bool dotFound = false;
	bool eFound = false;
	static const String E = Core::fromUtf8("eEеЕ"); // includes cyrillic 'e'
	bool hasE = false;
	for (size_t i = 0; i < E.length(); i++) {
		if (!hasE) {
			hasE = word.find(E[i]) != String::npos;
		}
		if (hasE) {
			break;
		}
	}
	for (size_t i = pos; i < word.length(); i++) {
		Char ch = word.at(i);
		if (!dotFound) {
			// parse integral part of mantissa
			if (ch == dot || E.find_first_of(ch) != String::npos) {
				if (ch == dot) {
					dotFound = true;
				} else {
					dotFound = true;
					eFound = true;
				}

			} else {
				sIntegral.push_back(ch);
			}
		} else if (!eFound) {
			// parse fractional part of mantissa
			if (E.find_first_of(ch) != String::npos) {
				if (sFractional.length() > 0) {
					if (!validDecimal(sFractional)) {
						error = hasE ? WrongExpForm : WrongReal;
						return 0.0;
					}
					fraction = fromDecimal(sFractional);
				}
				if (fraction < 0) {
					error = hasE ? WrongExpForm : WrongReal;
					return 0.0;
				}
				eFound = true;
			} else {
				sFractional.push_back(ch);
			}
		} else {
			// parse exponenta
			sExponenta.push_back(ch);
		}
	}
	if (hasE && sExponenta.length() == 0) {
		error = WrongExpForm;
		return 0.0;
	}
	if (sIntegral.length() + sFractional.length() == 0) {
		error = sExponenta.length() > 0 ? WrongExpForm : WrongReal;
		return 0.0;
	}
	int fractionalLength = sFractional.length();
	for (int i = sFractional.length() - 1; i >= 0; i--) {
		Char ch = sFractional.at(i);
		if (ch == Char('0')) {
			fractionalLength -= 1;
		} else {
			break;
		}
	}
	if (!validDecimal(sIntegral) || !validDecimal(sFractional) || !validDecimal(sExponenta)) {
		error = WrongReal;
		return 0.0;
	}

	if (sExponenta.length() > 0 && sExponenta.find(Char('.')) != String::npos) {
		error = WrongExpForm;
		return 0.0;
	}

	fraction = fromDecimal(sFractional.substr(0, fractionalLength));
	for (int i = 0; i < fractionalLength; i++) {
		fraction /= 10.0;
	}
	mantissa = fromDecimal(sIntegral);
	if (mantissa < 0) {
		// Extra '-' at start
		error = WrongReal;
		return 0.0;
	}
	mantissa += fraction;
	exponenta = fromDecimal(sExponenta);
	Real result = mantissa * ::pow(10, exponenta);
	if (negative && result != 0) {
		result *= -1;
	}
	if (!Math::isCorrectReal(result)) {
		error = Overflow;
	}
	return result;
}

String Converter::sprintfInt(Int value, unsigned int base, unsigned int width, char al)
{
	String result;
	result.reserve(20);
	static const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
	bool negative = value < 0;
	uint64_t va = negative ? -value : value;
#if 0
	fprintf(stderr, "%s:%d value=%d, base=%u, width = %u, char = %d \n",
		__FILE__, __LINE__, value, base, width, (int) al);
#endif
	if (base <= 1 || base > 36) {
		fprintf(stderr, "Bad conversion base %u, setting to 10 \n", base);
		base = 10;
	}

	do {
		result.push_back(digits[va % base]);
		va /= base;
	} while (va);

	if (negative) {
		result.push_back('-');
	}

	std::reverse(result.begin(), result.end());

	unsigned int len = result.length();
	if (width > len) {
		unsigned int leftSpaces = 0;
		unsigned int rightSpaces = 0;
		if (al == 'l') {
			rightSpaces = width - len;
		} else if (al == 'r') {
			leftSpaces = width - len;
		} else {
			leftSpaces = (width - len) / 2;
			rightSpaces = width - len - leftSpaces;
		}
		if (leftSpaces > 0) {
			result.insert(0, leftSpaces, ' ');
		}
		if (rightSpaces > 0) {
			result.append(rightSpaces, ' ');
		}
	}
	return result;
}

String Converter::sprintfReal(Real value, unsigned int prec)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%.*g", prec, value);
    return String(buf, buf + strlen(buf));
}

String Converter::sprintfReal(
	Real value, Char dot, bool expform,
	unsigned int width, int decimals, char al
)
{
	(void) dot;
	int sdecimals = decimals;
	if (sdecimals < 0) {
		double absVal = fabs(double(value));
		sdecimals = 13;
		if (0 < absVal && absVal <= DBL_MAX) {
			if (absVal < 1e-4 || absVal >= 1e6) {
				expform = true;
			}
			if (!expform) {
				sdecimals -= (int) ::floor(::log(absVal) / ::log(10.0));
			}
		}
	}

	std::stringstream stream;
	if (expform) {
		stream << std::scientific;
	} else {
		stream << std::fixed;
	}
	stream.precision(sdecimals < 0 ? 6 : sdecimals);
	stream << value;

	std::string rpart = stream.str();
	std::string expPart;

	if (expform) {
		size_t ePos = rpart.find('e');
		if (std::string::npos == ePos) {
			ePos = rpart.find('E');
		}
		expPart = rpart.substr(ePos);
		rpart.resize(ePos);
	}

	// Replace ',' with '.' (for some locales like Russian)
	size_t dotPos = rpart.find(',');
	if (std::string::npos != dotPos) {
		rpart.replace(dotPos, 1, ".");
	}
	if ((expform || 0 > decimals) && std::string::npos != rpart.find('.')) {
		while (rpart.size() > 1 && '0' == rpart.at(rpart.size() - 1)) {
			rpart.resize(rpart.length() - 1);
		}
		if ('.' == rpart.at(rpart.length() - 1)) {
			if (expform) {
				rpart.resize(rpart.length() - 1);
			} else {
				rpart.push_back('0');
			}
		}
	}
	std::string ascii = rpart + expPart;
	unsigned int len = ascii.size();
	if (width > len) {
		if ('r' == al) {
			ascii.insert(0, width - len, ' ');
		} else {
			ascii.append(width - len, ' ');
		}
	}

	String result = Core::fromAscii(ascii);
	return result;
}


bool Converter::stringToBoolDef(const String &str, bool def)
{
	String v = Core::toLowerCaseW(str);
	static const String trues[5] = {
		Core::fromAscii("true"),
		Core::fromAscii("yes"),
		Core::fromAscii("1"),
		Core::fromUtf8("да"),
		Core::fromUtf8("истина")
	};
	static const String falses[5] = {
		Core::fromAscii("false"),
		Core::fromAscii("no"),
		Core::fromAscii("0"),
		Core::fromUtf8("нет"),
		Core::fromUtf8("ложь")
	};

	for (size_t i = 0; i < 5; i++) {
		const String &t = trues[i];
		const String &f = falses[i];
		if (v == t) {
			return true;
		}
		if (v == f) {
			return false;
		}
	}
	return def;
}


uint16_t StringUtils::code(Char ch)
{
	EncodingError error;
	unsigned char value = CP1251CodingTable::enc(ch, error);
	if (error) {
		if (OutOfTable == error) {
			Core::abort(Core::fromUtf8("Символ вне кодировки CP-1251"));
		} else {
			Core::abort(Core::fromUtf8("Ошибка кодирования символа"));
		}
	}
	return static_cast<uint16_t>(value);
}

Char StringUtils::symbol(Int code)
{
	if (code < 0 || code > 255) {
		Core::abort(Core::fromUtf8("Код вне диапазона [0..255]"));
		return u'\0';
	} else {
		char buf[2] = { static_cast<char>(code), '\0' };
		charptr p = reinterpret_cast<charptr>(&buf);
		EncodingError encodingError;
		uint32_t val = CP1251CodingTable::dec(p, encodingError);
		if (OutOfTable == encodingError) {
			Core::abort(Core::fromUtf8("Символ с таким кодом не определен в кодировке CP-1251"));
		}
		return static_cast<Char>(val);
	}
}

Char StringUtils::unisymbol(Int code)
{
	if (code < 0 || code > 65535) {
		Core::abort(Core::fromUtf8("Код вне диапазона [0..65535]"));
		return u'\0';
	} else {
		return static_cast<Char>(code);
	}
}

Int StringUtils::find(Int from, const String &substr, const String &s)
{
	if (from < 1) {
		Core::abort(Core::fromUtf8("Индекс меньше 1"));
		return 0;
	}
	size_t start = static_cast<size_t>(from - 1);
	size_t pos = s.find(substr, start);
	if (pos == String::npos) {
		return 0;
	} else {
		return static_cast<Int>(pos + 1);
	}
}

void StringUtils::insert(const String &substr, String &s, Int pos)
{
	if (pos < 1) {
		Core::abort(Core::fromUtf8("Индекс меньше 1"));
	} else if (pos - 1 >= (Int)(s.length())) {
		s.append(substr);
	} else {
		size_t spos = static_cast<size_t>(pos - 1);
		s.insert(spos, substr);
	}
}

void StringUtils::remove(String &s, Int pos, Int count)
{
	if (pos < 1) {
		Core::abort(Core::fromUtf8("Индекс меньше 1"));
		return;
	}
	if (count < 0) {
		Core::abort(Core::fromUtf8("Количество удаляемых символов меньше 0"));
		return;
	}
	if (count == 0) {
		return;
	}
	if (pos - 1 + count > (Int)(s.length())) {
		s.resize(static_cast<size_t>(pos - 1));
	} else {
		s.replace(static_cast<size_t>(pos - 1), static_cast<size_t>(count), String());
	}
}

void StringUtils::replace(
	String &s,
	const String &oldSubstr,
	const String &newSubstr,
	bool all
) {
	size_t pos = 0;
	while (true) {
		pos = s.find(oldSubstr, pos);
		if (pos == String::npos) {
			break;
		}
		s.replace(pos, oldSubstr.length(), newSubstr);
		if (all) {
			pos += newSubstr.length();
		} else {
			break;
		}
	}
}


} // namespace Kumir

