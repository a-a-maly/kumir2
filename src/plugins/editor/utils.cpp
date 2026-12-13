#include "utils.h"

#include <QApplication>
#include <QLocale>

#ifdef Q_OS_WIN32
#   ifndef NOMINMAX
#       define NOMINMAX
#   endif
#   include <windows.h>
#endif

#if (defined(Q_WS_X11) || defined(Q_OS_LINUX)) && QT_VERSION < 0x060000
#   include <QX11Info>
#   include <X11/XKBlib.h>
#   include <X11/Xatom.h>
#endif

#ifdef Q_OS_MACX
#   include "mac-util.h"
#endif

namespace Editor
{

bool Utils::isRussianLayout()
{
	bool result = false;
#if defined(Q_WS_X11) || defined(Q_OS_LINUX)
#if QT_VERSION < 0x050000
	// Qt4 implementation
	QString keybLang = QApplication::keyboardInputLocale().name();
	result = keybLang.contains("ru");
#else
	// Qt5 implementation
	QInputMethod *inputMethod = QApplication::inputMethod();
	QString keybLang = inputMethod->locale().name();
	result = keybLang.contains("ru");
#if QT_VERSION < 0x060000
	Display *d = QX11Info::display();
	if (d && !result) {  // Might be variant of main input method
		// solution found at: http://www.linux.org.ru/forum/development/12852504
		XkbStateRec xkbState;
		XkbGetState(d, XkbUseCoreKbd, &xkbState);
		Atom real_prop_type;
		int fmt;
		unsigned long nitems, extra_bytes;
		char *prop_data = NULL;
		Atom rules_atom = XInternAtom(d, "_XKB_RULES_NAMES", False);
		XGetWindowProperty(d, DefaultRootWindow(d), rules_atom, 0L, 1024,
			False, XA_STRING, &real_prop_type, &fmt, &nitems, &extra_bytes, (unsigned char **)(void *) &prop_data);
		QStringList names;
		for (char *p = prop_data; p - prop_data < (long)nitems && p != NULL; p += strlen(p) + 1) {
			names.append(p);
		}
		if (names.count() > 3) {
			names = names[2].split(",");
		}
		XFree(prop_data);
		keybLang = names[xkbState.group];
		result = keybLang.contains("ru");
	}
#endif
#endif
#endif // X11

#ifdef Q_OS_WIN32
	HKL l = GetKeyboardLayout(0);
	result = unsigned(l) == 0x4190419;
#endif
#ifdef Q_OS_MACX
	result = EditorMacUtil::isRussianLayout();
#endif
	return result;
}

bool Utils::isCapsLock()
{
	bool result = false;
#if (defined(Q_WS_X11) || defined(Q_OS_LINUX)) && QT_VERSION < 0x060000
	Display *d = QX11Info::display();
	if (d) {
		unsigned n;
		XkbGetIndicatorState(d, XkbUseCoreKbd, &n);
		result = (n & 0x01) == 1;
	}
#endif
#ifdef Q_OS_WIN32
	result = GetKeyState(VK_CAPITAL) == 1;
#endif
#ifdef Q_OS_MACX
	result = EditorMacUtil::isCapsLock();
#endif
	return result;
}

bool Utils::altKeyPressed = false;
bool Utils::shiftKeyPressed = false;

QString Utils::textByKey(Qt::Key key,
	const QString &sourceKeyText,
	bool shiftPressed,
	bool /*teacherMode*/
)
{

	Q_UNUSED(shiftPressed);
	QString keyText = sourceKeyText;
	if (altKeyPressed && key == Qt::Key_1) {
		keyText = "|";
	} else if (/*teacherMode && */altKeyPressed && key == Qt::Key_2) {
		keyText = "@";
	} else if (/*teacherMode && */altKeyPressed && key == Qt::Key_3) {
		keyText = "#";
	} else if (/*teacherMode && */altKeyPressed && key == Qt::Key_5) {
		keyText = "%";
	} else if (altKeyPressed && key == Qt::Key_Equal) {
		keyText = ":=";
	} else if (altKeyPressed && isRussianLayout()) {
		if (keyText.toLower() == QString::fromUtf8("й")) {
			keyText = "q";
		} else if (keyText.toLower() == QString::fromUtf8("ц")) {
			keyText = "w";
		} else if (keyText.toLower() == QString::fromUtf8("у")) {
			keyText = "e";
		} else if (keyText.toLower() == QString::fromUtf8("к")) {
			keyText = "r";
		} else if (keyText.toLower() == QString::fromUtf8("е")) {
			keyText = "t";
		} else if (keyText.toLower() == QString::fromUtf8("н")) {
			keyText = "y";
		} else if (keyText.toLower() == QString::fromUtf8("г")) {
			keyText = "u";
		} else if (keyText.toLower() == QString::fromUtf8("ш")) {
			keyText = "i";
		} else if (keyText.toLower() == QString::fromUtf8("щ")) {
			keyText = "o";
		} else if (keyText.toLower() == QString::fromUtf8("з")) {
			keyText = "p";
		} else if (keyText.toLower() == QString::fromUtf8("х")) {
			keyText = shiftPressed ? "{" : "[";
		} else if (keyText.toLower() == QString::fromUtf8("ъ")) {
			keyText = shiftPressed ? "}" : "]";
		}

		else if (keyText.toLower() == QString::fromUtf8("ф")) {
			keyText = "a";
		} else if (keyText.toLower() == QString::fromUtf8("ы")) {
			keyText = "s";
		} else if (keyText.toLower() == QString::fromUtf8("в")) {
			keyText = "d";
		} else if (keyText.toLower() == QString::fromUtf8("а")) {
			keyText = "f";
		} else if (keyText.toLower() == QString::fromUtf8("п")) {
			keyText = "g";
		} else if (keyText.toLower() == QString::fromUtf8("р")) {
			keyText = "h";
		} else if (keyText.toLower() == QString::fromUtf8("о")) {
			keyText = "j";
		} else if (keyText.toLower() == QString::fromUtf8("л")) {
			keyText = "k";
		} else if (keyText.toLower() == QString::fromUtf8("д")) {
			keyText = "l";
		} else if (keyText.toLower() == QString::fromUtf8("ж")) {
			keyText = shiftPressed ? ":" : ";";
		} else if (keyText.toLower() == QString::fromUtf8("э")) {
			keyText = shiftPressed ? "\"" : "'";
		}

		else if (keyText.toLower() == QString::fromUtf8("я")) {
			keyText = "z";
		} else if (keyText.toLower() == QString::fromUtf8("ч")) {
			keyText = "x";
		} else if (keyText.toLower() == QString::fromUtf8("с")) {
			keyText = "c";
		} else if (keyText.toLower() == QString::fromUtf8("м")) {
			keyText = "v";
		} else if (keyText.toLower() == QString::fromUtf8("и")) {
			keyText = "b";
		} else if (keyText.toLower() == QString::fromUtf8("т")) {
			keyText = "n";
		} else if (keyText.toLower() == QString::fromUtf8("ь")) {
			keyText = "m";
		} else if (keyText.toLower() == QString::fromUtf8("б")) {
			keyText = shiftPressed ? "<" : ",";
		} else if (keyText.toLower() == QString::fromUtf8("ю")) {
			keyText = shiftPressed ? ">" : ".";
		} else if (keyText.toLower() == QString::fromUtf8("ё")) {
			keyText = shiftPressed ? "~" : "`";
		} else if (keyText == "." || keyText == ",") {
			keyText = shiftPressed ? "?" : "/";
		}

		if ((shiftPressed && !isCapsLock()) || (!shiftPressed && isCapsLock())) {
			keyText = keyText.toUpper();
		}
	} else if (altKeyPressed && !isRussianLayout()) {
		if (key == Qt::Key_Q) {
			keyText = QString::fromUtf8("й");
		} else if (key == Qt::Key_W) {
			keyText = QString::fromUtf8("ц");
		} else if (key == Qt::Key_E) {
			keyText = QString::fromUtf8("у");
		} else if (key == Qt::Key_R) {
			keyText = QString::fromUtf8("к");
		} else if (key == Qt::Key_T) {
			keyText = QString::fromUtf8("е");
		} else if (key == Qt::Key_Y) {
			keyText = QString::fromUtf8("н");
		} else if (key == Qt::Key_U) {
			keyText = QString::fromUtf8("г");
		} else if (key == Qt::Key_I) {
			keyText = QString::fromUtf8("ш");
		} else if (key == Qt::Key_O) {
			keyText = QString::fromUtf8("щ");
		} else if (key == Qt::Key_P) {
			keyText = QString::fromUtf8("з");
		} else if (key == Qt::Key_BraceLeft || key == Qt::Key_BracketLeft) {
			keyText = QString::fromUtf8("х");
		} else if (key == Qt::Key_BraceRight || key == Qt::Key_BracketRight) {
			keyText = QString::fromUtf8("ъ");
		} else if (key == Qt::Key_A) {
			keyText = QString::fromUtf8("ф");
		} else if (key == Qt::Key_S) {
			keyText = QString::fromUtf8("ы");
		} else if (key == Qt::Key_D) {
			keyText = QString::fromUtf8("в");
		} else if (key == Qt::Key_F) {
			keyText = QString::fromUtf8("а");
		} else if (key == Qt::Key_G) {
			keyText = QString::fromUtf8("п");
		} else if (key == Qt::Key_H) {
			keyText = QString::fromUtf8("р");
		} else if (key == Qt::Key_J) {
			keyText = QString::fromUtf8("о");
		} else if (key == Qt::Key_K) {
			keyText = QString::fromUtf8("л");
		} else if (key == Qt::Key_L) {
			keyText = QString::fromUtf8("д");
		} else if (key == Qt::Key_Semicolon || key == Qt::Key_Colon) {
			keyText = QString::fromUtf8("ж");
		} else if (key == Qt::Key_QuoteDbl || key == Qt::Key_Apostrophe) {
			keyText = QString::fromUtf8("э");
		} else if (key == Qt::Key_Z) {
			keyText = QString::fromUtf8("я");
		} else if (key == Qt::Key_X) {
			keyText = QString::fromUtf8("ч");
		} else if (key == Qt::Key_C) {
			keyText = QString::fromUtf8("с");
		} else if (key == Qt::Key_V) {
			keyText = QString::fromUtf8("м");
		} else if (key == Qt::Key_B) {
			keyText = QString::fromUtf8("и");
		} else if (key == Qt::Key_N) {
			keyText = QString::fromUtf8("т");
		} else if (key == Qt::Key_M) {
			keyText = QString::fromUtf8("ь");
		} else if (key == Qt::Key_Comma || key == Qt::Key_Less) {
			keyText = QString::fromUtf8("б");
		} else if (key == Qt::Key_Period || key == Qt::Key_Greater) {
			keyText = QString::fromUtf8("ю");
		} else if (key == Qt::Key_QuoteLeft || key == Qt::Key_AsciiTilde) {
			keyText = QString::fromUtf8("ё");
		} else if (key == Qt::Key_Slash || key == Qt::Key_Question) {
			keyText = shiftPressed ? "," : ".";
		}

		if ((shiftPressed && !isCapsLock()) || (!shiftPressed && isCapsLock())) {
			keyText = keyText.toUpper();
		}

	}
	return keyText;
}

QChar Utils::latinKey(const QChar &cyrillicKey)
{
	if (cyrillicKey.toLower() == QString::fromUtf8("й")[0]) {
		return 'q';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ц")[0]) {
		return 'w';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("у")[0]) {
		return 'e';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("к")[0]) {
		return 'r';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("е")[0]) {
		return 't';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("н")[0]) {
		return 'y';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("г")[0]) {
		return 'u';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ш")[0]) {
		return 'i';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("щ")[0]) {
		return 'o';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("з")[0]) {
		return 'p';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("х")[0]) {
		return '[';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ъ")[0]) {
		return ']';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ф")[0]) {
		return 'a';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ы")[0]) {
		return 's';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("в")[0]) {
		return 'd';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("а")[0]) {
		return 'f';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("п")[0]) {
		return 'g';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("р")[0]) {
		return 'h';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("о")[0]) {
		return 'j';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("л")[0]) {
		return 'k';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("д")[0]) {
		return 'l';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ж")[0]) {
		return ';';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("э")[0]) {
		return '\'';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("я")[0]) {
		return 'z';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ч")[0]) {
		return 'x';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("с")[0]) {
		return 'c';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("м")[0]) {
		return 'v';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("и")[0]) {
		return 'b';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("т")[0]) {
		return 'n';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ь")[0]) {
		return 'm';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("б")[0]) {
		return ',';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ю")[0]) {
		return '.';
	} else if (cyrillicKey.toLower() == QString::fromUtf8("ё")[0]) {
		return '`';
	} else {
		return cyrillicKey.toLower();
	}
}

QChar Utils::cyrillicKey(const QChar &latinKey)
{
	if (latinKey.toLower() == QString::fromLatin1("q")[0]) {
		return QString::fromUtf8("й")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("w")[0]) {
		return QString::fromUtf8("ц")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("e")[0]) {
		return QString::fromUtf8("у")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("r")[0]) {
		return QString::fromUtf8("к")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("t")[0]) {
		return QString::fromUtf8("е")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("y")[0]) {
		return QString::fromUtf8("н")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("u")[0]) {
		return QString::fromUtf8("г")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("i")[0]) {
		return QString::fromUtf8("ш")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("o")[0]) {
		return QString::fromUtf8("щ")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("p")[0]) {
		return QString::fromUtf8("з")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("[")[0]) {
		return QString::fromUtf8("х")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("]")[0]) {
		return QString::fromUtf8("ъ")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("a")[0]) {
		return QString::fromUtf8("ф")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("s")[0]) {
		return QString::fromUtf8("ы")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("d")[0]) {
		return QString::fromUtf8("в")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("f")[0]) {
		return QString::fromUtf8("а")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("g")[0]) {
		return QString::fromUtf8("п")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("h")[0]) {
		return QString::fromUtf8("р")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("j")[0]) {
		return QString::fromUtf8("о")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("k")[0]) {
		return QString::fromUtf8("л")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("l")[0]) {
		return QString::fromUtf8("д")[0];
	} else if (latinKey.toLower() == QString::fromLatin1(";")[0]) {
		return QString::fromUtf8("ж")[0];
	} else if (latinKey.toLower() == QString::fromUtf8("э")[0]) {
		return '\'';
	} else if (latinKey.toLower() == QString::fromLatin1("z")[0]) {
		return QString::fromUtf8("я")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("x")[0]) {
		return QString::fromUtf8("ч")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("c")[0]) {
		return QString::fromUtf8("с")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("v")[0]) {
		return QString::fromUtf8("м")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("b")[0]) {
		return QString::fromUtf8("и")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("n")[0]) {
		return QString::fromUtf8("т")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("m")[0]) {
		return QString::fromUtf8("ь")[0];
	} else if (latinKey.toLower() == QString::fromLatin1(",")[0]) {
		return QString::fromUtf8("б")[0];
	} else if (latinKey.toLower() == QString::fromLatin1(".")[0]) {
		return QString::fromUtf8("ю")[0];
	} else if (latinKey.toLower() == QString::fromLatin1("`")[0]) {
		return QString::fromUtf8("ё")[0];
	} else {
		return latinKey.toLower();
	}
}

} // namespace Editor
