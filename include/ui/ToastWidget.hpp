#pragma once

#include <QFrame>
#include <QLabel>
#include <QPropertyAnimation>
#include <QTimer>

namespace FlowerShop::UI {

enum class ToastType {
    Success,
    Info,
    Warning,
    Error
};

/**
 * @brief إشعار عائم خفيف (Toast Notification) بتأثير ظهور واختفاء سلس
 */
class ToastWidget : public QFrame {
    Q_OBJECT

public:
    explicit ToastWidget(QWidget* parent = nullptr);

    void showMessage(const QString& message, ToastType type = ToastType::Success, int durationMs = 2600);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void reposition();

    QLabel* iconLbl_ = nullptr;
    QLabel* textLbl_ = nullptr;
    QTimer* hideTimer_ = nullptr;
    QPropertyAnimation* fadeAnim_ = nullptr;
};

} // namespace FlowerShop::UI
