#include "ui/MainWindow.h"
#include <QApplication>
#include <QStyleFactory>

namespace {

void applyDarkTheme(QApplication& app) {
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(32, 33, 36));
    darkPalette.setColor(QPalette::WindowText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Base, QColor(25, 25, 25));
    darkPalette.setColor(QPalette::AlternateBase, QColor(35, 35, 35));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::ToolTipText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Text, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Button, QColor(45, 45, 48));
    darkPalette.setColor(QPalette::ButtonText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));

    app.setPalette(darkPalette);

    app.setStyleSheet(
        "QToolTip { color: #ffffff; background-color: #2a2a2a; border: 1px solid #555; }"
        "QGroupBox { font-weight: bold; border: 1px solid #444; border-radius: 4px; margin-top: 8px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; color: #ddd; }"
        "QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {"
        "  background-color: #1e1e1e; border: 1px solid #3e3e3e; border-radius: 3px; padding: 4px; color: #eee; }"
        "QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {"
        "  border: 1px solid #4a90e2; }"
        "QPushButton {"
        "  background-color: #383838; border: 1px solid #4f4f4f; border-radius: 3px; padding: 5px 12px; color: #eee; min-height: 20px; }"
        "QPushButton:hover { background-color: #484848; }"
        "QPushButton:pressed { background-color: #2a2a2a; }"
        "QPushButton:disabled { background-color: #282828; color: #666; border-color: #333; }"
        "QTabWidget::pane { border: 1px solid #444; }"
        "QTabBar::tab { background: #2b2b2b; color: #bbb; padding: 8px 16px; border-top-left-radius: 4px; border-top-right-radius: 4px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #3c3c3c; color: #fff; font-weight: bold; }"
        "QTabBar::tab:hover { background: #333333; }"
        "QProgressBar { border: 1px solid #444; border-radius: 3px; text-align: center; background-color: #222; }"
        "QProgressBar::chunk { background-color: #2b5c8f; border-radius: 2px; }"
        "QSlider::groove:horizontal { border: 1px solid #444; height: 6px; background: #222; border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: #2b5c8f; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #ddd; border: 1px solid #555; width: 14px; margin-top: -4px; margin-bottom: -4px; border-radius: 7px; }"
        "QHeaderView::section { background-color: #2b2b2b; color: #eee; padding: 4px; border: 1px solid #3e3e3e; }"
    );
}

} // namespace

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("SDCppPainter");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("SDCppPainter");

    applyDarkTheme(app);

    MainWindow window;
    window.show();

    return app.exec();
}
