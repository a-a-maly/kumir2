#include "vm_console_handlers.hpp"
#include "kumir2-libs/stdlib/kmath.hpp"


namespace VM {
namespace Console {

static inline void do_output(const std::string &s)
{
	fwrite(s.data(), 1, s.size(), stdout);
}
static inline void do_output(const String &s, Encoding locale)
{
	do_output(Core::toEncoding(locale, s));
}



InputFunctor::InputFunctor() :
	VM::InputFunctor(),
#if defined(WIN32) || defined(_WIN32)
	locale_(CP866),
#else
	locale_(UTF8),
#endif
	customTypeFromString_(nullptr),
	stdin_(IO::makeInputStream(FileType(), true))
{}


bool InputFunctor::operator()(VariableReferencesList alist, Kumir::String *error)
{
	//IO::InputStream stream = IO::makeInputStream(FileType(), true);
	IO::InputStream &stream = stdin_;
	for (size_t i = 0; i < alist.size(); i++) {
		VM::Variable &var = alist[i];
		if (var.baseType() == VM::VT_int) {
			var.setValue(VM::AnyValue(IO::readInteger(stream)));
		} else if (var.baseType() == VM::VT_real) {
			var.setValue(VM::AnyValue(IO::readReal(stream)));
		} else if (var.baseType() == VM::VT_bool) {
			var.setValue(VM::AnyValue(IO::readBool(stream)));
		} else if (var.baseType() == VM::VT_char) {
			var.setValue(VM::AnyValue(IO::readChar(stream)));
		} else if (var.baseType() == VM::VT_string) {
			var.setValue(VM::AnyValue(IO::readLine(stream)));
		} else if (var.baseType() == VM::VT_record) {
			String s = IO::readString(stream);
			if (!stream.hasError()) {
				VM::CustomTypeFromStringFunctor *f =
					customTypeFromString_;
				if (! f) {
					static VM::CustomTypeFromStringFunctor def;
					f = &def;
				}
				const std::string &modAsciiName = var.recordModuleAsciiName();
				const String &modName = var.recordModuleLocalizedName();
				const String &clsName = var.recordClassLocalizedName();
				const std::string &asciiClsName = var.recordClassAsciiName();
				var.setValue((*f)(s, modAsciiName, modName, asciiClsName, clsName, error));
			}
		}

		if (stream.hasError()) {
			int a, b;
			String message;
			stream.getError(message, a, b);
			if (error) {
				error->assign(message);
			}
		}

		if (error && error->length() > 0) {
			break;
		}
	}
	return true;
}

OutputFunctor::OutputFunctor() : VM::OutputFunctor(),
#if defined(WIN32) || defined(_WIN32)
	locale_(CP866),
#else
	locale_(UTF8),
#endif
	customTypeToString_(nullptr)
{}

void OutputFunctor::operator()(
	VariableReferencesList values,
	FormatsList formats, Kumir::String *error
)
{
	IO::OutputStream os;
	for (int i = 0; i < (int)formats.size(); i++) {
		std::pair<int, int> format = formats[i];
		if (values[i].baseType() == VM::VT_int) {
			IO::writeInteger(os, values[i].toInt(), format.first);
		} else if (values[i].baseType() == VM::VT_real) {
			IO::writeReal(os, values[i].toDouble(), format.first, format.second);
		} else if (values[i].baseType() == VM::VT_bool) {
			IO::writeBool(os, values[i].toBool(), format.first);
		} else if (values[i].baseType() == VM::VT_char) {
			IO::writeChar(os, values[i].toChar(), format.first);
		} else if (values[i].baseType() == VM::VT_string) {
			IO::writeString(os, values[i].toString(), format.first);
		} else if (values[i].baseType() == VM::VT_record) {
			VM::CustomTypeToStringFunctor *f =
				customTypeToString_;
			if (! f) {
				static VM::CustomTypeToStringFunctor def;
				f = &def;
			}
			const String repr = (*f)(values[i], error);
			IO::writeString(os, repr, 0);
		}
		if (error && error->length() > 0) {
			return;
		}
	}
	do_output(os.getBuffer(), locale_);
	fflush(stdout);
}

void OutputFunctor::writeRawString(const String &s)
{
	do_output(s, locale_);
	fflush(stdout);
}


ReturnMainValueFunctor::ReturnMainValueFunctor() :
	VM::ReturnMainValueFunctor(),
#if defined(WIN32) || defined(_WIN32)
	locale_(CP866),
#else
	locale_(UTF8),
#endif
	customTypeToString_(nullptr),
	quietMode_(false)
{}

void ReturnMainValueFunctor::operator()(
	const VM::Variable &reference,
	Kumir::String *error
) {
	(void) error;

	if (!reference.isValid()) {
		return;
	}

	VM::CustomTypeToStringFunctor *f = customTypeToString_;
	if (reference.baseType() == VM::VT_record && !f) {
		static VM::CustomTypeToStringFunctor def;
		f = &def;
	}

	if (!quietMode_) {
		do_output(reference.name() + Core::fromAscii(" = "), locale_);
	}

	String repr;
	if (reference.dimension() == 0) {
		if (reference.hasValue()) {
			repr = reference.value().toString();
			if (reference.baseType() == Bytecode::VT_string) {
				repr = Core::fromAscii("\"") + repr + Core::fromAscii("\"");
			} else if (reference.baseType() == Bytecode::VT_char) {
				repr = Core::fromAscii("'") + repr + Core::fromAscii("'");
			}
		}
		do_output(repr, locale_);
	} else if (reference.dimension() == 1) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		do_output("{ ");
		for (int x = bounds[0]; x <= bounds[1]; x++) {
			repr.clear();
			if (reference.hasValue(x)) {
				repr = reference.value(x).toString();
				if (reference.baseType() == Bytecode::VT_string) {
					repr = Core::fromAscii("\"") + repr + Core::fromAscii("\"");
				} else if (reference.baseType() == Bytecode::VT_char) {
					repr = Core::fromAscii("'") + repr + Core::fromAscii("'");
				}
			}
			do_output(repr, locale_);
			if (x < bounds[1]) {
				do_output(", ");
			}
		}
		do_output(" }");
	} else if (reference.dimension() == 2) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		do_output("{ ");
		for (int y = bounds[0]; y <= bounds[1]; y++) {
			do_output("{ ");
			for (int x = bounds[2]; x <= bounds[3]; x++) {
				repr.clear();
				if (reference.hasValue(y, x)) {
					repr = reference.value(y, x).toString();
					if (reference.baseType() == Bytecode::VT_string) {
						repr = Core::fromAscii("\"") + repr + Core::fromAscii("\"");
					} else if (reference.baseType() == Bytecode::VT_char) {
						repr = Core::fromAscii("'") + repr + Core::fromAscii("'");
					}
				}
				do_output(repr, locale_);
				if (x < bounds[1]) {
					do_output(", ");
				}
			}
			do_output(" }");
			if (y < bounds[1]) {
				do_output(", ");
			}
		}
		do_output(" }");
	} else if (reference.dimension() == 3) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		do_output("{ ");
		for (int z = bounds[0]; z <= bounds[1]; z++) {
			do_output("{ ");
			for (int y = bounds[2]; y <= bounds[3]; y++) {
				do_output("{ ");
				for (int x = bounds[4]; x <= bounds[5]; x++) {
					repr.clear();
					if (reference.hasValue(z, y, x)) {
						repr = reference.value(z, y, x).toString();
						if (reference.baseType() == Bytecode::VT_string) {
							repr = Core::fromAscii("\"") + repr + Core::fromAscii("\"");
						} else if (reference.baseType() == Bytecode::VT_char) {
							repr = Core::fromAscii("'") + repr + Core::fromAscii("'");
						}
					}
					do_output(repr, locale_);
					if (x < bounds[1]) {
						do_output(", ");
					}
				}
				do_output(" }");
				if (y < bounds[1]) {
					do_output(", ");
				}
			}
			do_output(" }");
			if (z < bounds[1]) {
				do_output(", ");
			}
		}
		do_output(" }");
	}
	if (true) {
		do_output("\n");
	}
	fflush(stdout);
}

