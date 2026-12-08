#ifndef KFILES_HPP
#define KFILES_HPP

#include <stdio.h>

#include "kumirstdlib.hpp"

namespace Kumir
{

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
	static void writeChar(OutputStream &os, Char chr, int width);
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

} // namespace Kumir

#endif // KFILES_HPP
