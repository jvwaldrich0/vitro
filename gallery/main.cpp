// SPDX-License-Identifier: GPL-2.0-or-later
// Renders sample windows with the application style and saves them over a blurred
// wallpaper. The blur is simulated here; on a real desktop it comes from KWin.
// usage: vitro-gallery <scheme.colors> <wallpaper> <out.png>
#include <KColorScheme>
#include <KSharedConfig>
#include <QtWidgets>

static QImage blurred(const QImage &in)
{
    const QSize full = in.size();
    QImage s = in;
    for (int f : {4, 12, 28})
        s = s.scaled(full / f, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    for (int f : {12, 4, 1})
        s = s.scaled(full / f, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return s;
}

static QWidget *controls()
{
    auto w = new QWidget;
    auto g = new QGridLayout(w);
    g->setSpacing(12);
    auto row = new QHBoxLayout;
    auto normal = new QPushButton("Cancelar");
    auto focus = new QPushButton("Salvar");
    focus->setObjectName("focus");
    auto off = new QPushButton("Inativo");
    off->setEnabled(false);
    for (auto b : {normal, focus, off})
        row->addWidget(b);
    g->addLayout(row, 0, 0, 1, 2);
    auto edit = new QLineEdit;
    edit->setPlaceholderText("Buscar");
    g->addWidget(edit, 1, 0);
    auto combo = new QComboBox;
    combo->addItems({"Automático", "Claro", "Escuro"});
    g->addWidget(combo, 1, 1);
    auto spin = new QSpinBox;
    spin->setValue(42);
    g->addWidget(spin, 2, 0);
    auto editable = new QComboBox;
    editable->setEditable(true);
    editable->addItem("Editável");
    g->addWidget(editable, 2, 1);
    auto a = new QCheckBox("Desfoque ativo");
    a->setChecked(true);
    auto b = new QCheckBox("Reduzir transparência");
    auto c = new QCheckBox("Parcial");
    c->setTristate(true);
    c->setCheckState(Qt::PartiallyChecked);
    auto d = new QCheckBox("Desabilitado");
    d->setChecked(true);
    d->setEnabled(false);
    g->addWidget(a, 3, 0);
    g->addWidget(b, 3, 1);
    g->addWidget(c, 4, 0);
    g->addWidget(d, 4, 1);
    auto r1 = new QRadioButton("Opção A");
    r1->setChecked(true);
    g->addWidget(r1, 5, 0);
    g->addWidget(new QRadioButton("Opção B"), 5, 1);
    auto slider = new QSlider(Qt::Horizontal);
    slider->setValue(60);
    g->addWidget(slider, 6, 0, 1, 2);
    auto bar = new QProgressBar;
    bar->setValue(45);
    g->addWidget(bar, 7, 0, 1, 2);
    auto box = new QGroupBox("Grupo marcável");
    box->setCheckable(true);
    auto bl = new QVBoxLayout(box);
    bl->addWidget(new QLabel("Conteúdo do grupo"));
    g->addWidget(box, 8, 0, 1, 2);
    return w;
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (app.arguments().size() != 4)
        qFatal("usage: vitro-gallery <scheme.colors> <wallpaper> <out.png>");
    const QString scheme = app.arguments().at(1);
    app.setProperty("KDE_COLOR_SCHEME_PATH", scheme);
    app.setPalette(KColorScheme::createApplicationPalette(KSharedConfig::openConfig(scheme)));
    if (app.style()->name().compare("vitro", Qt::CaseInsensitive) != 0)
        qFatal("style not loaded: got %s", qPrintable(app.style()->name()));

    const bool dark = qGray(app.palette().color(QPalette::Window).rgb()) < 110;
    QIcon::setThemeName(dark ? "breeze-dark" : "breeze");

    QMainWindow win;
    win.setWindowTitle("Vitro");
    auto file = win.menuBar()->addMenu("Arquivo");
    win.menuBar()->addMenu("Editar");
    win.menuBar()->addMenu("Exibir");
    file->addAction(QIcon::fromTheme("document-new"), "Novo")->setShortcut(QKeySequence::New);
    auto open = file->addAction(QIcon::fromTheme("document-open"), "Abrir…");
    open->setShortcut(QKeySequence::Open);
    file->addSeparator();
    auto check = file->addAction("Mostrar sidebar");
    check->setCheckable(true);
    check->setChecked(true);
    file->addMenu("Recentes")->addAction("x");
    file->addAction("Indisponível")->setEnabled(false);
    file->addAction("Sair")->setShortcut(QKeySequence::Quit);

    auto tb = win.addToolBar("main");
    tb->setMovable(false);
    tb->addAction(QIcon::fromTheme("go-previous"), "Voltar");
    tb->addAction(QIcon::fromTheme("go-next"), "Avançar");
    auto toggled = tb->addAction(QIcon::fromTheme("view-list-icons"), "Ícones");
    toggled->setCheckable(true);
    toggled->setChecked(true);

    auto split = new QSplitter;
    auto side = new QListWidget;
    for (auto t : {"Início", "Documentos", "Downloads", "Imagens", "Projetos"})
        side->addItem(new QListWidgetItem(QIcon::fromTheme("folder"), t));
    side->setCurrentRow(1);
    auto tabs = new QTabWidget;
    tabs->addTab(controls(), "Controles");
    auto tree = new QTreeWidget;
    tabs->addTab(tree, "Lista");
    tabs->addTab(new QWidget, "Avançado");
    auto text = new QPlainTextEdit;
    for (int i = 1; i < 60; ++i)
        text->appendPlainText(QString("Linha %1: texto fica sobre fundo opaco, sem vidro.").arg(i));
    auto right = new QSplitter(Qt::Vertical);
    right->addWidget(tabs);
    right->addWidget(text);
    split->addWidget(side);
    split->addWidget(right);
    split->setSizes({190, 620});
    win.setCentralWidget(split);
    win.resize(860, 780);
    win.show();
    win.findChild<QPushButton *>("focus")->setFocus();
    file->popup(QPoint(0, 0));
    file->setActiveAction(open);

    // grab the menu, then close it so the main window is captured as active
    QPixmap menuShot;
    QTimer::singleShot(400, &app, [&] {
        menuShot = file->grab();
        file->close();
        win.activateWindow();
        win.findChild<QPushButton *>("focus")->setFocus();
    });
    QTimer::singleShot(1200, &app, [&] {
        const QSize canvas(1240, 860);
        QImage wall(app.arguments().at(2));
        if (wall.isNull())
            qFatal("cannot read wallpaper");
        wall = wall.scaled(canvas, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation).copy(QRect(QPoint(), canvas)).convertToFormat(QImage::Format_RGB32);
        const QImage soft = blurred(wall);
        QPainter p(&wall);
        p.setRenderHint(QPainter::Antialiasing);
        const auto place = [&](QWidget *w, const QPixmap &shot, QPoint at) {
            QPainterPath clip;
            clip.addRoundedRect(QRectF(at, w->size()), 12, 12);
            p.save();
            p.setClipPath(clip);
            p.drawImage(0, 0, soft);
            p.drawPixmap(at, shot);
            p.restore();
            printf("%s alpha=%d size=%dx%d\n", w->metaObject()->className(), w->testAttribute(Qt::WA_TranslucentBackground), w->width(), w->height());
        };
        place(&win, win.grab(), {40, 40});
        place(file, menuShot, {930, 80});
        p.end();
        if (!wall.save(app.arguments().at(3)))
            qFatal("cannot save");
        app.quit();
    });
    return app.exec();
}
