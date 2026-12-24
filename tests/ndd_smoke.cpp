// Load the built plugin with a portable Notepad-- distribution's own Qt
// and qmyedit DLLs. No installed editor or user files are involved.
#include <pluginGl.h>
#include <qscilexerproperties.h>
#include <qsciscintilla.h>
#include <QAction>
#include <QApplication>
#include <QLibrary>
#include <cstdio>
#include <functional>
#include <string>

using PluginMain = int (*)(QWidget*, const QString&,
    std::function<QsciScintilla*(QWidget*)>,
    std::function<bool(QWidget*, int, void*)>, NDD_PROC_DATA*);
using Sci = QsciScintillaBase;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #expr); \
    return 1; \
} } while (false)

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QLibrary plugin(app.applicationDirPath() + "/plugin/ndd_ini_hotkeys.dll");
    if (!plugin.load()) {
        std::fprintf(stderr, "%s\n", qPrintable(plugin.errorString()));
        return 1;
    }
    const auto identify = reinterpret_cast<NDD_PROC_IDENTIFY_CALLBACK>(
        plugin.resolve("NDD_PROC_IDENTIFY"));
    const auto init = reinterpret_cast<PluginMain>(plugin.resolve("NDD_PROC_MAIN"));
    NDD_PROC_DATA data;
    CHECK(identify && init && identify(&data) && data.m_menuType == 1);
    std::printf("Qt %s, plugin %s\n", qVersion(), qPrintable(data.m_version));

    QWidget host;
    QsciLexerProperties ini;
    QsciScintilla editor(&host);
    QMenu menu(&host);
    data.m_rootMenu = &menu;
    CHECK(init(&host, plugin.fileName(), [&](QWidget*) { return &editor; }, {}, &data) == 0);
    const auto actions = menu.actions();
    CHECK(actions.size() == 2);
    CHECK(actions[0]->shortcut() == QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Up));
    CHECK(actions[1]->shortcut() == QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Down));

    // Follow ScintillaEditView's INI setup, including fold notifications.
    editor.setFolding(QsciScintilla::BoxedTreeFoldStyle);
    editor.setLexer(&ini);
    const std::string original = "[A]\r\nx=1\r\n[B]\r\ny=2\r\n\r\n[C]\r\nz=3";
    const std::string moved = "[A]\r\nx=1\r\n[C]\r\nz=3\r\n\r\n[B]\r\ny=2";
    editor.setText(QString::fromStdString(original));
    CHECK(editor.text().toUtf8().toStdString() == original);
    editor.SendScintilla(Sci::SCI_COLOURISE, 0UL, -1L);
    CHECK(editor.SendScintilla(Sci::SCI_GETLEXER) == Sci::SCLEX_PROPERTIES);
    CHECK(editor.SendScintilla(Sci::SCI_GETFOLDLEVEL, 2) & Sci::SC_FOLDLEVELHEADERFLAG);
    editor.SendScintilla(Sci::SCI_FOLDLINE, 2UL, static_cast<long>(Sci::SC_FOLDACTION_CONTRACT));
    CHECK(!editor.SendScintilla(Sci::SCI_GETLINEVISIBLE, 3));
    editor.SendScintilla(Sci::SCI_SETEMPTYSELECTION, static_cast<unsigned long>(original.size()));
    actions[0]->trigger();
    CHECK(editor.text().toUtf8().toStdString() == moved);
    CHECK(!editor.SendScintilla(Sci::SCI_GETLINEVISIBLE, 6));
    CHECK(editor.SendScintilla(Sci::SCI_GETLINEVISIBLE, 3));
    actions[1]->trigger();
    CHECK(editor.text().toUtf8().toStdString() == original);
    editor.SendScintilla(Sci::SCI_UNDO);
    CHECK(editor.text().toUtf8().toStdString() == moved);
    editor.SendScintilla(Sci::SCI_UNDO);
    CHECK(editor.text().toUtf8().toStdString() == original);
    std::puts("Menu, shortcuts, moves, folding and undo passed");
}
