#pragma once

#include <QDateTime>
#include <QLocale>
#include <QString>

namespace FlowerShop::Utils {

/**
 * @brief أدوات معالجة النصوص العربية وتنسيق العملة المصرية والتواريخ
 */
class ArabicUtils {
public:
    /**
     * @brief تطبيع النص العربي لتسهيل البحث الذكي (توحيد الهمزات والتاء المربوطة وحذف التشكيل)
     */
    static QString normalizeArabic(const QString& input) {
        QString out;
        out.reserve(input.size());
        for (const QChar ch : input) {
            const ushort code = ch.unicode();
            // Skip Arabic diacritics (Tashkeel) and Tatweel
            if ((code >= 0x064B && code <= 0x065F) || code == 0x0670 || code == 0x0640) {
                continue;
            }
            switch (code) {
            case 0x0622: // آ
            case 0x0623: // أ
            case 0x0625: // إ
            case 0x0671: // ٱ
                out.append(QChar(0x0627)); // ا
                break;
            case 0x0629: // ة
                out.append(QChar(0x0647)); // ه
                break;
            case 0x0649: // ى
                out.append(QChar(0x064A)); // ي
                break;
            case 0x0624: // ؤ
                out.append(QChar(0x0648)); // و
                break;
            case 0x0626: // ئ
                out.append(QChar(0x064A)); // ي
                break;
            default:
                out.append(ch.toLower());
                break;
            }
        }
        return out.trimmed();
    }

    static bool containsArabicNormalized(const QString& haystack, const QString& needle) {
        const QString normNeedle = normalizeArabic(needle);
        if (normNeedle.isEmpty()) {
            return true;
        }
        return normalizeArabic(haystack).contains(normNeedle, Qt::CaseInsensitive);
    }

    static int compareArabic(const QString& a, const QString& b) {
        const QString na = normalizeArabic(a);
        const QString nb = normalizeArabic(b);
        return QString::localeAwareCompare(na, nb);
    }

    static QString formatCurrency(double amount, const QString& currency = QStringLiteral("ج.م")) {
        const QString formatted = QLocale::c().toString(amount, 'f', 2);
        return formatted + QStringLiteral(" ") + currency;
    }

    static QString formatCompactCurrency(double amount, const QString& currency = QStringLiteral("ج.م")) {
        const bool isWhole = std::abs(amount - std::round(amount)) < 0.005;
        const QString formatted = QLocale::c().toString(amount, 'f', isWhole ? 0 : 2);
        return formatted + QStringLiteral(" ") + currency;
    }

    static QString currentIsoTimestamp() {
        return QDateTime::currentDateTime().toString(Qt::ISODate);
    }

    static QString formatDisplayDateTime(const QString& isoTimestamp) {
        const QDateTime dt = QDateTime::fromString(isoTimestamp, Qt::ISODate);
        if (!dt.isValid()) {
            return isoTimestamp;
        }
        return dt.toString(QStringLiteral("yyyy/MM/dd - hh:mm AP"))
            .replace(QStringLiteral("AM"), QStringLiteral("ص"))
            .replace(QStringLiteral("PM"), QStringLiteral("م"));
    }

    static QString formatDisplayDate(const QString& isoDateOrTimestamp) {
        QDate d = QDate::fromString(isoDateOrTimestamp.left(10), Qt::ISODate);
        if (!d.isValid()) {
            return isoDateOrTimestamp;
        }
        return d.toString(QStringLiteral("yyyy/MM/dd"));
    }
};

} // namespace FlowerShop::Utils
