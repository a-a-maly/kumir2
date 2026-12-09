#ifndef ANALIZER_SOURCEFILEINTERFACE_H
#define ANALIZER_SOURCEFILEINTERFACE_H

#include <QtPlugin>
#include <QSet>
#include <QUrl>
#include <QIODevice>
#include <QTextStream>
#include <QTextCodec>
#include <QStringConverter>

namespace Shared
{

namespace Analizer
{

struct SFData {
	QString visibleText;
	QSet<int> protectedLineNumbers;
	QString hiddenText;
	bool hasHiddenText;
	QString sourceEncoding;
	QByteArray hiddenTextSignature;
	QString canonicalSourceLanguageName; // the same as file suffix after '.'
	QUrl sourceUrl;
};

class SourceFileInterface
{
public:
	typedef Shared::Analizer::SFData Data;

public /*methods*/:

	// Abstract methods to read and write from/to string in language-specific way

	virtual QString toString(const SFData &data) const = 0;
	virtual SFData fromString(const QString &string) const = 0;

	// Generic methods to read and write from/to raw byte array. Default implementation
	// assumes UTF-8 encoding with BOM mark, but it is possible to override

	virtual QByteArray toBytes(
		const SFData &data,
		const QString &forceEncoding = ""
	) const {
		if (forceEncoding.length() > 0) {
			QTextCodec *codec = QTextCodec::codecForName(forceEncoding.toLatin1());
			return codec ? codec->fromUnicode(toString(data)) : toString(data).toUtf8();
		}
		QByteArray buffer;
		QTextStream stream(&buffer, QIODevice::WriteOnly);
		stream.setEncoding(QStringConverter::Utf8);
		stream.setGenerateByteOrderMark(true);
		stream << toString(data);
		stream.flush();
		return buffer;
	}

	virtual SFData fromBytes(
		const QByteArray &bytes,
		const QString &forceEncoding = ""
	) const {
		QByteArray bytesCopy(bytes);
		QString string;
		if (forceEncoding.length() > 0) {
			QTextCodec *codec = QTextCodec::codecForName(forceEncoding.toLatin1());
			string = codec ? codec->toUnicode(bytesCopy) : QString::fromUtf8(bytesCopy);
		} else {
			QTextStream stream(&bytesCopy);
			stream.setEncoding(QStringConverter::Utf8);
			stream.setAutoDetectUnicode(true);
			string = stream.readAll();
		}
		return fromString(string);
	}

};

} // namespace Analizer

} // namespace Shared

Q_DECLARE_INTERFACE(
	Shared::Analizer::SourceFileInterface,
	"kumir2.Analizer.SourceFileInterface"
)

#endif // ANALIZER_SOURCEFILEINTERFACE_H
