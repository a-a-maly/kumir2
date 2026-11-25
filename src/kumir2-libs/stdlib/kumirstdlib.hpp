#ifndef KUMIRSTDLIB_H
#define KUMIRSTDLIB_H

#include "kstdlib_dll.h"
#include "encodings.hpp"

#include <stdio.h>
#include <deque>


namespace Kumir
{

typedef wchar_t Char;
typedef std::wstring String;
typedef double Real;
typedef int64_t Int;

inline String &operator+(String &s1, const /*utf8*/ char *s2)
{
	EncodingError encodingError;
	String us2 = Coder::decode(UTF8, std::string(s2), encodingError);
	s1.append(us2);
	return s1;
}

struct FileType {
	enum OpenMode { NotOpen, Read, Write, Append };
	enum SpecialType { RegularFile, Console };

	FileType()
	{
		valid = false;
		mode = NotOpen;
		type = RegularFile;
		autoClose = false;
		handle = 0;
	}

	void setName(const String &name)
	{
		fullPath = name;
	}

	String getName() const
	{
		return fullPath;
	}

	void setMode(OpenMode m)
	{
		mode = int(m);
	}

	OpenMode getMode() const
	{
		return OpenMode(mode);
	}

	SpecialType getType() const
	{
		return SpecialType(type);
	}

	void setType(SpecialType t)
	{
		type = int(t);
	}

	bool isValid() const
	{
		return valid;
	}

	void invalidate()
	{
		valid = false;
		handle = 0;
	}

	bool operator==(const FileType &other) const
	{
		return other.fullPath == fullPath;
	}

	bool operator!=(const FileType &other) const
	{
		return other.fullPath != fullPath;
	}

	String fullPath;
	Int mode;
	Int type;
	bool valid;
	bool autoClose;
	FILE *handle;
};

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

	static String fromEncoding(Encoding enc, const std::string &s)
	{
		EncodingError encodingError;
		String result = Coder::decode(enc, s, encodingError);
		return result;
	}

	static std::string toEncoding(Encoding enc, const String &s)
	{
		EncodingError encodingError;
		std::string result = Coder::encode(enc, s, encodingError);
		return result;
	}

	static String fromAscii(const std::string &s)
	{
		return fromEncoding(ASCII, s);
	}

	static std::string toAscii(const String &s)
	{
		return toEncoding(ASCII, s);
	}

	static String fromUtf8(const std::string &s)
	{
		return fromEncoding(UTF8, s);
	}

	static std::string toUtf8(const String &s)
	{
		return toEncoding(UTF8, s);
	}

	static std::string toLowerCase(const std::string &s);
	static std::string toUpperCase(const std::string &s);

	static std::wstring toLowerCaseW(const std::wstring &s);
	static std::wstring toUpperCaseW(const std::wstring &s);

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
private:
	static unsigned int get_max();
	static unsigned int get_sample();

public:
	static void init();
	static void finalize() {}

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

	static String toLowerCase(const String &s)
	{
		return Core::toLowerCaseW(s);
	}

	static String toUpperCase(const String &s)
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

class KS_DLL AbstractInputBuffer
{
protected:
	~AbstractInputBuffer();

public:
	virtual bool readRawChar(Char &ch) = 0;
	virtual void pushLastCharBack() = 0;
	virtual void clear() = 0;
};

class KS_DLL AbstractOutputBuffer
{
protected:
	~AbstractOutputBuffer();

public:
	virtual void writeRawString(const String &) = 0;
};

class KS_DLL Files
{
	static bool isOpenedFiles();

public:
	AbstractInputBuffer *getConsoleInputBuffer();
	static void setConsoleInputBuffer(AbstractInputBuffer *b);

	AbstractOutputBuffer *getConsoleOutputBuffer();
	static void setConsoleOutputBuffer(AbstractOutputBuffer *b);

	static void init();
	static void finalize();

	static void setFileEncoding(const String &enc);

	static String getAbsolutePath(const String &fileName);
	static String CurrentWorkingDirectory();


	static String getNormalizedPath(const String &path, Char sep);
	static bool canOpenForRead(const String &path);
	static bool canOpenForWrite(const String &path);

	static bool exist(const String &fileName);
	static bool isDirectory(const String &fileName);
	static bool unlink(const String &fileName);
	static bool rmdir(const String &fileName);
	static bool mkdir(const String &fileName);

	static FileType getConsoleBuffer();

	static FileType open(
		const String &shortName,
		FileType::OpenMode mode,
		bool remember,
		FILE **fh
	);

	static void close(const FileType &key);

	static void reset(FileType &key);
	static bool eof(const FileType &key);
	static bool hasData(const FileType &key);

	static bool overloadedStdIn();
	static bool overloadedStdOut();

	static FILE *getAssignedIn();
	static FILE *getAssignedOut();

	static void assignInStream (String fileName);
	static void assignOutStream(String fileName);
};


class KS_DLL IO
{
public:
	enum StreamType { File, InternalBuffer, ExternalBuffer };

	class KS_DLL OutputStream
	{
	public:
		OutputStream()
		{
			streamType_ = InternalBuffer;
			file = 0;
			encoding = UTF8;
			buffer.reserve(10);
			externalBuffer_ = 0;
		}

		OutputStream(FILE *f, Encoding enc);

