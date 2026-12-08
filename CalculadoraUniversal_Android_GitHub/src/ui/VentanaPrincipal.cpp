#include "calc/ui/VentanaPrincipal.hpp"
#include "calc/core/Formato.hpp"
#include "calc/modules/RegistroModulos.hpp"

#include &lt;QApplication&gt;
#include &lt;QClipboard&gt;
#include &lt;QFileDialog&gt;
#include &lt;QFont&gt;
#include &lt;QGroupBox&gt;
#include &lt;QHBoxLayout&gt;
#include &lt;QInputDialog&gt;
#include &lt;QMenuBar&gt;
#include &lt;QMessageBox&gt;
#include &lt;QTextCharFormat&gt;
#include &lt;QTextCursor&gt;
#include &lt;QVBoxLayout&gt;
#include <QtConcurrent/QtConcurrent>

#include &lt;fstream&gt;

namespace calc {

namespace {

const char* AYUDA_GUI =
    "CÁLCULO RÁPIDO\n"
    "  Escriba una expresión, ecuación o desigualdad y pulse Enter:\n"
    "  sqrt(2)+3^2     x^2-4=0     1<x^2-3<6     sen(pi/6)\n\n"
    "SINTAXIS\n"
    "  ^ potencia · sqrt/raiz · sen cos tg · ln log10 · e pi i oo · |x| · n!\n"
    "  Multiplicación implícita: 2x, 3(x+1).   «ans» = último resultado.\n\n"
    "OPERACIONES GUIADAS\n"
    "  Elija módulo y operación, complete los campos y pulse «Calcular operación».\n"
    "  Varias ecuaciones se separan con ;   (ej.: x+y=3; x*y=2)\n\n"
    "OPCIONES\n"
    "  Menú Opciones: dígitos decimales, LaTeX, formato 2D y más.";

}  // namespace

VentanaPrincipal::VentanaPrincipal(std::optional&lt;int&gt; digitosIniciales, QWidget* parent)
    : QMainWindow(parent), analizador_(config_) {
    if (digitosIniciales.has_value()) {
        config_.establecerDigitos(*digitosIniciales);
    }
    auto [mods, advs] = cargarModulos(config_, analizador_);
    modulos_ = std::move(mods);
    advertencias_ = std::move(advs);

    setWindowTitle("Calculadora Científica Universal");
    resize(1000, 760);
    #ifndef Q_OS_ANDROID
    setMinimumSize(760, 560);
#endif

    construirMenu();
    construirInterfaz();

    connect(&watcher_, &QFutureWatcher<TareaResultado>::finished,
            this, &VentanaPrincipal::finalizarCalculo);

    for (const auto& m : modulos_) {
        comboModulo_->addItem(QString::fromStdString(m->nombre()));
    }
    if (!modulos_.empty()) {
        cambiarModulo(0);
    }
    bienvenida();
}

void VentanaPrincipal::construirMenu() {
    auto* menuArchivo = menuBar()->addMenu("&Archivo");
    auto* actGuardar = menuArchivo->addAction("Guardar resultados…");
    menuArchivo->addSeparator();
    auto* actSalir = menuArchivo->addAction("Salir");
    connect(actGuardar, &QAction::triggered, this, &VentanaPrincipal::guardarResultados);
    connect(actSalir, &QAction::triggered, this, &QWidget::close);

    auto* menuOpciones = menuBar()->addMenu("&Opciones");
    auto* actDigitos = menuOpciones->addAction("Dígitos decimales…");
    connect(actDigitos, &QAction::triggered, this, &VentanaPrincipal::pedirDigitos);

    actLatex_ = menuOpciones->addAction("Mostrar código LaTeX");
    actLatex_->setCheckable(true);
    actLatex_->setChecked(config_.mostrarLatex);

    actBonito_ = menuOpciones->addAction("Formato 2D con Unicode");
    actBonito_->setCheckable(true);
    actBonito_->setChecked(config_.formatoBonito);

    actDividir_ = menuOpciones->addAction("Interpretar «xy» como x·y");
    actDividir_->setCheckable(true);
    actDividir_->setChecked(config_.dividirSimbolos);

    connect(actLatex_, &QAction::toggled, this, &VentanaPrincipal::aplicarOpciones);
    connect(actBonito_, &QAction::toggled, this, &VentanaPrincipal::aplicarOpciones);
    connect(actDividir_, &QAction::toggled, this, &VentanaPrincipal::aplicarOpciones);

    auto* menuAyuda = menuBar()->addMenu("A&yuda");
    auto* actSintaxis = menuAyuda->addAction("Sintaxis y ayuda");
    auto* actAcerca = menuAyuda->addAction("Acerca de");
    connect(actSintaxis, &QAction::triggered, this, &VentanaPrincipal::mostrarAyuda);
    connect(actAcerca, &QAction::triggered, this, &VentanaPrincipal::mostrarAcercaDe);
}

void VentanaPrincipal::construirInterfaz() {
    auto* central = new QWidget(this);
    auto* layoutPrincipal = new QVBoxLayout(central);
    layoutPrincipal->setContentsMargins(10, 10, 10, 10);
    layoutPrincipal->setSpacing(8);

    QFont fuenteMono("Consolas", 11);
    fuenteMono.setStyleHint(QFont::Monospace);

    auto* grpRapido = new QGroupBox(
        "Cálculo rápido — escriba una expresión o ecuación y pulse Enter", central);
    auto* layRapido = new QHBoxLayout(grpRapido);
    editRapido_ = new QLineEdit(grpRapido);
    editRapido_->setFont(fuenteMono);
    btnRapido_ = new QPushButton("Calcular", grpRapido);
    layRapido->addWidget(editRapido_, 1);
    layRapido->addWidget(btnRapido_);
    layoutPrincipal->addWidget(grpRapido);

    connect(editRapido_, &QLineEdit::returnPressed, this, &VentanaPrincipal::ejecutarCalculoRapido);
    connect(btnRapido_, &QPushButton::clicked, this, &VentanaPrincipal::ejecutarCalculoRapido);

    auto* grpGuiado = new QGroupBox("Operaciones guiadas", central);
    auto* layGuiado = new QVBoxLayout(grpGuiado);

    auto* laySelectores = new QHBoxLayout();
    laySelectores->addWidget(new QLabel("Módulo:", grpGuiado));
    comboModulo_ = new QComboBox(grpGuiado);
    comboModulo_->setMinimumWidth(220);
    laySelectores->addWidget(comboModulo_);

    laySelectores->addSpacing(12);
    laySelectores->addWidget(new QLabel("Operación:", grpGuiado));
    comboOperacion_ = new QComboBox(grpGuiado);
    laySelectores->addWidget(comboOperacion_, 1);
    layGuiado->addLayout(laySelectores);

    lblDescripcion_ = new QLabel(grpGuiado);
    lblDescripcion_->setWordWrap(true);
    lblDescripcion_->setStyleSheet("color: #444444;");
    layGuiado->addWidget(lblDescripcion_);

    contenedorFormulario_ = new QWidget(grpGuiado);
    layoutFormulario_ = new QGridLayout(contenedorFormulario_);
    layoutFormulario_->setContentsMargins(0, 4, 0, 4);
    layoutFormulario_->setColumnStretch(1, 1);
    layGuiado->addWidget(contenedorFormulario_);

    auto* layBotones = new QHBoxLayout();
    btnCalcular_ = new QPushButton("Calcular operación", grpGuiado);
    btnRestablecer_ = new QPushButton("Restablecer campos", grpGuiado);
    btnDetener_ = new QPushButton("Dejar de esperar", grpGuiado);
    btnDetener_->setEnabled(false);
    layBotones->addWidget(btnCalcular_);
    layBotones->addWidget(btnRestablecer_);
    layBotones->addWidget(btnDetener_);
    layBotones->addStretch(1);
    layGuiado->addLayout(layBotones);

    layoutPrincipal->addWidget(grpGuiado);

    connect(comboModulo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaPrincipal::cambiarModulo);
    connect(comboOperacion_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaPrincipal::cambiarOperacion);
    connect(btnCalcular_, &QPushButton::clicked, this, &VentanaPrincipal::ejecutarOperacion);
    connect(btnRestablecer_, &QPushButton::clicked, [this] {
        cambiarOperacion(comboOperacion_->currentIndex());
    });
    connect(btnDetener_, &QPushButton::clicked, this, &VentanaPrincipal::detenerEspera);

    salida_ = new QPlainTextEdit(central);
    salida_->setReadOnly(true);
    salida_->setFont(fuenteMono);
    salida_->setLineWrapMode(QPlainTextEdit::NoWrap);
    layoutPrincipal->addWidget(salida_, 1);

    auto* layPie = new QHBoxLayout();
    lblEstado_ = new QLabel("Listo.", central);
    lblEstado_->setStyleSheet("color: #555555;");
    auto* btnCopiar = new QPushButton("Copiar todo", central);
    auto* btnGuardar = new QPushButton("Guardar…", central);
    auto* btnLimpiar = new QPushButton("Limpiar pantalla", central);
    layPie->addWidget(lblEstado_, 1);
    layPie->addWidget(btnCopiar);
    layPie->addWidget(btnGuardar);
    layPie->addWidget(btnLimpiar);
    layoutPrincipal->addLayout(layPie);

    connect(btnCopiar, &QPushButton::clicked, this, &VentanaPrincipal::copiarTodo);
    connect(btnGuardar, &QPushButton::clicked, this, &VentanaPrincipal::guardarResultados);
    connect(btnLimpiar, &QPushButton::clicked, this, &VentanaPrincipal::limpiarPantalla);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(central);
    setCentralWidget(scroll);
    editRapido_->setFocus();
}

void VentanaPrincipal::bienvenida() {
    escribirTexto("Calculadora Científica Universal\n", "#0b5cad", true);
    escribirTexto("Escriba una expresión arriba (ej.: sqrt(2)+3^2, x^2-4=0) o elija una "
                  "operación guiada.\nMenú Ayuda › Sintaxis y ayuda para ver ejemplos.\n\n");
    for (const auto& adv : advertencias_) {
        escribirTexto(QString::fromStdString("⚠ " + adv + "\n"), "#8a6d00");
    }
}

void VentanaPrincipal::cambiarModulo(int indice) {
    if (indice < 0 || indice >= static_cast&lt;int&gt;(modulos_.size())) return;
    operacionesActuales_ = modulos_[indice]->operaciones();
    comboOperacion_->blockSignals(true);
    comboOperacion_->clear();
    for (const auto& op : operacionesActuales_) {
        comboOperacion_->addItem(QString::fromStdString(op.titulo));
    }
    comboOperacion_->blockSignals(false);
    if (!operacionesActuales_.empty()) {
        comboOperacion_->setCurrentIndex(0);
        cambiarOperacion(0);
    }
}

void VentanaPrincipal::cambiarOperacion(int indice) {
    while (QLayoutItem* item = layoutFormulario_->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }
    lectoresCampos_.clear();
    opActual_ = nullptr;

    if (indice < 0 || indice >= static_cast<int>(operacionesActuales_.size())) return;
    opActual_ = &operacionesActuales_[indice];

    std::string desc = opActual_->descripcion;
    if (!opActual_->ejemplo.empty()) desc += "\nEjemplo: " + opActual_->ejemplo;
    lblDescripcion_->setText(QString::fromStdString(desc));

    QFont fuenteMono("Consolas", 11);
    fuenteMono.setStyleHint(QFont::Monospace);

    for (size_t i = 0; i < opActual_->parametros.size(); ++i) {
        const auto& p = opActual_->parametros[i];
        int fila = static_cast<int>(i);
        layoutFormulario_->addWidget(new QLabel(QString::fromStdString(p.etiqueta), contenedorFormulario_),
                                     fila, 0);

        if (p.tipo == TipoParametro::Booleano) {
            auto* chk = new QCheckBox(contenedorFormulario_);
            std::string def = p.defecto.value_or("n");
            chk->setChecked(def == "s" || def == "si" || def == "sí" || def == "1" || def == "true");
            layoutFormulario_->addWidget(chk, fila, 1);
            lectoresCampos_.emplace_back(p.nombre, [chk]() -> std::string {
                return chk->isChecked() ? "s" : "n";
            });
        } else {
            auto* edit = new QLineEdit(QString::fromStdString(p.defecto.value_or("")), contenedorFormulario_);
            edit->setFont(fuenteMono);
            layoutFormulario_->addWidget(edit, fila, 1);
            connect(edit, &QLineEdit::returnPressed, this, &VentanaPrincipal::ejecutarOperacion);
            lectoresCampos_.emplace_back(p.nombre, [edit, def = p.defecto]() -> std::string {
                std::string t = edit->text().trimmed().toStdString();
                if (t.empty() && def.has_value()) return *def;
                return t;
            });
        }

        if (!p.ayuda.empty()) {
            auto* lblAyuda = new QLabel(QString::fromStdString(p.ayuda), contenedorFormulario_);
            lblAyuda->setStyleSheet("color: #777777;");
            layoutFormulario_->addWidget(lblAyuda, fila, 2);
        }
    }
}

void VentanaPrincipal::ejecutarCalculoRapido() {
    https://www.google.com/search?q=std::string texto = editRapido_->text().trimmed().toStdString();
    if (texto.empty()) return;
    lanzarTrabajo(texto, [this, texto]() { return evaluarRapido(analizador_, texto); });
}

void VentanaPrincipal::ejecutarOperacion() {
    if (!opActual_) return;
    MapaValores valores;
    https://www.google.com/search?q=std::string resumen;
    try {
        for (size_t i = 0; i < opActual_->parametros.size(); ++i) {
            const auto& p = opActual_->parametros[i];
            https://www.google.com/search?q=std::string txt = lectoresCampos_[i].second();
            valores[p.nombre] = analizador_.convertir(p.tipo, txt);
            if (!resumen.empty()) resumen += "; ";
            resumen += p.etiqueta + " = " + txt;
        }
    } catch (const std::exception& exc) {
        auto [msg, sug] = describirError(exc);
        mostrarError(opActual_->titulo, msg, sug);
        return;
    }

    const Operacion opCopia = *opActual_;
    lanzarTrabajo(opCopia.titulo + " — " + resumen,
                  [opCopia, valores = std::move(valores)]() { return opCopia.ejecutar(valores); });
}

void VentanaPrincipal::lanzarTrabajo(const https://www.google.com/search?q=std::string& entrada, std::function<Resultado()> trabajo) {
    ++tokenActual_;
    const quint64 token = tokenActual_;
    establecerOcupado(true);
    lblEstado_->setText("Calculando…");

    auto futuro = QtConcurrent::run([token, entrada, trabajo = std::move(trabajo)]() -> TareaResultado {
        TareaResultado tr;
        tr.token = token;
        tr.entrada = entrada;
        try {
            tr.resultado = trabajo();
            tr.exito = true;
        } catch (const std::exception& exc) {
            tr.exito = false;
            auto [m, s] = describirError(exc);
            tr.errorMsg = std::move(m);
            tr.errorSug = std::move(s);
        }
        return tr;
    });
    watcher_.setFuture(futuro);
}

void VentanaPrincipal::finalizarCalculo() {
    auto tr = watcher_.result();
    if (tr.token != tokenActual_) return;
    establecerOcupado(false);
    if (tr.exito) {
        mostrarResultado(tr.entrada, tr.resultado);
    } else {
        mostrarError(tr.entrada, tr.errorMsg, tr.errorSug);
    }
}

void VentanaPrincipal::detenerEspera() {
    ++tokenActual_;
    establecerOcupado(false);
    lblEstado_->setText("Espera cancelada (el cálculo en segundo plano se descartará).");
}

void VentanaPrincipal::establecerOcupado(bool ocupado) {
    btnRapido_->setEnabled(!ocupado);
    btnCalcular_->setEnabled(!ocupado);
    btnDetener_->setEnabled(ocupado);
}

void VentanaPrincipal::escribirTexto(const QString& texto, const QString& colorHex, bool negrita) {
    QTextCursor cursor = salida_->textCursor();
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat fmt;
    if (!colorHex.isEmpty()) fmt.setForeground(QColor(colorHex));
    if (negrita) fmt.setFontWeight(QFont::Bold);
    cursor.insertText(texto, fmt);
    salida_->setTextCursor(cursor);
    salida_->ensureCursorVisible();
}

void VentanaPrincipal::mostrarResultado(const https://www.google.com/search?q=std::string& entrada, const Resultado& res) {
    escribirTexto(QString::fromStdString("› " + entrada + "\n"), "#0b5cad", true);
    escribirTexto(QString::fromStdString(textoResultado(res, config_) + "\n"));
    if (std::holds_alternative&lt;ExprPtr&gt;(res.valor)) {
        const auto& expr = std::get&lt;ExprPtr&gt;(res.valor);
        if (!SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*expr) &&
            !SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*expr)) {
            analizador_.definir("ans", expr);
        }
    }
    lblEstado_->setText("Listo.");
}

