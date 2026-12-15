#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QString>
#include <QDateTime>

namespace FlowerShop::Utils {

/**
 * @brief أدوات إدارة المسارات النسبية للموارد والصور وقاعدة البيانات
 * Ensures portable relative paths across restarts and different Windows install locations.
 */
class PathUtils {
public:
    /**
     * @brief تحديد المجلد الأساسي للتطبيق (البحث عن assets/ أو استخدام مجلد التشغيل)
     */
    static QString resolveAppRoot() {
        QDir dir(QCoreApplication::applicationDirPath());
        for (int depth = 0; depth < 5; ++depth) {
            if (dir.exists(QStringLiteral("assets")) && dir.exists(QStringLiteral("CMakeLists.txt"))) {
                return dir.absolutePath();
            }
            if (dir.exists(QStringLiteral("assets")) && dir.exists(QStringLiteral("data"))) {
                return dir.absolutePath();
            }
            if (!dir.cdUp()) {
                break;
            }
        }
        // Fallback to current working directory if launched from project root
        QDir cwd = QDir::current();
        if (cwd.exists(QStringLiteral("assets"))) {
            return cwd.absolutePath();
        }
        return QCoreApplication::applicationDirPath();
    }

    static QString resolvePath(const QString& maybeRelativePath, const QString& appRoot = QString()) {
        if (maybeRelativePath.isEmpty()) {
            return QString();
        }
        QFileInfo fi(maybeRelativePath);
        if (fi.isAbsolute()) {
            return fi.absoluteFilePath();
        }
        const QString root = appRoot.isEmpty() ? resolveAppRoot() : appRoot;
        return QDir(root).filePath(maybeRelativePath);
    }

    static QString defaultBouquetRelativePath() {
        return QStringLiteral("assets/default_bouquet.png");
    }

    static QString defaultLogoRelativePath() {
        return QStringLiteral("assets/logo.png");
    }

    /**
     * @brief نسخ صورة يختارها المستخدم إلى مجلد data/images/ وإرجاع مسار نسبي آمن
     */
    static QString importManagedImage(const QString& sourceFilePath, const QString& appRoot, QString* outError = nullptr) {
        if (sourceFilePath.isEmpty()) {
            return QString();
        }
        QFileInfo srcInfo(sourceFilePath);
        if (!srcInfo.exists() || !srcInfo.isFile()) {
            if (outError) {
                *outError = QStringLiteral("ملف الصورة المختار غير موجود.");
            }
            return QString();
        }

        const QString ext = srcInfo.suffix().toLower();
        if (ext != QStringLiteral("png") && ext != QStringLiteral("jpg") && ext != QStringLiteral("jpeg")) {
            if (outError) {
                *outError = QStringLiteral("صيغة الصورة غير مدعومة. الصيغ المسموحة: PNG, JPG, JPEG.");
            }
            return QString();
        }

        const QString root = appRoot.isEmpty() ? resolveAppRoot() : appRoot;
        QDir rootDir(root);
        const QString imagesRelDir = QStringLiteral("data/images");
        if (!rootDir.mkpath(imagesRelDir)) {
            if (outError) {
                *outError = QStringLiteral("تعذر إنشاء مجلد حفظ الصور.");
            }
            return QString();
        }

        // If already inside managed assets or data/images, return normalized relative path
        const QString absSource = QDir::cleanPath(srcInfo.absoluteFilePath());
        const QString absRoot = QDir::cleanPath(rootDir.absolutePath());
        if (absSource.startsWith(absRoot + QLatin1Char('/'), Qt::CaseInsensitive)) {
            const QString rel = rootDir.relativeFilePath(absSource);
            if (rel.startsWith(QStringLiteral("data/images/"), Qt::CaseInsensitive) ||
                rel.startsWith(QStringLiteral("assets/"), Qt::CaseInsensitive)) {
                return rel;
            }
        }

        const QString uniqueName = QStringLiteral("img_%1_%2.%3")
                                       .arg(QDateTime::currentMSecsSinceEpoch())
                                       .arg(QRandomGenerator::global()->bounded(1000, 9999))
                                       .arg(ext);
        const QString relTarget = imagesRelDir + QLatin1Char('/') + uniqueName;
        const QString absTarget = rootDir.filePath(relTarget);

        if (!QFile::copy(absSource, absTarget)) {
            if (outError) {
                *outError = QStringLiteral("تعذر نسخ الصورة إلى مجلد التطبيق.");
            }
            return QString();
        }
        return relTarget;
    }
};

} // namespace FlowerShop::Utils