GetMainArgumentFunctor::GetMainArgumentFunctor() :
	VM::GetMainArgumentFunctor(),
	currentArgument_(0),
#if defined(WIN32) || defined(_WIN32)
	locale_(CP866),
#else
	locale_(UTF8),
#endif
	customTypeFromString_(nullptr),
	quietMode_(false),
	stdin_(IO::makeInputStream(FileType(), true))
{}

void GetMainArgumentFunctor::init(const std::deque<std::string> args)
{
	currentArgument_ = 0;
	bool argumentsScope = false;
	for (int i = 1; i < (int) args.size(); i++) {
		const std::string &arg = args[i];
		if (arg.length() == 0) {
			continue;
		}
		if (!argumentsScope) {
			if (arg[0] != '-') {
				// Found not a switch -> it is a program,
				// so next arg is a program argument
				argumentsScope = true;
			}
		} else {
			m_arguments.push_back(Core::fromEncoding(locale_, arg));
		}
	}
}

void GetMainArgumentFunctor::init(int argc, char *argv[])
{
	std::deque<std::string> stringlist;
	for (int i = 0; i < argc; i++) {
		stringlist.push_back(std::string(argv[i]));
	}
	init(stringlist);
}

#define IS_HEX(x) ( (x>='0' && x<='9') || (x>='A' && x<='F') || (x>='a' && x<='f') )