void VentanaPrincipal::mostrarError(const https://www.google.com/search?q=std::string& entrada, const https://www.google.com/search?q=std::string& msg,
                                    const https://www.google.com/search?q=std::string& sug) {
    if (!entrada.empty()) {
        escribirTexto(QString::fromStdString("› " + entrada + "\n"), "#0b5cad", true);
    }
    escribirTexto(QString::fromStdString("✖ " + msg + "\n"), "#b00020");
    if (!sug.empty()) {
        escribirTexto(QString::fromStdString("  " + sug + "\n"), "#b00020");
    }
    escribirTexto("\n");
    lblEstado_->setText(QString::fromStdString("Error: " + msg));
}

void VentanaPrincipal::pedirDigitos() {
    bool ok = false;
    int val = QInputDialog::getInt(
        this, "Dígitos decimales",
        "Dígitos significativos de la aproximación (5-1000):",
        config_.digitos, DIGITOS_MIN, DIGITOS_MAX, 1, &ok);
    if (ok) {
        try {
            config_.establecerDigitos(val);
            lblEstado_->setText(QString("Aproximación decimal: %1 dígitos.").arg(val));
        } catch (const ErrorEntrada& exc) {
            QMessageBox::critical(this, "Dígitos", QString::fromStdString(exc.mensaje()));
        }
    }
}

