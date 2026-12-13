#ifndef KUMIRANALIZER_KUMFILEHANDLER_H
#define KUMIRANALIZER_KUMFILEHANDLER_H

#include <QObject>
#include <QTextCodec>
#include <QStringConverter>
#include <kumir2/analizer_sourcefileinterface.h>

namespace KumirAnalizer {

using namespace Shared::Analizer;

class KumFileHandler
        : public QObject
        , public SourceFileInterface
{
    Q_OBJECT
    Q_INTERFACES(Shared::Analizer::SourceFileInterface)

public:
    explicit KumFileHandler(QObject *parent = 0);

    QString toString(const Data & data) const;
    Data fromString(const QString & string) const;

    // KumFile implementation supports UTF-8 (no BOM), UTF-16 with BOM and
    // legacy Kumir 1.x UTF-16 without BOM. UTF-8 is preferred because modern
    // .kum files are UTF-8, while UTF-16 is auto-detected or used as fallback.
    inline Data fromBytes(const QByteArray & bytes, const QString & forceEncoding = "") const {
        QByteArray bytesCopy(bytes);
        QString string;
        if (forceEncoding.length() > 0) {
            QTextCodec *codec = QTextCodec::codecForName(forceEncoding.toLatin1());
            string = codec ? codec->toUnicode(bytesCopy) : QString::fromUtf8(bytesCopy);
        } else if (bytesCopy.startsWith("\xFF\xFE") || bytesCopy.startsWith("\xFE\xFF")) {
            QTextStream stream(&bytesCopy);
            stream.setEncoding(QStringConverter::Utf16);
            stream.setAutoDetectUnicode(true);
            string = stream.readAll();
        } else {
            QByteArray utf8 = bytesCopy;
            if (utf8.startsWith("\xEF\xBB\xBF")) {
                utf8.remove(0, 3);
            }
            QStringDecoder decoder(QStringDecoder::Utf8);
            string = decoder.decode(utf8);
            if (decoder.hasError()) {
                QTextStream stream(&bytesCopy);
                stream.setEncoding(QStringConverter::Utf16);
                stream.setAutoDetectUnicode(true);
                string = stream.readAll();
            }
        }
        return fromString(string);
    }
private:
    static QString& trimLeadingSpaces(QString &line);
};

} // namespace KumirAnalizer

#endif // KUMIRANALIZER_KUMFILEHANDLER_H