String GetMainArgumentFunctor::decodeHttpStringValue(const std::string &s)
{
	String result;
	size_t cpos = 0;
	std::string utf8string;
	utf8string.reserve(s.length());
	while (cpos < s.length()) {
		if (s[cpos] == '%'
			&& cpos + 2 < s.length()
			&& IS_HEX(s[cpos + 1])
			&& IS_HEX(s[cpos + 2])
		) {
			std::string hexcode = std::string("0x") + s.substr(cpos + 1, 2);
			bool ok;
			int value = Converter::stringToInt(Core::fromAscii(hexcode), ok);
			char ch = (char)value;
			utf8string.push_back(ch);
			cpos += 3;
		} else {
			utf8string.push_back(s[cpos]);
			cpos += 1;
		}

	}
	result = Core::fromUtf8(utf8string);
	return result;
}

bool GetMainArgumentFunctor::readScalarArgument(
	const String &message,
	const String &name,
	VM::ValueType type,
	const std::string &customModuleAsciiName,
	const String &customModuleName,
	const std::string &customTypeAsciiName,
	const String &customTypeLocalizedName,
	VM::AnyValue &val, Kumir::String *error
)
{
	IO::InputStream stream;
	bool foundValue = false;
#if !defined(WIN32) && !defined(_WIN32)
	char *REQUEST_METHOD = getenv("REQUEST_METHOD");
	char *QUERY_STRING = getenv("QUERY_STRING");
	if (REQUEST_METHOD && std::string(REQUEST_METHOD) == std::string("GET") && QUERY_STRING) {
		String query_string = decodeHttpStringValue(std::string(QUERY_STRING));
		StringList pairs = Core::splitString(query_string, Char('&'), true);
		for (size_t i = 0; i < pairs.size(); i++) {
			StringList apair = Core::splitString(pairs[i], Char('='), true);
			if (apair.size() == 2) {
				String aname = apair[0];
				String avalue = apair[1];
				if (aname == name) {
					stream = IO::InputStream(avalue);
					foundValue = true;
					break;
				}
			}
		}
	}
#endif
	if (!foundValue) {
		if (currentArgument_ < m_arguments.size()) {
			stream = IO::InputStream(m_arguments[currentArgument_]);
			currentArgument_ ++;
			foundValue = true;
		}
	}
	if (!foundValue) {
		if (!quietMode_) {
			IO::writeString(0, message);
		}
	}
	if (type == VM::VT_int) {
		val = IO::readInteger(stdin_);
	} else if (type == VM::VT_real) {
		val = IO::readReal(stdin_);
	} else if (type == VM::VT_bool) {
		val = IO::readBool(stdin_);
	} else if (type == VM::VT_char) {
		val = IO::readChar(stdin_);
	} else if (type == VM::VT_string) {
		val = IO::readString(stdin_);
	} else if (type == VM::VT_record) {
		String s = IO::readString(stdin_);
		VM::CustomTypeFromStringFunctor *f = customTypeFromString_;
		if (!f) {
			static VM::CustomTypeFromStringFunctor def;
			f = &def;
		}
		val = (*f)(s, customModuleAsciiName, customModuleName, customTypeAsciiName, customTypeLocalizedName, error);
	}
	if (Core::getError().length() > 0) {
		if (error) {
			error->assign(Core::getError());
		}
	}
	return error ? error->length() == 0 : true; // Core::getError().size()==0;
}