void VentanaPrincipal::aplicarOpciones() {
    config_.mostrarLatex = actLatex_->isChecked();
    config_.formatoBonito = actBonito_->isChecked();
    config_.dividirSimbolos = actDividir_->isChecked();
}

void VentanaPrincipal::copiarTodo() {
    QApplication::clipboard()->setText(salida_->toPlainText());
    lblEstado_->setText("Contenido copiado al portapapeles.");
}

void VentanaPrincipal::guardarResultados() {
    QString ruta = QFileDialog::getSaveFileName(
        this, "Guardar resultados", "resultados.txt",
        "Texto (*.txt);;Todos los archivos (*.*)");
    if (ruta.isEmpty()) return;
    std::ofstream f(ruta.toStdString(), std::ios::binary);
    if (!f) {
        QMessageBox::critical(this, "Guardar", "No se pudo escribir el archivo seleccionado.");
        return;
    }
    https://www.google.com/search?q=std::string contenido = salida_->toPlainText().toStdString();
    f.write(contenido.data(), static_casthttps://www.google.com/search?q=std::streamsize(contenido.size()));
    lblEstado_->setText("Guardado en " + ruta);
}

void VentanaPrincipal::limpiarPantalla() {
    salida_->clear();
}

void VentanaPrincipal::mostrarAyuda() {
    QMessageBox::information(this, "Ayuda", AYUDA_GUI);
}

void VentanaPrincipal::mostrarAcercaDe() {
    QMessageBox::information(
        this, "Acerca de",
        "Calculadora Científica Universal (C++20)\n"
        "Cálculo simbólico (SymEngine) y numérico (Eigen / Boost.Math).");
}

}  // namespace calc
