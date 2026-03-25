#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include "src/compass/CompassChatWidget.h"

/// Демо-приложение: окно с кнопкой "Техподдержка",
/// открывающей встроенный виджет чата Compass.
class DemoWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit DemoWindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
    {
        setWindowTitle("Демо: Виджет техподдержки Compass");
        resize(900, 650);

        auto *central = new QWidget(this);
        setCentralWidget(central);

        auto *mainLayout = new QHBoxLayout(central);

        // ── Левая часть: основное приложение ──
        auto *appWidget = new QWidget(this);
        auto *appLayout = new QVBoxLayout(appWidget);

        auto *titleLabel = new QLabel("Ваше основное приложение", appWidget);
        titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #333;");
        titleLabel->setAlignment(Qt::AlignCenter);
        appLayout->addWidget(titleLabel);

        auto *descLabel = new QLabel(
            "Это демонстрация встраивания виджета техподдержки\n"
            "на базе корпоративного мессенджера Compass.\n\n"
            "Нажмите кнопку справа, чтобы открыть чат.\n\n"
            "При первом запуске вам будет предложено\n"
            "войти или зарегистрироваться.\n"
            "Сессия сохраняется между запусками.",
            appWidget);
        descLabel->setStyleSheet("font-size: 14px; color: #666;");
        descLabel->setAlignment(Qt::AlignCenter);
        descLabel->setWordWrap(true);
        appLayout->addWidget(descLabel);

        appLayout->addStretch();

        // Кнопка открытия чата
        m_toggleButton = new QPushButton("Техподдержка", appWidget);
        m_toggleButton->setFixedSize(200, 44);
        m_toggleButton->setStyleSheet(
            "QPushButton {"
            "  background-color: #1976D2;"
            "  color: white;"
            "  border: none;"
            "  border-radius: 22px;"
            "  font-size: 15px;"
            "  font-weight: bold;"
            "}"
            "QPushButton:hover { background-color: #1565C0; }"
        );
        auto *btnLayout = new QHBoxLayout();
        btnLayout->addStretch();
        btnLayout->addWidget(m_toggleButton);
        btnLayout->addStretch();
        appLayout->addLayout(btnLayout);
        appLayout->addSpacing(20);

        mainLayout->addWidget(appWidget, 1);

        // ── Правая часть: виджет чата ──
        m_chatContainer = new QWidget(this);
        m_chatContainer->setFixedWidth(400);
        m_chatContainer->setStyleSheet(
            "QWidget { background-color: #F5F5F5; border-left: 1px solid #E0E0E0; }");
        auto *chatLayout = new QVBoxLayout(m_chatContainer);
        chatLayout->setContentsMargins(0, 0, 0, 0);

        // Создаём виджет чата (без имени гостя — теперь авторизация через email)
        m_chatWidget = new Compass::ChatWidget(
            "compass.stratasolutions.ru",  // домен
            "uCPHD76v",                     // хэш приглашения
            m_chatContainer
        );

        chatLayout->addWidget(m_chatWidget);
        m_chatContainer->hide(); // скрыт по умолчанию

        mainLayout->addWidget(m_chatContainer);

        // Подключаем кнопку
        connect(m_toggleButton, &QPushButton::clicked, this, &DemoWindow::toggleChat);

        // Подключаем сигналы виджета
        connect(m_chatWidget, &Compass::ChatWidget::statusChanged,
                this, &DemoWindow::onChatStatusChanged);
        connect(m_chatWidget, &Compass::ChatWidget::errorOccurred,
                this, [](const QString &err) {
            qWarning() << "Chat error:" << err;
        });
    }

private slots:
    void toggleChat()
    {
        if (m_chatContainer->isVisible()) {
            m_chatContainer->hide();
            m_toggleButton->setText("Техподдержка");
        } else {
            m_chatContainer->show();
            m_toggleButton->setText("Закрыть чат");

            // Инициализируем при первом открытии
            if (!m_chatInitialized) {
                m_chatWidget->initialize();
                m_chatInitialized = true;
            }
        }
    }

    void onChatStatusChanged(Compass::ChatWidget::Status status)
    {
        switch (status) {
        case Compass::ChatWidget::Connected:
            m_toggleButton->setStyleSheet(
                "QPushButton {"
                "  background-color: #4CAF50; color: white;"
                "  border: none; border-radius: 22px;"
                "  font-size: 15px; font-weight: bold;"
                "}"
                "QPushButton:hover { background-color: #43A047; }"
            );
            break;
        case Compass::ChatWidget::Error:
            m_toggleButton->setStyleSheet(
                "QPushButton {"
                "  background-color: #F44336; color: white;"
                "  border: none; border-radius: 22px;"
                "  font-size: 15px; font-weight: bold;"
                "}"
                "QPushButton:hover { background-color: #E53935; }"
            );
            break;
        default:
            break;
        }
    }

private:
    QPushButton *m_toggleButton;
    QWidget *m_chatContainer;
    Compass::ChatWidget *m_chatWidget;
    bool m_chatInitialized = false;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("CompassSupportChat");
    app.setOrganizationName("StrataSolutions");

    // Стиль приложения
    app.setStyleSheet(
        "QMainWindow { background-color: #FAFAFA; }"
    );

    DemoWindow window;
    window.show();

    return app.exec();
}

#include "main.moc"