void GetMainArgumentFunctor::operator()(
	VM::Variable &reference,
	Kumir::String *error
) {
	String message = Core::fromUtf8("Введите ") + reference.name();
	static const String errorMessage = Core::fromUtf8("Не все аргументы первого алгоритма введены корректно");
	if (reference.dimension() == 0) {
		message += Core::fromAscii(": ");
		VM::AnyValue val;
		if (readScalarArgument(
				message,
				reference.name(),
				reference.baseType(),
				reference.recordModuleAsciiName(),
				reference.recordModuleLocalizedName(),
				reference.recordClassAsciiName(),
				reference.recordClassLocalizedName(),
				val, error
		)) {
			reference.setValue(val);
		} else {
			if (error) {
				error->assign(errorMessage);
			}
			return;
		}
	} else if (reference.dimension() == 1) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		for (int x = bounds[0]; x <= bounds[1]; x++) {
			VM::AnyValue val;
			message = Core::fromUtf8("Введите ") + reference.name();
			message += Core::fromAscii("[");
			message += Converter::intToString(x);
			message += Core::fromAscii("]: ");
			if (readScalarArgument(
					message,
					reference.name(),
					reference.baseType(),
					reference.recordModuleAsciiName(),
					reference.recordModuleLocalizedName(),
					reference.recordClassAsciiName(),
					reference.recordClassLocalizedName(),
					val, error
			)) {
				reference.setValue(x, val);
			} else {
				if (error) {
					error->assign(errorMessage);
				}
				return;
			}
		}
	} else if (reference.dimension() == 2) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		for (int y = bounds[0]; y <= bounds[1]; y++) {
			for (int x = bounds[2]; x <= bounds[3]; x++) {
				VM::AnyValue val;
				message = Core::fromUtf8("Введите ") + reference.name();
				message += Core::fromAscii("[");
				message += Converter::intToString(y);
				message += Core::fromAscii(",");
				message += Converter::intToString(x);
				message += Core::fromAscii("]: ");
				if (readScalarArgument(message,
						reference.name(),
						reference.baseType(),
						reference.recordModuleAsciiName(),
						reference.recordModuleLocalizedName(),
						reference.recordClassAsciiName(),
						reference.recordClassLocalizedName(),
						val, error)) {
					reference.setValue(y, x, val);
				} else {
					if (error) {
						error->assign(errorMessage);
					}
					return;
				}
			}
		}
	} else if (reference.dimension() == 3) {
		int bounds[7];
		reference.getEffectiveBounds(bounds);
		for (int z = bounds[0]; z <= bounds[1]; z++) {
			for (int y = bounds[2]; y <= bounds[3]; y++) {
				for (int x = bounds[4]; x <= bounds[5]; x++) {
					VM::AnyValue val;
					message = Core::fromUtf8("Введите ") + reference.name();
					message += Core::fromAscii("[");
					message += Converter::intToString(y);
					message += Core::fromAscii(",");
					message += Converter::intToString(x);
					message += Core::fromAscii("]: ");
					if (readScalarArgument(
							message,
							reference.name(),
							reference.baseType(),
							reference.recordModuleAsciiName(),
							reference.recordModuleLocalizedName(),
							reference.recordClassAsciiName(),
							reference.recordClassLocalizedName(),
							val, error
					)) {
						reference.setValue(z, y, x, val);
					} else {
						if (error) {
							error->assign(errorMessage);
						}
						return;
					}
				}
			}
		}
	}
}



} // namespace Console
} // namespace VM