		OutputStream(AbstractOutputBuffer *buffer)
		{
			streamType_ = ExternalBuffer;
			file = 0;
			encoding = UTF8;
			externalBuffer_ = buffer;
		}

		StreamType type() const { return streamType_; }
		const String &getBuffer() const { return buffer; }

		void writeRawString(const String &s);

	private:
		StreamType streamType_;
		FILE *file;
		Encoding encoding;
		String buffer;
		AbstractOutputBuffer *externalBuffer_;
	};


	class KS_DLL InputStream
	{
	public:
		InputStream()
		{
			streamType_ = InternalBuffer;
			file_ = 0;
			encoding_ = UTF8;
			errStart_ = 0;
			errLength_ = 0;
			currentPosition_ = 0;
			externalBuffer_ = 0;
		}

		InputStream(const String &b)
		{
			streamType_ = InternalBuffer;
			file_ = 0;
			encoding_ = UTF8;
			errStart_ = 0;
			errLength_ = 0;
			buffer_ = b;
			currentPosition_ = 0;
			externalBuffer_ = 0;
		}

		InputStream(AbstractInputBuffer *buffer)
		{
			streamType_ = ExternalBuffer;
			file_ = 0;
			encoding_ = UTF8;
			errStart_ = 0;
			errLength_ = 0;
			currentPosition_ = 0;
			externalBuffer_ = buffer;
		}

		InputStream(FILE *f, Encoding enc);

		StreamType type() const { return streamType_; }
		long currentPosition() const { return currentPosition_; }

		void getError(String &text, int &start, int &len) const
		{
			text = error_;
			start = errStart_;
			len = errLength_;
		}

		void setError(const String &err)
		{
			if (type() != InternalBuffer) {
				Core::abort(err);
			} else {
				error_ = err;
			}
		}

		bool hasError() const
		{
			if (type() != InternalBuffer) {
				return Core::getError().length() > 0;
			} else {
				return error_.length() > 0;
			}
		}

		bool readRawChar(Char &x);
		void pushLastCharBack();
		String readUntil(const String &delimeters);
		void skipDelimiters(const String &delim = String());

	private:
		void markPossibleErrorStart()
		{
			errStart_ = currentPosition_;
			errLength_ = 0;
			error_.clear();
		}

		StreamType streamType_;
		FILE *file_;
		long currentPosition_;
		Encoding encoding_;
		String buffer_;
		String error_;
		int errStart_;
		int errLength_;
		//char lastCharBuffer_[3];
		Char lastChar_;
		int8_t lastCharLength_;
		bool lastCharHere_;
		AbstractInputBuffer *externalBuffer_;
	}; // end inner class InputStream


private:
	// Format parsing function
	static StringList splitIntoLexemsByDelimeter(
		const String &s,
		Char delim = Char(':')
	);

	static String readWord(InputStream &is);

public:

	// Generic functions to be in use while input from GUI
	static String readString(InputStream &is);
	static String readLine(InputStream &is);
	static Char readChar(InputStream &is);
	static Int readInteger(InputStream &is);
	static Real readReal(InputStream &is);
	static bool readBool(InputStream &is);

	static void writeString(OutputStream &os, const String &str, int width);
	static void writeChar(OutputStream &os, const Char &chr, int width);
	static void writeInteger(OutputStream &os, Int value, int width);
	static void writeReal(OutputStream &os, Real value, int width, int decimals);
	static void writeBool(OutputStream &os, bool value, int width);

	// Actual functions to be in use while input from stream

	static void setLocaleEncoding(Encoding enc);
	static InputStream makeInputStream(FileType fileNo, bool fromStdIn);
	static OutputStream makeOutputStream(FileType fileNo, bool toStdOut);

	static String readString(FileType fileNo = FileType(), bool fromStdIn = true);
	static String readLine(FileType fileNo = FileType(), bool fromStdIn = true);
	static Char readChar(FileType fileNo = FileType(), bool fromStdIn = true);
	static Int readInteger(FileType fileNo = FileType(), bool fromStdIn = true);
	static Real readReal(FileType fileNo = FileType(), bool fromStdIn = true);
	static bool readBool(FileType fileNo = FileType(), bool fromStdIn = true);

	static void writeString(int width, const String &value, FileType fileNo = FileType(), bool toStdOut = true);
	static void writeChar(int width, Char value, FileType fileNo = FileType(), bool toStdOut = true);
	static void writeInteger(int width, Int value, FileType fileNo = FileType(), bool toStdOut = true);
	static void writeReal(int width, int decimals, Real value, FileType fileNo = FileType(), bool toStdOut = true);
	static void writeBool(int width, bool value, FileType fileNo = FileType(), bool toStdOut = true);

}; // end class IO


class KS_DLL System
{
public:
	static void init() {}
	static void finalize() {}

	static Int time();
};

inline void initStandardLibrary()
{
	Core::init();
	Math::init();
	Random::init();
	Converter::init();
	StringUtils::init();
	Files::init();
	System::init();
}

inline void finalizeStandardLibrary()
{
	Core::finalize();
	Math::finalize();
	Random::finalize();
	Converter::finalize();
	StringUtils::finalize();
	Files::finalize();
	System::finalize();
}


} // namespace Kumir

#endif // KUMIRSTDLIB_H
